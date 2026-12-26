#include "board.h"

#include <QtWidgets>
#include <QAudioOutput>
#include <QCryptographicHash>
#include <QMediaPlayer>
#include <QPasswordDigestor>
#include <QProcess>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QUuid>
#include <algorithm>
#include <array>
#include <cmath>

namespace {
const QString demoPrefix = QStringLiteral("demo:");
const QString starterDirectory = QStringLiteral("/usr/share/ashersprograms/avoice/img");
const QString parentPasswordKey = QStringLiteral("editPassword"); // Preserve existing parent passwords.
const QString teacherPasswordKey = QStringLiteral("teacherEditPassword");

QString makeTone(const QTemporaryDir &directory, int frequency)
{
    constexpr int rate = 22050;
    constexpr int samples = rate / 2;
    const QString path = directory.filePath(QString::number(frequency) + ".wav");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << quint32(36 + 2 * samples);
    stream.writeRawData("WAVEfmt ", 8);
    stream << quint32(16) << quint16(1) << quint16(1) << quint32(rate)
           << quint32(rate * 2) << quint16(2) << quint16(16);
    stream.writeRawData("data", 4);
    stream << quint32(samples * 2);
    for (int i = 0; i < samples; ++i) {
        const double envelope = qMin(1., i / 250.) * (1. - double(i) / samples);
        stream << qint16(6000 * envelope * std::sin(6.28318530718 * frequency * i / rate));
    }
    return stream.status() == QDataStream::Ok ? path : QString{};
}

const QString tileMime = QStringLiteral("application/x-avoice-tile");

bool isSound(const QFileInfo &file)
{
    return QStringList{"wav", "mp3"}.contains(file.suffix().toLower());
}

bool isPicture(const QFileInfo &file)
{
    return QStringList{"png", "jpg", "jpeg", "webp"}.contains(file.suffix().toLower());
}

QString extractMp3Picture(const QString &sound, const QString &directory)
{
    const QUrl url(sound);
    const QFileInfo source(url.isLocalFile() ? url.toLocalFile() : sound);
    if (!source.isFile() || source.suffix().compare(QStringLiteral("mp3"), Qt::CaseInsensitive) != 0)
        return {};
    const auto ffmpeg = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    if (ffmpeg.isEmpty())
        return {};

    QProcess process;
    process.start(ffmpeg, {"-nostdin", "-hide_banner", "-loglevel", "error", "-i", source.absoluteFilePath(),
                           "-map", "0:v:0", "-frames:v", "1", "-c:v", "copy", "-f", "image2pipe", "pipe:1"});
    if (!process.waitForStarted(1000))
        return {};
    if (!process.waitForFinished(5000)) {
        process.kill();
        process.waitForFinished();
        return {};
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
        return {};
    const QByteArray bytes = process.readAllStandardOutput();
    const auto image = QImage::fromData(bytes);
    if (image.isNull() || !QDir().mkpath(directory))
        return {};
    const auto hash = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
    const auto path = QDir(directory).filePath(source.completeBaseName().left(80) + "-" + hash + ".png");
    if (QFileInfo::exists(path))
        return path;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || !image.save(&file, "PNG") || !file.commit())
        return {};
    return path;
}

class MediaList : public QListWidget {
protected:
    QMimeData *mimeData(const QList<QListWidgetItem *> &items) const override
    {
        auto *mime = new QMimeData;
        QList<QUrl> urls;
        for (const auto *item : items)
            urls.append(QUrl::fromLocalFile(item->data(Qt::UserRole).toString()));
        mime->setUrls(urls);
        return mime;
    }
};

class TilePicture : public QWidget {
public:
    TilePicture(const QPixmap &image, bool fill, QWidget *parent)
        : QWidget(parent), image(image), fill(fill)
    {
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QSizeF scaled = image.size();
        scaled.scale(size(), fill ? Qt::KeepAspectRatioByExpanding : Qt::KeepAspectRatio);
        QRectF target(QPointF{}, scaled);
        target.moveCenter(QRectF(rect()).center());

        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        if (fill) {
            painter.setRenderHint(QPainter::Antialiasing);
            QPainterPath clip;
            clip.addRoundedRect(QRectF(rect()), 10, 10);
            painter.setClipPath(clip);
        }
        painter.drawPixmap(target, image, QRectF(image.rect()));
    }

private:
    QPixmap image;
    bool fill;
};

class BoardScrollArea : public QScrollArea {
public:
    BoardScrollArea()
    {
        viewport()->installEventFilter(this);
    }

    std::function<void(int)> pageSwiped;
    std::function<void(int)> verticalSwiped;

    void setPanning(bool enabled)
    {
        cancelGesture();
        panning = enabled;
        viewport()->setAttribute(Qt::WA_AcceptTouchEvents, enabled);
    }

protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (!panning)
            return QScrollArea::eventFilter(object, event);
        if (event->type() == QEvent::TouchBegin || event->type() == QEvent::TouchUpdate
            || event->type() == QEvent::TouchEnd || event->type() == QEvent::TouchCancel) {
            auto *touch = static_cast<QTouchEvent *>(event);
            if (event->type() == QEvent::TouchCancel || touch->points().size() != 1) {
                cancelGesture();
            } else {
                const auto position = touch->points().first().globalPosition().toPoint();
                if (event->type() == QEvent::TouchBegin)
                    beginGesture(position, qobject_cast<QPushButton *>(object), true, touch->timestamp());
                else if (event->type() == QEvent::TouchUpdate)
                    updateGesture(position, touch->timestamp());
                else
                    finishGesture(position, touch->timestamp());
            }
            event->accept();
            return true;
        }
        if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonDblClick) {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() == Qt::LeftButton)
                beginGesture(mouse->globalPosition().toPoint(), qobject_cast<QPushButton *>(object), false, mouse->timestamp());
        } else if (event->type() == QEvent::MouseMove) {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->buttons() & Qt::LeftButton)
                return updateGesture(mouse->globalPosition().toPoint(), mouse->timestamp());
        } else if (event->type() == QEvent::MouseButtonRelease) {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() == Qt::LeftButton)
                return finishGesture(mouse->globalPosition().toPoint(), mouse->timestamp());
        }
        return QScrollArea::eventFilter(object, event);
    }

private:
    enum class Gesture { Idle, Pending, Pan, Swipe };

    void cancelGesture()
    {
        if (pressedButton)
            pressedButton->setDown(false);
        pressedButton.clear();
        gesture = Gesture::Idle;
        QScroller::scroller(viewport())->stop();
    }

    void beginGesture(const QPoint &position, QPushButton *button, bool touch, qint64 timestamp)
    {
        cancelGesture();
        origin = position;
        scrollOrigin = {horizontalScrollBar()->value(), verticalScrollBar()->value()};
        pressedButton = button;
        touchGesture = touch;
        pressTime = timestamp;
        gesture = Gesture::Pending;
        if (touch && pressedButton)
            pressedButton->setDown(true);
    }

    bool updateGesture(const QPoint &position, qint64 timestamp)
    {
        if (gesture == Gesture::Idle)
            return false;
        const QPoint delta = position - origin;
        if (gesture == Gesture::Pending) {
            if (delta.manhattanLength() < QApplication::startDragDistance())
                return false;
            if (pressedButton)
                pressedButton->setDown(false);
            const bool horizontal = qAbs(delta.x()) >= qAbs(delta.y());
            const auto *scrollbar = horizontal ? horizontalScrollBar() : verticalScrollBar();
            const int movement = horizontal ? delta.x() : delta.y();
            const int start = horizontal ? scrollOrigin.x() : scrollOrigin.y();
            const bool atEdge = movement < 0 ? start == scrollbar->maximum() : start == scrollbar->minimum();
            gesture = atEdge ? Gesture::Swipe : Gesture::Pan;
            if (gesture == Gesture::Pan && touchGesture)
                QScroller::scroller(viewport())->handleInput(QScroller::InputPress,
                    viewport()->mapFromGlobal(origin), pressTime);
        }
        if (gesture == Gesture::Pan) {
            if (touchGesture) {
                QScroller::scroller(viewport())->handleInput(QScroller::InputMove,
                    viewport()->mapFromGlobal(position), timestamp);
            } else {
                horizontalScrollBar()->setValue(scrollOrigin.x() - delta.x());
                verticalScrollBar()->setValue(scrollOrigin.y() - delta.y());
            }
        }
        return true;
    }

    bool finishGesture(const QPoint &position, qint64 timestamp)
    {
        if (gesture == Gesture::Idle)
            return false;
        updateGesture(position, timestamp);
        const auto completed = gesture;
        const bool touch = touchGesture;
        const auto button = pressedButton;
        pressedButton.clear();
        gesture = Gesture::Idle;
        if (completed == Gesture::Pan && touch)
            QScroller::scroller(viewport())->handleInput(QScroller::InputRelease,
                viewport()->mapFromGlobal(position), timestamp);
        if (completed == Gesture::Swipe || completed == Gesture::Pan) {
            const QPoint delta = position - origin;
            const int threshold = qMax(48, QApplication::startDragDistance() * 3);
            const bool horizontal = qAbs(delta.x()) >= qAbs(delta.y());
            const auto *scrollbar = horizontal ? horizontalScrollBar() : verticalScrollBar();
            const int movement = horizontal ? delta.x() : delta.y();
            const int start = horizontal ? scrollOrigin.x() : scrollOrigin.y();
            const int distanceToEdge = movement < 0 ? scrollbar->maximum() - start : start - scrollbar->minimum();
            const auto &swiped = horizontal ? pageSwiped : verticalSwiped;
            if (qAbs(movement) >= distanceToEdge + threshold && swiped) {
                QScroller::scroller(viewport())->stop();
                swiped(movement < 0 ? 1 : -1);
            }
        } else if (completed == Gesture::Pending && touch && button) {
            button->setDown(false);
            if (button->rect().contains(button->mapFromGlobal(position)))
                button->click();
        }
        return touch || completed != Gesture::Pending;
    }

    QPoint origin;
    QPoint scrollOrigin;
    QPointer<QPushButton> pressedButton;
    qint64 pressTime = 0;
    bool panning = false;
    bool touchGesture = false;
    Gesture gesture = Gesture::Idle;
};

class EditTile : public QPushButton {
public:
    EditTile()
    {
        clickTimer.setSingleShot(true);
        connect(this, &QPushButton::clicked, this, [this] {
            clickTimer.start(QApplication::doubleClickInterval());
        });
    }

    QTimer clickTimer;
    qsizetype index = -1;
    std::function<void(const QMimeData *, qsizetype)> dropped;
    std::function<void()> opened;

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        secondRelease = false;
        start = event->position().toPoint();
        QPushButton::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (index < 0 || !(event->buttons() & Qt::LeftButton)
            || (event->position().toPoint() - start).manhattanLength() < QApplication::startDragDistance())
            return;
        clickTimer.stop();
        setDown(false);
        auto *mime = new QMimeData;
        mime->setData(tileMime, QByteArray::number(index));
        QPointer<QDrag> drag = new QDrag(this);
        drag->setMimeData(mime);
        drag->exec(Qt::MoveAction);
        if (drag)
            drag->deleteLater();
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            clickTimer.stop();
            secondRelease = true;
            setDown(false);
            opened();
        }
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (secondRelease && event->button() == Qt::LeftButton) {
            secondRelease = false;
            event->accept();
            return;
        }
        QPushButton::mouseReleaseEvent(event);
    }

    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (dynamic_cast<EditTile *>(event->source()) && event->mimeData()->hasFormat(tileMime)) {
            event->acceptProposedAction();
        } else if (event->mimeData()->hasUrls() && (event->possibleActions() & Qt::CopyAction)) {
            event->setDropAction(Qt::CopyAction);
            event->accept();
        }
    }

    void dropEvent(QDropEvent *event) override
    {
        const auto handler = dropped;
        const auto *mime = event->mimeData();
        if (dynamic_cast<EditTile *>(event->source()) && mime->hasFormat(tileMime)) {
            event->acceptProposedAction();
        } else if (mime->hasUrls() && !mime->hasFormat(tileMime) && (event->possibleActions() & Qt::CopyAction)) {
            event->setDropAction(Qt::CopyAction);
            event->accept();
        } else {
            event->ignore();
            return;
        }
        handler(mime, index);
    }

private:
    QPoint start;
    bool secondRelease = false;
};

class BoardWindow : public QMainWindow {
public:
    explicit BoardWindow(const QStringList &directories)
    {
        setWindowTitle(tr("aVoice"));
        resize(860, 560);
        dataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        soundLocation = QUrl::fromLocalFile(QDir::home().filePath("Music"));
        pictureLocation = QUrl::fromLocalFile(QDir::home().filePath("Pictures"));
        clock.start();

        auto *body = new QWidget;
        auto *layout = new QVBoxLayout(body);
        layout->setContentsMargins(20, 14, 20, 18);
        auto *header = new QHBoxLayout;
        title = new QLabel;
        QFont titleFont = title->font();
        titleFont.setPointSize(24);
        titleFont.setBold(true);
        title->setFont(titleFont);
        header->addWidget(title);
        header->addStretch();
        boardMenu = new QMenu(this);
        auto *settings = new QToolButton;
        settings->setText(tr("Settings"));
        settings->setToolButtonStyle(Qt::ToolButtonTextOnly);
        settings->setPopupMode(QToolButton::InstantPopup);
        settings->setMenu(boardMenu);
        settings->hide();
        auto *edit = new QPushButton(tr("Edit mode"));
        edit->setCheckable(true);
        edit->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_E));
        header->addWidget(settings);
        layout->addLayout(header);

        layout->addWidget(createLayoutPanel());
        tilesArea = new BoardScrollArea;
        tilesArea->setPanning(true);
        tilesArea->setFrameShape(QFrame::NoFrame);
        tilesArea->setWidgetResizable(true);
        auto *workArea = new QHBoxLayout;
        auto *library = new QWidget;
        auto *mediaLayout = new QVBoxLayout(library);
        mediaLayout->addWidget(new QLabel(tr("Media")));
        auto *browse = new QPushButton(tr("Browse folder…"));
        mediaLayout->addWidget(browse);
        auto *embeddedPictures = new QPushButton(tr("Embedded pictures"));
        mediaLayout->addWidget(embeddedPictures);
        media = new MediaList;
        media->setSelectionMode(QAbstractItemView::ExtendedSelection);
        media->setDragEnabled(true);
        media->setDefaultDropAction(Qt::CopyAction);
        media->setAccessibleName(tr("Files to drag onto the board"));
        mediaLayout->addWidget(media);
        library->setMaximumWidth(250);
        library->hide();
        workArea->addWidget(library);
        workArea->addWidget(tilesArea, 1);
        layout->addLayout(workArea, 1);
        auto *pages = new QHBoxLayout;
        backFolder = new QPushButton(tr("Back"));
        previousPage = new QPushButton(tr("Previous"));
        nextPage = new QPushButton(tr("Next"));
        pageLabel = new QLabel;
        pages->addWidget(backFolder);
        pages->addStretch();
        pages->addWidget(previousPage);
        pages->addWidget(pageLabel);
        pages->addWidget(nextPage);
        pages->addStretch();
        pages->addWidget(edit);
        layout->addLayout(pages);
        connect(backFolder, &QPushButton::clicked, this, [this] {
            if (!folderPath.isEmpty()) {
                page = qMax<qsizetype>(0, folderPath.takeLast()) / capacity();
                render();
            } else if (screen != BoardScreen::Start) {
                switchScreen(BoardScreen::Start);
            }
        });
        connect(previousPage, &QPushButton::clicked, this, [this] {
            if (page > 0) { --page; render(); }
        });
        connect(nextPage, &QPushButton::clicked, this, [this] {
            if (page + 1 < pageCount()) { ++page; render(); }
        });
        tilesArea->pageSwiped = [this](int direction) {
            if (direction < 0 && page == 0 && !folderPath.isEmpty() && folderPath.last() >= 0) {
                backFolder->click();
            } else if (direction > 0 && page > 0 && page + 1 == pageCount()) {
                page = 0;
                render();
                tilesArea->horizontalScrollBar()->setValue(tilesArea->horizontalScrollBar()->minimum());
                tilesArea->verticalScrollBar()->setValue(tilesArea->verticalScrollBar()->minimum());
            } else {
                (direction < 0 ? previousPage : nextPage)->click();
            }
        };
        tilesArea->verticalSwiped = [this](int direction) {
            if (!folderPath.isEmpty()) {
                auto path = folderPath;
                if (path.last() >= 0)
                    path.append(direction < 0 ? upperPath : lowerPath);
                else if ((path.last() == upperPath && direction > 0)
                         || (path.last() == lowerPath && direction < 0))
                    path.removeLast();
                switchScreen(screen, path);
            } else {
                const int destination = static_cast<int>(screen) + direction;
                if (destination >= 0 && destination <= 2)
                    switchScreen(static_cast<BoardScreen>(destination));
            }
        };
        connect(browse, &QPushButton::clicked, this, [this] {
            const auto folder = QFileDialog::getExistingDirectory(this, tr("Browse media"), soundLocation.toLocalFile());
            if (!folder.isEmpty())
                loadMedia(folder);
        });
        connect(embeddedPictures, &QPushButton::clicked, this, [this] {
            loadMedia(embeddedPictureDirectory());
        });
        connect(edit, &QPushButton::toggled, this, [this, library, edit, settings](bool enabled) {
            if (enabled && !unlockEditMode()) {
                const QSignalBlocker blocker(edit);
                edit->setChecked(false);
                return;
            }
            editing = enabled;
            for (auto *action : boardMenu->actions())
                action->setEnabled(enabled);
            tilesArea->setPanning(!enabled);
            layoutPanel->setVisible(enabled);
            library->setVisible(enabled);
            settings->setVisible(enabled);
            edit->setText(enabled ? tr("Done editing") : tr("Edit mode"));
            if (enabled)
                statusBar()->showMessage(tr("Drag files onto a tile or double-click a tile to edit or create a folder."));
            else
                statusBar()->clearMessage();
            render();
        });
        setCentralWidget(body);
        setStyleSheet(QStringLiteral(
            "QMainWindow, QScrollArea, QWidget#boardSurface { background: #f1f5f5; color: #123238; }"
            "QMainWindow QLabel, QStatusBar { color: #123238; }"
            "QPushButton[boardTile=true] { background: white; color: #123238; border: 2px solid #a9c7c5;"
            "border-radius: 14px; padding: 10px; }"
            "QPushButton[boardTile=true]:focus { border-color: #145b60; }"
            "QPushButton[boardTile=true]:pressed { background: #c8e7e0; }"
            "QPushButton[emptyTile=true] { background: #e6efee; border-style: dashed; font-size: 14px; }"
            "QToolButton { padding: 8px; }"));

        addAction(tr("Import a directory…"), QKeySequence(Qt::CTRL | Qt::Key_I), [this] {
            const auto folder = QFileDialog::getExistingDirectory(this, tr("Import a directory"), soundLocation.toLocalFile());
            if (!folder.isEmpty())
                importFolder(folder);
        });
        addAction(tr("Import separate sound and picture folders…"), {}, [this] {
            const auto sounds = QFileDialog::getExistingDirectory(this, tr("Sound folder"), soundLocation.toLocalFile());
            if (sounds.isEmpty())
                return;
            const auto pictures = QFileDialog::getExistingDirectory(this, tr("Picture folder"), pictureLocation.toLocalFile());
            if (!pictures.isEmpty())
                importFolder(sounds, pictures);
        });
        addAction(tr("Extract embedded MP3 pictures"), {}, [this] { extractBoardPictures(); });
        if (QDir(legacyDirectory).exists())
            addAction(tr("Import A Sound Board library"), {}, [this] { importFolder(legacyDirectory); });
        addAction(tr("Layout and appearance"), QKeySequence(Qt::CTRL | Qt::Key_L), [this] {
            layoutPanel->setVisible(!layoutPanel->isVisible());
            if (layoutPanel->isVisible())
                columnsControl->setFocus();
        });
        addAction(tr("New folder…"), {}, [this] {
            const auto &tiles = tilesAt(board, folderPath);
            qsizetype index = page * capacity();
            while (index < tiles.size() && !tiles[index].label.isEmpty())
                ++index;
            if (editTile(index, true)) {
                page = index / capacity();
                render();
            }
        });
        renameScreenFolderAction = addAction(tr("Rename screen folder…"), {}, [this] {
            if (!onSideScreen())
                return;
            Board next = board;
            auto &folder = screenFolder(next);
            bool ok = false;
            const auto label = QInputDialog::getText(this, tr("Rename screen folder"), tr("Folder name"),
                                                    QLineEdit::Normal, folder.label, &ok).trimmed();
            if (ok && !label.isEmpty()) {
                folder.label = label;
                save(next);
            }
        });
        addAction(tr("Switch profile…"), {}, [this] { switchProfile(); });
        addAction(tr("New profile…"), {}, [this] { nameProfile(true); });
        addAction(tr("Rename profile…"), {}, [this] { nameProfile(false); });
        addAction(tr("Archive profile…"), {}, [this] { archiveProfile(); });
        addAction(tr("Export board package…"), {}, [this] { exportBoard(); });
        addAction(tr("Open board package…"), {}, [this] { openPackage(); });
        addAction(tr("Restore a backup"), QKeySequence(Qt::CTRL | Qt::Key_R), [this] { restore(); });
        addAction(tr("Change Parent Edit Password…"), {}, [this] {
            const auto heading = tr("Change Parent Edit Password");
            if (verifyEditPassword({preferences.value(parentPasswordKey).toByteArray()}, heading,
                                   tr("Please Enter your Current Password")))
                setEditPassword(parentPasswordKey, heading, true);
        });
        auto *teacherPassword = addAction(preferences.contains(teacherPasswordKey)
            ? tr("Change Teacher Edit Password…") : tr("Set Up Teacher Edit Password…"), {}, [this] {
            const bool changing = preferences.contains(teacherPasswordKey);
            const auto heading = changing ? tr("Change Teacher Edit Password") : tr("Set Up Teacher Edit Password");
            if (changing && !verifyEditPassword({preferences.value(teacherPasswordKey).toByteArray()}, heading,
                                                tr("Please Enter your Current Password")))
                return;
            if (setEditPassword(teacherPasswordKey, heading, changing))
                teacherPasswordAction->setText(tr("Change Teacher Edit Password…"));
        });
        teacherPasswordAction = teacherPassword;

        const auto lastProfile = preferences.value("activeProfile").toString();
        activateProfile(profileIds().contains(lastProfile) ? lastProfile : QString{});
        if (!directories.isEmpty()) {
            Board next;
            next.columns = board.columns;
            for (const auto &folder : directories)
                appendFolder(next.tiles, folder);
            if (!next.tiles.isEmpty())
                board = next;
        }
        render();
    }

private:
    // Negative path entries select a side screen of the preceding folder.
    static constexpr qsizetype upperPath = -1;
    static constexpr qsizetype lowerPath = -2;
    enum class BoardScreen { Upper, Start, Lower };
    struct FolderDestination {
        BoardScreen screen;
        QList<qsizetype> path;
    };

    Board board;
    QSettings preferences;
    QString dataRoot;
    QString profileId;
    QLabel *title = nullptr;
    QComboBox *screenSelector = nullptr;
    QList<FolderDestination> folderDestinations;
    QString config;
    QString backups;
    QString mediaRoot;
    QUrl soundLocation;
    QUrl pictureLocation;
    MediaList *media = nullptr;
    QLabel *pageLabel = nullptr;
    QPushButton *backFolder = nullptr;
    QPushButton *previousPage = nullptr;
    QPushButton *nextPage = nullptr;
    qsizetype page = 0;
    BoardScreen screen = BoardScreen::Start;
    std::array<qsizetype, 3> screenPages{};
    QList<qsizetype> folderPath;
    bool editing = false;
    const QString legacyDirectory = QStringLiteral("/usr/share/ashersprograms/asoundboard/snd");
    QTemporaryDir tones;
    QHash<QString, QString> toneFiles;
    QElapsedTimer clock;
    QHash<QPushButton *, qint64> lastPress;
    QHash<QPushButton *, int> active;
    BoardScrollArea *tilesArea = nullptr;
    QWidget *layoutPanel = nullptr;
    QSpinBox *rowsControl = nullptr;
    QSpinBox *columnsControl = nullptr;
    QSpinBox *fontControl = nullptr;
    QSpinBox *widthControl = nullptr;
    QSpinBox *heightControl = nullptr;
    QComboBox *wordControl = nullptr;
    QComboBox *sizeControl = nullptr;
    QMenu *boardMenu = nullptr;
    QAction *teacherPasswordAction = nullptr;
    QAction *renameScreenFolderAction = nullptr;
    bool damagedConfig = false;

    QString requestEditPassword(const QString &heading, const QString &prompt)
    {
        QDialog dialog(this);
        dialog.setWindowTitle(heading);
        QVBoxLayout layout(&dialog);
        auto *banner = new QLabel(heading);
        QFont bannerFont = banner->font();
        bannerFont.setPointSize(15);
        bannerFont.setBold(true);
        banner->setFont(bannerFont);
        banner->setAlignment(Qt::AlignCenter);
        layout.addWidget(banner);
        auto *message = new QLabel(prompt);
        message->setWordWrap(true);
        layout.addWidget(message);

        QLineEdit input;
        input.setAccessibleName(tr("Numeric password"));
        input.setEchoMode(QLineEdit::Password);
        input.setAlignment(Qt::AlignCenter);
        input.setMaxLength(16);
        input.setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{0,16}"), &input));
        input.setInputMethodHints(Qt::ImhDigitsOnly | Qt::ImhHiddenText);
        layout.addWidget(&input);

        auto *keypad = new QGridLayout;
        for (int digit = 1; digit <= 9; ++digit) {
            auto *key = new QPushButton(QString::number(digit));
            key->setMinimumSize(72, 56);
            key->setAutoDefault(false);
            keypad->addWidget(key, (digit - 1) / 3, (digit - 1) % 3);
            connect(key, &QPushButton::clicked, &input, [&input, digit] {
                input.insert(QString::number(digit));
            });
        }
        auto *clear = new QPushButton(tr("Clear"));
        auto *zero = new QPushButton(QStringLiteral("0"));
        auto *backspace = new QPushButton(tr("Delete"));
        for (auto *key : {clear, zero, backspace}) {
            key->setMinimumSize(72, 56);
            key->setAutoDefault(false);
        }
        keypad->addWidget(clear, 3, 0);
        keypad->addWidget(zero, 3, 1);
        keypad->addWidget(backspace, 3, 2);
        connect(clear, &QPushButton::clicked, &input, &QLineEdit::clear);
        connect(zero, &QPushButton::clicked, &input, [&input] { input.insert(QStringLiteral("0")); });
        connect(backspace, &QPushButton::clicked, &input, &QLineEdit::backspace);
        layout.addLayout(keypad);

        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        auto *accept = buttons.button(QDialogButtonBox::Ok);
        buttons.button(QDialogButtonBox::Cancel)->setAutoDefault(false);
        accept->setEnabled(false);
        accept->setDefault(true);
        connect(&input, &QLineEdit::textChanged, accept, [accept](const QString &value) {
            accept->setEnabled(value.size() >= 4);
            accept->setDefault(true);
        });
        connect(&input, &QLineEdit::returnPressed, accept, &QPushButton::click);
        connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        layout.addWidget(&buttons);
        input.setFocus();
        return dialog.exec() == QDialog::Accepted ? input.text() : QString{};
    }

    QByteArray editPasswordHash(const QString &password, const QByteArray &salt) const
    {
        return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, password.toUtf8(), salt, 100000, 32);
    }

    bool matchesEditPassword(const QString &password, const QByteArray &stored) const
    {
        return stored.size() == 48 && editPasswordHash(password, stored.left(16)) == stored.mid(16);
    }

    bool setEditPassword(const QString &key, const QString &heading, bool changing)
    {
        const auto passwordPrompt = changing
            ? tr("Please Enter your New Password\n(4–16 digits)")
            : tr("Create a numeric edit password (4–16 digits).");
        const auto otherPassword = preferences.value(key == parentPasswordKey ? teacherPasswordKey : parentPasswordKey).toByteArray();
        auto prompt = passwordPrompt;
        QString password;
        for (;;) {
            password = requestEditPassword(heading, prompt);
            if (password.isEmpty())
                return false;
            if (!matchesEditPassword(password, otherPassword))
                break;
            prompt = tr("Choose a different password for this account.\n%1").arg(passwordPrompt);
        }
        const auto confirmationPrompt = changing ? tr("Please Reenter your New Password")
                                                 : tr("Confirm your edit password.");
        prompt = confirmationPrompt;
        for (;;) {
            const auto confirmation = requestEditPassword(heading, prompt);
            if (confirmation.isEmpty())
                return false;
            if (confirmation == password)
                break;
            prompt = tr("Passwords do not match.\n%1").arg(confirmationPrompt);
        }
        const auto salt = QUuid::createUuid().toRfc4122();
        const auto hash = editPasswordHash(password, salt);
        if (hash.isEmpty())
            return false;
        preferences.setValue(key, salt + hash);
        preferences.sync();
        if (preferences.status() == QSettings::NoError)
            return true;
        QMessageBox::warning(this, heading, tr("The edit password could not be saved."));
        return false;
    }

    bool verifyEditPassword(const QList<QByteArray> &storedPasswords, const QString &heading, const QString &initialPrompt)
    {
        auto prompt = initialPrompt;
        for (;;) {
            const auto password = requestEditPassword(heading, prompt);
            if (password.isEmpty())
                return false;
            if (std::any_of(storedPasswords.cbegin(), storedPasswords.cend(), [&](const QByteArray &stored) {
                return matchesEditPassword(password, stored);
            }))
                return true;
            prompt = tr("Incorrect password. Try again.\n%1").arg(initialPrompt);
        }
    }

    bool unlockEditMode()
    {
        if (!preferences.contains(parentPasswordKey) && !preferences.contains(teacherPasswordKey))
            return setEditPassword(parentPasswordKey, tr("Set Up Parent Edit Password"), false);
        return verifyEditPassword({preferences.value(parentPasswordKey).toByteArray(),
                                   preferences.value(teacherPasswordKey).toByteArray()},
                                  tr("Edit password"), tr("Enter your Parent or Teacher edit password."));
    }

    QAction *addAction(const QString &label, const QKeySequence &shortcut, std::function<void()> action)
    {
        auto *item = boardMenu->addAction(label);
        item->setShortcut(shortcut);
        item->setEnabled(editing);
        QWidget::addAction(item);
        connect(item, &QAction::triggered, this, std::move(action));
        return item;
    }

    QString profileName(const QString &id) const
    {
        return id.isEmpty() ? tr("Default board") : preferences.value("profiles/" + id).toString();
    }

    QStringList profileIds()
    {
        preferences.beginGroup("profiles");
        auto ids = preferences.childKeys();
        preferences.endGroup();
        return ids;
    }

    void activateProfile(const QString &id)
    {
        for (auto *player : findChildren<QMediaPlayer *>(QString(), Qt::FindDirectChildrenOnly)) {
            player->stop();
            player->deleteLater();
        }
        profileId = id;
        preferences.setValue("activeProfile", id);
        const QDir directory(id.isEmpty() ? dataRoot : QDir(dataRoot).filePath("profiles/" + id));
        config = directory.filePath("board.json");
        backups = directory.filePath("backups");
        mediaRoot = directory.filePath("media");
        QDir().mkpath(backups);
        board = {};
        damagedConfig = false;
        resetScreenNavigation();
        QString error;
        if (QFile::exists(config)) {
            if (!readBoard(config, board, error)) {
                damagedConfig = true;
                statusBar()->showMessage(tr("Board could not be loaded. Open Edit mode and choose Restore a backup from Settings."));
            }
        } else if (id.isEmpty()) {
            appendFolder(board.tiles, starterDirectory);
            if (board.tiles.isEmpty())
                board.tiles = {
                    {tr("Soft chime"), demoPrefix + "440", {}, 65},
                    {tr("High chime"), demoPrefix + "660", {}, 65, Playback::WaitForFinish},
                    {tr("Low chime"), demoPrefix + "330", {}, 65, Playback::Cooldown}
                };
        }
        render();
    }

    void switchProfile()
    {
        auto ids = profileIds();
        ids.prepend(QString{});
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Switch profile"));
        QVBoxLayout layout(&dialog);
        QListWidget profiles;
        profiles.setAccessibleName(tr("Profiles"));
        for (const auto &id : ids)
            profiles.addItem(profileName(id));
        profiles.setCurrentRow(ids.indexOf(profileId));
        layout.addWidget(&profiles);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel);
        auto *open = buttons.addButton(tr("Switch"), QDialogButtonBox::AcceptRole);
        auto *add = buttons.addButton(tr("Add profile…"), QDialogButtonBox::ActionRole);
        layout.addWidget(&buttons);
        connect(open, &QPushButton::clicked, &dialog, &QDialog::accept);
        connect(&profiles, &QListWidget::itemDoubleClicked, &dialog, &QDialog::accept);
        connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        connect(add, &QPushButton::clicked, &dialog, [&dialog] { dialog.done(2); });
        const auto result = dialog.exec();
        if (result == 2)
            nameProfile(true);
        else if (result == QDialog::Accepted && profiles.currentRow() >= 0
                 && ids.at(profiles.currentRow()) != profileId)
            activateProfile(ids.at(profiles.currentRow()));
    }

    void nameProfile(bool create)
    {
        if (!create && profileId.isEmpty()) {
            statusBar()->showMessage(tr("The default board keeps its original name."), 4000);
            return;
        }
        bool ok = false;
        const auto name = QInputDialog::getText(this, create ? tr("New profile") : tr("Rename profile"),
                                                 tr("Profile name"), QLineEdit::Normal,
                                                 create ? QString{} : profileName(profileId), &ok).trimmed();
        if (!ok || name.isEmpty())
            return;
        for (const auto &id : profileIds()) {
            if ((create || id != profileId) && profileName(id).compare(name, Qt::CaseInsensitive) == 0) {
                QMessageBox::information(this, tr("Profile name in use"), tr("Choose a different profile name."));
                return;
            }
        }
        if (name.compare(profileName({}), Qt::CaseInsensitive) == 0) {
            QMessageBox::information(this, tr("Profile name in use"), tr("Choose a different profile name."));
            return;
        }
        const auto id = create ? QUuid::createUuid().toString(QUuid::WithoutBraces) : profileId;
        preferences.setValue("profiles/" + id, name);
        if (create)
            activateProfile(id);
        else
            render();
    }

    void archiveProfile()
    {
        if (profileId.isEmpty()) {
            statusBar()->showMessage(tr("Switch to a named profile to archive it."), 4000);
            return;
        }
        if (QMessageBox::question(this, tr("Archive profile"),
                                 tr("Remove %1 from the active profiles and keep its files in the archive?").arg(profileName(profileId)))
            != QMessageBox::Yes)
            return;
        QDir directory(dataRoot);
        if (!directory.mkpath("archive") || !directory.rename("profiles/" + profileId, "archive/" + profileId)) {
            QMessageBox::warning(this, tr("Could not archive profile"), tr("The profile is still active."));
            return;
        }
        preferences.setValue("archivedProfiles/" + profileId, profileName(profileId));
        preferences.remove("profiles/" + profileId);
        activateProfile({});
    }

    int capacity() const { return board.rows * board.columns; }

    template<typename BoardType>
    auto screenFolder(BoardType &source) const -> decltype((source.upperFolder))
    {
        if (!folderPath.isEmpty() && folderPath.last() < 0) {
            auto path = folderPath;
            const auto side = path.takeLast();
            const auto index = path.takeLast();
            auto &folder = tilesAt(source, path)[index];
            return side == upperPath ? folder.upperFolder : folder.lowerFolder;
        }
        return screen == BoardScreen::Upper ? source.upperFolder : source.lowerFolder;
    }

    template<typename BoardType>
    auto tilesAt(BoardType &source, const QList<qsizetype> &path) const -> decltype((source.tiles))
    {
        auto *tiles = &source.tiles;
        if (screen == BoardScreen::Upper)
            tiles = &source.upperFolder.tiles;
        else if (screen == BoardScreen::Lower)
            tiles = &source.lowerFolder.tiles;
        for (qsizetype i = 0; i < path.size(); ++i) {
            auto &folder = (*tiles)[path[i]];
            if (i + 1 < path.size() && path[i + 1] < 0)
                tiles = path[++i] == upperPath ? &folder.upperFolder.tiles : &folder.lowerFolder.tiles;
            else
                tiles = &folder.children;
        }
        return *tiles;
    }

    bool onSideScreen() const
    {
        return folderPath.isEmpty() ? screen != BoardScreen::Start : folderPath.last() < 0;
    }

    void resetScreenNavigation()
    {
        screen = BoardScreen::Start;
        screenPages.fill(0);
        folderPath.clear();
        page = 0;
    }

    void switchScreen(BoardScreen destination, const QList<qsizetype> &path = {})
    {
        if (destination == screen && path == folderPath)
            return;
        screenPages[static_cast<int>(screen)] = folderPath.isEmpty() ? page : folderPath.first() / capacity();
        screen = destination;
        folderPath = path;
        page = folderPath.isEmpty() ? screenPages[static_cast<int>(screen)] : 0;
        render();
        tilesArea->horizontalScrollBar()->setValue(tilesArea->horizontalScrollBar()->minimum());
        tilesArea->verticalScrollBar()->setValue(tilesArea->verticalScrollBar()->minimum());
    }

    void openFolder(qsizetype index)
    {
        const auto &tiles = tilesAt(std::as_const(board), folderPath);
        if (index >= 0 && index < tiles.size() && tiles[index].folder) {
            folderPath.append(index);
            page = 0;
            render();
        }
    }

    qsizetype pageCount() const
    {
        const auto size = tilesAt(board, folderPath).size();
        return editing ? size / capacity() + 1
                       : qMax<qsizetype>(1, (size + capacity() - 1) / capacity());
    }

    void appendFolderChoices(BoardScreen destination, const QList<Tile> &tiles,
                             const QList<qsizetype> &path, const QString &label)
    {
        const int index = folderDestinations.size();
        folderDestinations.append({destination, path});
        screenSelector->addItem(label);
        if (destination == screen && path == folderPath)
            screenSelector->setCurrentIndex(index);
        for (qsizetype i = 0; i < tiles.size(); ++i) {
            if (!tiles[i].folder)
                continue;
            auto childPath = path;
            childPath.append(i);
            const auto childLabel = label + QStringLiteral(" / ") + tiles[i].label;
            appendFolderChoices(destination, tiles[i].children, childPath, childLabel);
            childPath.append(upperPath);
            appendFolderChoices(destination, tiles[i].upperFolder.tiles, childPath,
                                childLabel + QStringLiteral(" / ") + tiles[i].upperFolder.label);
            childPath.last() = lowerPath;
            appendFolderChoices(destination, tiles[i].lowerFolder.tiles, childPath,
                                childLabel + QStringLiteral(" / ") + tiles[i].lowerFolder.label);
        }
    }

    void syncFolderChoices()
    {
        const QSignalBlocker blocked(screenSelector);
        screenSelector->clear();
        folderDestinations.clear();
        appendFolderChoices(BoardScreen::Start, board.tiles, {}, tr("Main scene"));
        appendFolderChoices(BoardScreen::Upper, board.upperFolder.tiles, {}, board.upperFolder.label);
        appendFolderChoices(BoardScreen::Lower, board.lowerFolder.tiles, {}, board.lowerFolder.label);
    }

    QWidget *createLayoutPanel()
    {
        layoutPanel = new QWidget;
        auto *settings = new QGridLayout(layoutPanel);
        settings->setContentsMargins(0, 0, 0, 0);
        screenSelector = new QComboBox;
        screenSelector->setAccessibleName(tr("Board screen"));
        screenSelector->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        screenSelector->setMinimumContentsLength(16);
        auto *folderLabel = new QLabel(tr("Folder"));
        folderLabel->setBuddy(screenSelector);
        settings->addWidget(folderLabel, 0, 0);
        settings->addWidget(screenSelector, 0, 1, 1, 3);
        connect(screenSelector, &QComboBox::currentIndexChanged, this, [this](int index) {
            if (editing && index >= 0 && index < folderDestinations.size()) {
                const auto destination = folderDestinations.at(index);
                switchScreen(destination.screen, destination.path);
            }
        });
        const auto addControl = [&](const QString &name, QWidget *control, int index) {
            auto *label = new QLabel(name);
            label->setBuddy(control);
            control->setAccessibleName(name);
            settings->addWidget(label, 1 + index / 4, 2 * (index % 4));
            settings->addWidget(control, 1 + index / 4, 2 * (index % 4) + 1);
        };
        const auto number = [](int min, int max) {
            auto *spin = new QSpinBox;
            spin->setRange(min, max);
            spin->setKeyboardTracking(false);
            return spin;
        };
        rowsControl = number(1, 8);
        columnsControl = number(1, 8);
        fontControl = number(8, 48);
        fontControl->setSuffix(tr(" pt"));
        wordControl = new QComboBox;
        wordControl->addItems({tr("Right"), tr("Left"), tr("Top"), tr("Below"), tr("Hidden")});
        sizeControl = new QComboBox;
        sizeControl->addItems({tr("Fit available space"), tr("Fixed size")});
        widthControl = number(64, 600);
        heightControl = number(64, 600);
        widthControl->setSuffix(tr(" px"));
        heightControl->setSuffix(tr(" px"));
        addControl(tr("Rows"), rowsControl, 0);
        addControl(tr("Columns"), columnsControl, 1);
        addControl(tr("Words"), wordControl, 2);
        addControl(tr("Font size"), fontControl, 3);
        addControl(tr("Tile sizing"), sizeControl, 4);
        addControl(tr("Width"), widthControl, 5);
        addControl(tr("Height"), heightControl, 6);
        const auto apply = [this] {
            Board next = board;
            next.rows = rowsControl->value();
            next.columns = columnsControl->value();
            next.fontSize = fontControl->value();
            next.labelPosition = static_cast<LabelPosition>(wordControl->currentIndex());
            next.fixedTileSize = sizeControl->currentIndex() == 1;
            next.tileWidth = widthControl->value();
            next.tileHeight = heightControl->value();
            if (!save(next))
                syncLayoutControls();
        };
        for (auto *spin : {rowsControl, columnsControl, fontControl, widthControl, heightControl})
            connect(spin, &QSpinBox::valueChanged, this, apply);
        connect(wordControl, &QComboBox::currentIndexChanged, this, apply);
        connect(sizeControl, &QComboBox::currentIndexChanged, this, apply);
        layoutPanel->hide();
        return layoutPanel;
    }

    void syncLayoutControls()
    {
        const QSignalBlocker rows(rowsControl), columns(columnsControl), font(fontControl),
            words(wordControl), sizing(sizeControl), width(widthControl), height(heightControl);
        rowsControl->setValue(board.rows);
        columnsControl->setValue(board.columns);
        fontControl->setValue(board.fontSize);
        wordControl->setCurrentIndex(static_cast<int>(board.labelPosition));
        sizeControl->setCurrentIndex(board.fixedTileSize ? 1 : 0);
        widthControl->setValue(board.tileWidth);
        heightControl->setValue(board.tileHeight);
        widthControl->setEnabled(board.fixedTileSize);
        heightControl->setEnabled(board.fixedTileSize);
    }

    void loadMedia(const QString &directory)
    {
        media->clear();
        for (const auto &file : QDir(directory).entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase)) {
            if (!isSound(file) && !isPicture(file))
                continue;
            auto *item = new QListWidgetItem(file.fileName(), media);
            item->setData(Qt::UserRole, file.absoluteFilePath());
            if (isPicture(file))
                item->setIcon(QIcon(file.absoluteFilePath()));
        }
    }

    QString embeddedPictureDirectory() const
    {
        return QDir(mediaRoot).filePath(QStringLiteral("images"));
    }

    QString embeddedPictureFor(const QString &sound) const
    {
        return extractMp3Picture(sound, embeddedPictureDirectory());
    }

    void extractBoardPictures()
    {
        if (QStandardPaths::findExecutable(QStringLiteral("ffmpeg")).isEmpty()) {
            QMessageBox::information(this, tr("Embedded pictures"), tr("FFmpeg is needed to extract embedded MP3 pictures."));
            return;
        }
        Board next = board;
        QHash<QString, QString> extracted;
        int found = 0;
        int assigned = 0;
        const auto visit = [&](auto &&self, QList<Tile> &tiles) -> void {
            for (auto &tile : tiles) {
                if (tile.folder) {
                    self(self, tile.children);
                    self(self, tile.upperFolder.tiles);
                    self(self, tile.lowerFolder.tiles);
                    continue;
                }
                if (!tile.sound.endsWith(QStringLiteral(".mp3"), Qt::CaseInsensitive))
                    continue;
                if (!extracted.contains(tile.sound))
                    extracted.insert(tile.sound, embeddedPictureFor(tile.sound));
                const auto picture = extracted.value(tile.sound);
                if (picture.isEmpty())
                    continue;
                ++found;
                if (tile.image.isEmpty()) {
                    tile.image = picture;
                    ++assigned;
                }
            }
        };
        visit(visit, next.tiles);
        visit(visit, next.upperFolder.tiles);
        visit(visit, next.lowerFolder.tiles);
        if (assigned && !save(next))
            return;
        loadMedia(embeddedPictureDirectory());
        statusBar()->showMessage(tr("Found embedded pictures on %1 sound buttons and assigned %2 missing pictures.")
                                     .arg(found).arg(assigned), 6000);
    }

    void appendFolder(QList<Tile> &tiles, const QString &path, const QString &pictures = {})
    {
        const QDir folder(path);
        QHash<QString, QString> images;
        const QStringList pictureDirs = pictures.isEmpty()
            ? QStringList{path, folder.filePath("IMAGES")} : QStringList{pictures};
        for (const auto &pictureDir : pictureDirs) {
            for (const auto &file : QDir(pictureDir).entryInfoList(QDir::Files, QDir::Name)) {
                if (isPicture(file))
                    images.insert(file.completeBaseName().toCaseFolded(), file.absoluteFilePath());
            }
        }
        for (const auto &file : folder.entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase)) {
            if (!isSound(file))
                continue;
            const auto sound = file.absoluteFilePath();
            if (std::any_of(tiles.cbegin(), tiles.cend(), [&](const Tile &tile) { return tile.sound == sound; }))
                continue;
            auto image = images.value(file.completeBaseName().toCaseFolded());
            if (image.isEmpty())
                image = embeddedPictureFor(sound);
            tiles.append({file.completeBaseName(), sound, image});
        }
    }

    void importFolder(const QString &folder, const QString &pictures = {})
    {
        Board next = board;
        auto &tiles = tilesAt(next, folderPath);
        const auto count = tiles.size();
        appendFolder(tiles, folder, pictures);
        if (tiles.size() == count)
            statusBar()->showMessage(tr("No new WAV or MP3 files in this folder."), 5000);
        else
            save(next);
        loadMedia(folder);
    }

    void handleDrop(const QMimeData *mime, qsizetype target)
    {
        Board next = board;
        auto &current = tilesAt(next, folderPath);
        if (mime->hasFormat(tileMime)) {
            bool ok = false;
            const auto source = mime->data(tileMime).toLongLong(&ok);
            if (ok && source >= 0 && source < current.size() && source != target) {
                if (target < current.size() && current[target].folder) {
                    const Tile moved = current[source];
                    current[source] = Tile{};
                    current[target].children.append(moved);
                } else {
                    if (target >= current.size())
                        current.resize(target + 1);
                    current.swapItemsAt(source, target);
                }
                trimTiles(current);
                save(next);
            }
            return;
        }
        const bool intoFolder = target < current.size() && current[target].folder;
        auto &tiles = intoFolder ? current[target].children : current;
        if (intoFolder)
            target = tiles.size();
        QList<QFileInfo> files;
        for (const auto &url : mime->urls()) {
            if (url.isLocalFile())
                files.append(QFileInfo(url.toLocalFile()));
        }
        if (files.size() == 1 && files.first().isDir()) {
            if (intoFolder) {
                appendFolder(tiles, files.first().absoluteFilePath());
                save(next);
            } else {
                importFolder(files.first().absoluteFilePath());
            }
            return;
        }
        QHash<QString, Tile> pairs;
        QStringList order;
        for (const auto &file : files) {
            if (!file.isFile() || (!isSound(file) && !isPicture(file)))
                continue;
            const auto name = file.completeBaseName().toCaseFolded();
            if (!pairs.contains(name)) {
                order.append(name);
                pairs[name].label = file.completeBaseName();
            }
            if (isSound(file))
                pairs[name].sound = file.absoluteFilePath();
            else
                pairs[name].image = file.absoluteFilePath();
        }
        if (order.size() == 1 && target < tiles.size() && !tiles[target].label.isEmpty()) {
            auto &tile = tiles[target];
            const auto incoming = pairs.value(order.first());
            if (!incoming.sound.isEmpty()) {
                tile.sound = incoming.sound;
                tile.label = QFileInfo(incoming.sound).completeBaseName();
                tile.playback = incoming.playback;
            }
            if (!incoming.image.isEmpty())
                tile.image = incoming.image;
            else if (!incoming.sound.isEmpty() && tile.image.isEmpty())
                tile.image = embeddedPictureFor(incoming.sound);
        } else if (!order.isEmpty()) {
            auto index = target;
            for (const auto &name : order) {
                while (index < tiles.size() && !tiles[index].label.isEmpty())
                    ++index;
                if (index >= tiles.size())
                    tiles.resize(index + 1);
                auto tile = pairs.value(name);
                if (tile.image.isEmpty())
                    tile.image = embeddedPictureFor(tile.sound);
                tiles[index++] = tile;
            }
        } else {
            statusBar()->showMessage(tr("Drop WAV, MP3, PNG, JPEG or WebP files."), 5000);
            return;
        }
        save(next);
    }

    static void trimTiles(QList<Tile> &tiles)
    {
        while (!tiles.isEmpty() && tiles.last().label.isEmpty())
            tiles.removeLast();
    }

    void render()
    {
        syncLayoutControls();
        active.clear();
        lastPress.clear();
        const auto &tiles = tilesAt(std::as_const(board), folderPath);
        const auto screenHeading = !onSideScreen()
            ? (profileId.isEmpty() ? QString{} : profileName(profileId)) : screenFolder(board).label;
        const auto heading = folderPath.isEmpty() || onSideScreen()
            ? screenHeading
            : tilesAt(std::as_const(board), folderPath.sliced(0, folderPath.size() - 1)).at(folderPath.last()).label;
        title->setText(heading);
        title->setVisible(!heading.isEmpty());
        backFolder->setVisible(!folderPath.isEmpty() || screen != BoardScreen::Start);
        syncFolderChoices();
        renameScreenFolderAction->setEnabled(editing && onSideScreen());
        page = qBound<qsizetype>(0, page, pageCount() - 1);
        pageLabel->setText(tr("%1 of %2").arg(page + 1).arg(pageCount()));
        previousPage->setEnabled(page > 0);
        nextPage->setEnabled(page + 1 < pageCount());
        auto *surface = new QWidget;
        surface->setObjectName("boardSurface");
        surface->setAttribute(Qt::WA_AcceptTouchEvents, !editing);
        surface->installEventFilter(tilesArea);
        auto *grid = new QGridLayout(surface);
        grid->setContentsMargins(0, 8, 0, 0);
        grid->setSpacing(12);
        if (board.fixedTileSize)
            grid->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        for (int row = 0; row < board.rows; ++row) {
            grid->setRowMinimumHeight(row, board.fixedTileSize ? board.tileHeight : 90);
            if (!board.fixedTileSize)
                grid->setRowStretch(row, 1);
        }
        for (int column = 0; column < board.columns; ++column) {
            grid->setColumnMinimumWidth(column, board.fixedTileSize ? board.tileWidth : 92);
            if (!board.fixedTileSize)
                grid->setColumnStretch(column, 1);
        }
        for (int slot = 0; slot < capacity(); ++slot) {
            const qsizetype index = page * capacity() + slot;
            const bool filled = index < tiles.size() && !tiles[index].label.isEmpty();
            if (!filled && !editing)
                continue;
            const auto tile = filled ? tiles[index] : Tile{};
            QPushButton *button;
            if (editing) {
                auto *editable = new EditTile;
                editable->index = filled ? index : -1;
                editable->opened = [this, index] { editTile(index); };
                if (filled)
                    connect(&editable->clickTimer, &QTimer::timeout, this, [this, editable, tile, index] {
                        if (tile.folder)
                            openFolder(index);
                        else
                            play(tile, editable);
                    });
                editable->dropped = [this](auto *mime, qsizetype target) { handleDrop(mime, target); };
                if (!filled)
                    editable->dropped = [this, index](auto *mime, qsizetype) { handleDrop(mime, index); };
                editable->setAcceptDrops(true);
                editable->setContextMenuPolicy(Qt::CustomContextMenu);
                connect(editable, &QWidget::customContextMenuRequested, this, [this, editable, index, filled, tile](const QPoint &point) {
                    QMenu menu;
                    menu.addAction(filled ? (tile.folder ? tr("Folder controls") : tr("Tile controls")) : tr("New tile"), editable->opened);
                    if (!filled)
                        menu.addAction(tr("New folder…"), this, [this, index] { editTile(index, true); });
                    if (tile.folder)
                        menu.addAction(tr("Open folder"), this, [this, index] { openFolder(index); });
                    if (filled && !folderPath.isEmpty()) {
                        menu.addAction(tr("Move to parent folder"), this, [this, index] {
                            Board next = board;
                            auto &current = tilesAt(next, folderPath);
                            const Tile moved = current[index];
                            current[index] = Tile{};
                            trimTiles(current);
                            tilesAt(next, folderPath.sliced(0, folderPath.size() - 1)).append(moved);
                            save(next);
                        });
                    }
                    if (filled)
                        menu.addAction(tile.folder ? tr("Remove folder") : tr("Remove tile"), this, [this, index, tile] {
                            if (tile.folder && (!tile.children.isEmpty() || !tile.upperFolder.tiles.isEmpty()
                                                || !tile.lowerFolder.tiles.isEmpty())
                                && QMessageBox::question(this, tr("Remove folder"), tr("Remove this folder and all its contents?")) != QMessageBox::Yes)
                                return;
                            Board next = board;
                            auto &current = tilesAt(next, folderPath);
                            current[index] = Tile{};
                            trimTiles(current);
                            save(next);
                        });
                    menu.exec(editable->mapToGlobal(point));
                });
                button = editable;
            } else {
                button = new QPushButton;
                connect(button, &QPushButton::clicked, this, [this, button, tile, index] {
                    if (tile.folder)
                        openFolder(index);
                    else
                        play(tile, button);
                });
            }
            button->installEventFilter(tilesArea);
            button->setAttribute(Qt::WA_AcceptTouchEvents, !editing);
            button->setProperty("boardTile", true);
            button->setProperty("emptyTile", !filled);
            button->setAccessibleName(filled ? (tile.folder ? tr("%1 folder").arg(tile.label) : tile.label) : tr("Drop files"));
            if (board.fixedTileSize)
                button->setFixedSize(board.tileWidth, board.tileHeight);
            else
                button->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
            if (filled)
                setTileContent(button, tile);
            else
                button->setText(tr("Drop files"));
            grid->addWidget(button, slot / board.columns, slot % board.columns);
        }
        if (!editing && tiles.isEmpty())
            grid->addWidget(new QLabel(folderPath.isEmpty() && screen == BoardScreen::Start
                ? tr("Open Edit mode to build your board.") : tr("This folder is empty. Open Edit mode to add buttons.")), 0, 0, 1, board.columns, Qt::AlignCenter);
        if (auto *previous = tilesArea->takeWidget()) {
            previous->hide();
            previous->deleteLater();
        }
        tilesArea->setWidget(surface);
    }

    void setTileContent(QPushButton *button, const Tile &tile)
    {
        QPixmap image(tile.image);
        const bool defaultFolderIcon = tile.folder && image.isNull();
        if (defaultFolderIcon)
            image = QIcon::fromTheme(QStringLiteral("folder"), style()->standardIcon(QStyle::SP_DirIcon)).pixmap(128, 128);
        const auto position = defaultFolderIcon && board.labelPosition == LabelPosition::Hidden
            ? LabelPosition::Bottom : board.labelPosition;
        const bool hidden = position == LabelPosition::Hidden;
        const bool vertical = position == LabelPosition::Top || position == LabelPosition::Bottom;
        auto *layout = new QBoxLayout(vertical ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight, button);
        const int margin = hidden ? 3 : 6;
        layout->setContentsMargins(margin, margin, margin, margin);
        layout->setSpacing(5);
        const auto makeLabel = [button] {
            auto *label = new QLabel(button);
            label->setTextFormat(Qt::PlainText);
            label->setAttribute(Qt::WA_TransparentForMouseEvents);
            label->setAlignment(Qt::AlignCenter);
            return label;
        };
        auto *word = makeLabel();
        QFont font = word->font();
        font.setPointSize(board.fontSize);
        font.setBold(true);
        word->setFont(font);
        word->setText(tile.label);
        word->setWordWrap(true);
        if (position == LabelPosition::Left || position == LabelPosition::Top)
            layout->addWidget(word, 1);
        if (!image.isNull()) {
            layout->addWidget(new TilePicture(image, hidden, button), 2);
        } else if (hidden) {
            auto *picture = makeLabel();
            picture->setText(tile.sound.isEmpty() ? QStringLiteral("●") : QStringLiteral("♪"));
            layout->addWidget(picture, 1);
        }
        if (position == LabelPosition::Right || position == LabelPosition::Bottom)
            layout->addWidget(word, 1);
        if (hidden)
            word->hide();
        if (tile.folder && !defaultFolderIcon) {
            auto *folderBadge = makeLabel();
            folderBadge->setPixmap(style()->standardIcon(QStyle::SP_DirIcon).pixmap(24, 24));
            layout->addWidget(folderBadge);
        }
    }

    void exportBoard()
    {
        QDialog options(this);
        options.setWindowTitle(tr("Export board package"));
        QVBoxLayout fields(&options);
        QCheckBox pictures(tr("Include pictures"));
        QCheckBox sounds(tr("Include sounds"));
        pictures.setChecked(true);
        sounds.setChecked(true);
        fields.addWidget(&pictures);
        fields.addWidget(&sounds);
        QDialogButtonBox buttons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        fields.addWidget(&buttons);
        connect(&buttons, &QDialogButtonBox::accepted, &options, &QDialog::accept);
        connect(&buttons, &QDialogButtonBox::rejected, &options, &QDialog::reject);
        if (options.exec() != QDialog::Accepted)
            return;
        auto file = QFileDialog::getSaveFileName(this, tr("Save board package"), {}, tr("aVoice package (*.avoice)"));
        if (file.isEmpty())
            return;
        if (!file.endsWith(".avoice", Qt::CaseInsensitive))
            file += ".avoice";
        QString error;
        if (!exportPackage(file, board, pictures.isChecked(), sounds.isChecked(), error))
            QMessageBox::warning(this, tr("Could not export board"), error);
    }

    void openPackage()
    {
        const auto file = QFileDialog::getOpenFileName(this, tr("Open board package"), {}, tr("aVoice package (*.avoice)"));
        if (file.isEmpty())
            return;
        if (QMessageBox::question(this, tr("Open board package"),
                                  tr("Replace the current board? Its existing configuration will be backed up."))
            != QMessageBox::Yes)
            return;
        QDir().mkpath(mediaRoot);
        QTemporaryDir mediaDirectory(QDir(mediaRoot).filePath("package-XXXXXX"));
        Board next;
        QString error;
        if (!mediaDirectory.isValid() || !importPackage(file, mediaDirectory.path(), next, error)) {
            QMessageBox::warning(this, tr("Could not import board"), error.isEmpty() ? mediaDirectory.errorString() : error);
            return;
        }
        if (save(next, true))
            mediaDirectory.setAutoRemove(false);
    }

    void play(const Tile &tile, QPushButton *button = nullptr)
    {
        if (tile.sound.isEmpty())
            return;
        const auto now = clock.elapsed();
        const auto last = lastPress.value(button, -1);
        if (button && !canPlay(tile, active.value(button) > 0, last < 0 ? -1 : now - last))
            return;

        QString path = tile.sound;
        if (path.startsWith(demoPrefix)) {
            if (!toneFiles.contains(path))
                toneFiles.insert(path, makeTone(tones, path.mid(demoPrefix.size()).toInt()));
            path = toneFiles.value(path);
        }
        const QUrl source(path);
        const bool contentUrl = source.scheme() == QStringLiteral("content");
        if (!contentUrl && !QFileInfo(path).isFile()) {
            statusBar()->showMessage(tr("Sound file is unavailable: %1").arg(tile.label), 6000);
            return;
        }

        auto *player = new QMediaPlayer(this);
        auto *audio = new QAudioOutput(player);
        audio->setVolume(tile.volume / 100.f);
        player->setAudioOutput(audio);
        if (button) {
            ++active[button];
            lastPress[button] = now;
        }
        const auto finish = [this, player, guard = QPointer<QPushButton>(button)] {
            if (player->property("finished").toBool())
                return;
            player->setProperty("finished", true);
            if (guard && --active[guard] <= 0)
                active.remove(guard);
            player->deleteLater();
        };
        connect(player, &QMediaPlayer::mediaStatusChanged, this,
                [finish](auto status) {
                    if (status == QMediaPlayer::EndOfMedia || status == QMediaPlayer::InvalidMedia)
                        finish();
                });
        connect(player, &QMediaPlayer::errorOccurred, this, [this, finish](auto, const QString &message) {
            statusBar()->showMessage(tr("Could not play sound: %1").arg(message), 6000);
            finish();
        });
        player->setSource(contentUrl ? source : QUrl::fromLocalFile(path));
        player->play();
    }

    bool editTile(qsizetype index, bool newFolder = false)
    {
        const Tile original = tilesAt(std::as_const(board), folderPath).value(index);
        QDialog dialog(this);
        dialog.setWindowTitle(original.label.isEmpty() ? tr("New tile") : tr("Tile controls"));
        auto *form = new QFormLayout(&dialog);
        auto *type = new QComboBox;
        type->addItems({tr("Picture button"), tr("Folder")});
        type->setCurrentIndex(original.folder || newFolder ? 1 : 0);
        if (original.label.isEmpty())
            form->addRow(tr("Type"), type);
        else
            type->hide();
        type->setParent(&dialog);
        auto *label = new QLineEdit(original.label);
        auto *sound = new QLineEdit(original.sound);
        auto *image = new QLineEdit(original.image);
        connect(sound, &QLineEdit::textChanged, label, [label](const QString &value) {
            const auto path = value.trimmed();
            if (path.isEmpty())
                return;
            const QUrl url(path);
            const auto name = QFileInfo(url.isLocalFile() || url.scheme() == QStringLiteral("content")
                ? url.fileName() : path).completeBaseName();
            if (!name.isEmpty())
                label->setText(name);
        });
        const auto picker = [&](QLineEdit *field, const QString &filter, bool isSound) {
            auto *row = new QWidget;
            auto *layout = new QHBoxLayout(row);
            layout->setContentsMargins(0, 0, 0, 0);
            auto *browse = new QPushButton(tr("Browse…"));
            layout->addWidget(field);
            layout->addWidget(browse);
            connect(browse, &QPushButton::clicked, &dialog, [&, field, filter, isSound] {
                auto &location = isSound ? soundLocation : pictureLocation;
                const auto url = QFileDialog::getOpenFileUrl(&dialog, tr("Choose file"), location, filter);
                if (!url.isEmpty()) {
                    location = url.adjusted(QUrl::RemoveFilename);
                    field->setText(url.isLocalFile() ? url.toLocalFile() : url.toString());
                    if (label->text().trimmed().isEmpty())
                        label->setText(QFileInfo(url.fileName()).completeBaseName());
                    if (isSound && image->text().trimmed().isEmpty())
                        image->setText(embeddedPictureFor(field->text()));
                }
            });
            return row;
        };
        auto *volume = new QSpinBox;
        volume->setRange(0, 100);
        volume->setSuffix("%");
        volume->setValue(original.volume);
        auto *mode = new QComboBox;
        mode->addItems({tr("Play on every press"), tr("Wait until sound finishes"), tr("Wait a set time")});
        mode->setCurrentIndex(static_cast<int>(original.playback));
        connect(sound, &QLineEdit::textChanged, mode, [mode](const QString &value) {
            if (!value.trimmed().isEmpty())
                mode->setCurrentIndex(static_cast<int>(Tile{}.playback));
        });
        auto *delay = new QDoubleSpinBox;
        delay->setRange(0, 60);
        delay->setSuffix(tr(" s"));
        delay->setValue(original.cooldownMs / 1000.);
        delay->setEnabled(original.playback == Playback::Cooldown);
        connect(mode, &QComboBox::currentIndexChanged, delay, [delay](int i) {
            delay->setEnabled(i == static_cast<int>(Playback::Cooldown));
        });
        form->addRow(tr("Name"), label);
        auto *soundRow = picker(sound, tr("Audio (*.wav *.mp3);;All files (*)"), true);
        form->addRow(tr("Sound"), soundRow);
        auto *imageRow = picker(image, tr("Images (*.png *.jpg *.jpeg *.webp);;All files (*)"), false);
        auto *useEmbedded = new QPushButton(tr("Use embedded picture"));
        imageRow->layout()->addWidget(useEmbedded);
        connect(useEmbedded, &QPushButton::clicked, &dialog, [&] {
            const auto path = embeddedPictureFor(sound->text().trimmed());
            if (path.isEmpty()) {
                QMessageBox::information(&dialog, tr("Embedded picture"), tr("No embedded MP3 picture could be extracted."));
                return;
            }
            image->setText(path);
        });
        form->addRow(tr("Picture"), imageRow);
        form->addRow(tr("Volume"), volume);
        form->addRow(tr("Press behavior"), mode);
        form->addRow(tr("Time between presses"), delay);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        auto *preview = buttons->addButton(tr("Preview sound"), QDialogButtonBox::ActionRole);
        form->addRow(buttons);
        const auto updateType = [&] {
            const bool folder = type->currentIndex() == 1;
            dialog.setWindowTitle(folder ? (original.label.isEmpty() ? tr("New folder") : tr("Folder controls"))
                                         : (original.label.isEmpty() ? tr("New tile") : tr("Tile controls")));
            for (auto *field : {soundRow, static_cast<QWidget *>(volume), static_cast<QWidget *>(mode), static_cast<QWidget *>(delay)})
                form->setRowVisible(field, !folder);
            useEmbedded->setVisible(!folder);
            preview->setVisible(!folder);
        };
        connect(type, &QComboBox::currentIndexChanged, &dialog, updateType);
        updateType();
        const auto edited = [&] {
            Tile tile{label->text().trimmed(), sound->text().trimmed(), image->text().trimmed(),
                      volume->value(), static_cast<Playback>(mode->currentIndex()), qRound(delay->value() * 1000)};
            tile.folder = type->currentIndex() == 1;
            if (tile.folder) {
                tile.sound.clear();
                tile.children = original.children;
                tile.upperFolder = original.upperFolder;
                tile.lowerFolder = original.lowerFolder;
            }
            return tile;
        };
        connect(preview, &QPushButton::clicked, &dialog, [&] { play(edited()); });
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
            auto tile = edited();
            if (tile.label.isEmpty()) {
                QMessageBox::information(&dialog, tr("Tile needs a name"), tr("Enter a name for this tile."));
                return;
            }
            if (!tile.folder && tile.image.isEmpty())
                tile.image = embeddedPictureFor(tile.sound);
            Board next = board;
            auto &tiles = tilesAt(next, folderPath);
            if (index >= tiles.size())
                tiles.resize(index + 1);
            tiles[index] = tile;
            if (save(next))
                dialog.accept();
        });
        return dialog.exec() == QDialog::Accepted;
    }

    bool save(const Board &next, bool resetNavigation = false)
    {
        QString error;
        const auto filename = QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss-zzz")
                              + "_" + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8) + ".json";
        const auto backup = QDir(backups).filePath(filename);
        Board previous = board;
        const bool backupReady = damagedConfig
            || (((!QFile::exists(config)) || readBoard(config, previous, error))
                && writeBoard(backup, previous, error));
        if (!backupReady || !writeBoard(config, next, error)) {
            QMessageBox::warning(this, tr("Could not save the board"), error);
            return false;
        }
        damagedConfig = false;
        board = next;
        if (resetNavigation)
            resetScreenNavigation();
        render();
        statusBar()->showMessage(tr("Board saved"), 3000);
        return true;
    }

    void restore()
    {
        const QDir directory(backups);
        const auto names = directory.entryList({"*.json"}, QDir::Files, QDir::Name | QDir::Reversed);
        if (names.isEmpty()) {
            QMessageBox::information(this, tr("Restore a backup"), tr("Backups appear after your first change."));
            return;
        }
        QStringList labels;
        for (const auto &name : names) {
            const auto date = QDateTime::fromString(name.left(23), "yyyy-MM-dd_HH-mm-ss-zzz");
            labels << tr("%1 (%2)").arg(QLocale().toString(date, QLocale::ShortFormat), name.mid(24, 8));
        }
        bool ok = false;
        const auto selected = QInputDialog::getItem(this, tr("Restore a backup"), tr("Choose a saved version"), labels, 0, false, &ok);
        if (!ok)
            return;
        Board previous;
        QString error;
        if (readBoard(directory.filePath(names.at(labels.indexOf(selected))), previous, error))
            save(previous, true);
        else
            QMessageBox::warning(this, tr("Could not restore the board"), error);
    }
};
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("aVoice");
    app.setApplicationName("aVoice");
    BoardWindow window(app.arguments().mid(1));
    window.show();
    return app.exec();
}
