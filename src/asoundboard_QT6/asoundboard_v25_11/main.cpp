#include "board.h"

#include <QtWidgets>
#include <QAudioOutput>
#include <QMediaPlayer>
#include <QTemporaryDir>
#include <QUuid>
#include <algorithm>
#include <cmath>

namespace {
const QString demoPrefix = QStringLiteral("demo:");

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

class BoardWindow : public QMainWindow {
public:
    explicit BoardWindow(const QStringList &directories)
    {
        setWindowTitle(tr("aVoice"));
        resize(860, 560);
        const auto data = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        config = QDir(data).filePath("board.json");
        backups = QDir(data).filePath("backups");
        QDir().mkpath(backups);
        clock.start();

        auto *body = new QWidget;
        auto *layout = new QVBoxLayout(body);
        layout->setContentsMargins(20, 14, 20, 18);
        auto *header = new QHBoxLayout;
        auto *title = new QLabel(tr("Soundboard"));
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
        header->addWidget(settings);
        layout->addLayout(header);

        tilesArea = new QScrollArea;
        tilesArea->setFrameShape(QFrame::NoFrame);
        tilesArea->setWidgetResizable(true);
        layout->addWidget(tilesArea, 1);
        setCentralWidget(body);
        setStyleSheet(QStringLiteral(
            "QMainWindow, QScrollArea, QWidget#boardSurface { background: #f1f5f5; color: #123238; }"
            "QPushButton[boardTile=true] { background: white; color: #123238; border: 2px solid #a9c7c5;"
            "border-radius: 14px; padding: 10px; font-size: 20px; font-weight: 600; }"
            "QPushButton[boardTile=true]:focus { border-color: #145b60; }"
            "QPushButton[boardTile=true]:pressed { background: #c8e7e0; }"
            "QToolButton { padding: 8px; }"));

        addAction(tr("Add sound"), QKeySequence(Qt::CTRL | Qt::Key_N), [this] { editTile(-1); });
        addAction(tr("Import sound folder"), QKeySequence(Qt::CTRL | Qt::Key_I), [this] {
            const auto folder = QFileDialog::getExistingDirectory(this, tr("Import sound folder"));
            if (folder.isEmpty())
                return;
            Board next = board;
            appendFolder(next, folder);
            if (next.tiles.size() == board.tiles.size())
                statusBar()->showMessage(tr("No new WAV or MP3 files in this folder."), 5000);
            else
                save(next);
        });
        if (QDir(legacyDirectory).exists()) {
            addAction(tr("Import A Sound Board library"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_I), [this] {
                Board next = board;
                appendFolder(next, legacyDirectory);
                if (next.tiles.size() != board.tiles.size())
                    save(next);
                else
                    statusBar()->showMessage(tr("No new sounds to import."), 5000);
            });
        }
        addAction(tr("Tile controls"), QKeySequence(Qt::CTRL | Qt::Key_E), [this] {
            if (board.tiles.isEmpty())
                return;
            QStringList labels;
            for (qsizetype i = 0; i < board.tiles.size(); ++i)
                labels << tr("%1. %2").arg(i + 1).arg(board.tiles[i].label);
            bool ok = false;
            const auto selected = QInputDialog::getItem(this, tr("Tile controls"), tr("Tile"), labels, 0, false, &ok);
            if (ok)
                editTile(labels.indexOf(selected));
        });
        addAction(tr("Columns"), QKeySequence(Qt::CTRL | Qt::Key_L), [this] {
            bool ok = false;
            const int columns = QInputDialog::getInt(this, tr("Board layout"), tr("Columns"), board.columns, 1, 8, 1, &ok);
            if (ok && columns != board.columns) {
                Board next = board;
                next.columns = columns;
                save(next);
            }
        });
        addAction(tr("Restore a backup"), QKeySequence(Qt::CTRL | Qt::Key_R), [this] { restore(); });

        QString error;
        if (QFile::exists(config)) {
            if (!readBoard(config, board, error)) {
                damagedConfig = true;
                statusBar()->showMessage(tr("Board could not be loaded. Choose Restore a backup from Settings."));
            }
        } else {
            board.tiles = {
                {tr("Soft chime"), demoPrefix + "440", {}, 65},
                {tr("High chime"), demoPrefix + "660", {}, 65, Playback::WaitForFinish},
                {tr("Low chime"), demoPrefix + "330", {}, 65, Playback::Cooldown}
            };
        }
        if (!directories.isEmpty()) {
            Board next;
            next.columns = board.columns;
            for (const auto &folder : directories)
                appendFolder(next, folder);
            if (!next.tiles.isEmpty())
                board = next;
        }
        render();
    }

private:
    Board board;
    QString config;
    QString backups;
    const QString legacyDirectory = QStringLiteral("/usr/share/ashersprograms/asoundboard/snd");
    QTemporaryDir tones;
    QHash<QString, QString> toneFiles;
    QElapsedTimer clock;
    QHash<QPushButton *, qint64> lastPress;
    QHash<QPushButton *, int> active;
    QScrollArea *tilesArea = nullptr;
    QMenu *boardMenu = nullptr;
    bool damagedConfig = false;

    void addAction(const QString &label, const QKeySequence &shortcut, std::function<void()> action)
    {
        auto *item = boardMenu->addAction(label);
        item->setShortcut(shortcut);
        QWidget::addAction(item);
        connect(item, &QAction::triggered, this, std::move(action));
    }

    static void appendFolder(Board &next, const QString &path)
    {
        const QDir folder(path);
        const QDir images(folder.filePath("IMAGES"));
        for (const auto &file : folder.entryInfoList({"*.wav", "*.mp3"}, QDir::Files, QDir::Name | QDir::IgnoreCase)) {
            const auto sound = file.absoluteFilePath();
            if (std::any_of(next.tiles.cbegin(), next.tiles.cend(), [&](const Tile &tile) { return tile.sound == sound; }))
                continue;
            const auto image = images.absoluteFilePath(file.completeBaseName() + ".png");
            next.tiles.append({file.completeBaseName(), sound, QFile::exists(image) ? image : QString{}});
        }
    }

    void render()
    {
        active.clear();
        lastPress.clear();
        auto *surface = new QWidget;
        surface->setObjectName("boardSurface");
        surface->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(surface, &QWidget::customContextMenuRequested, this, [this, surface](const QPoint &point) {
            boardMenu->popup(surface->mapToGlobal(point));
        });
        auto *grid = new QGridLayout(surface);
        grid->setContentsMargins(0, 8, 0, 0);
        grid->setSpacing(12);
        if (board.tiles.isEmpty()) {
            auto *add = new QPushButton(tr("Add your first sound"));
            connect(add, &QPushButton::clicked, this, [this] { editTile(-1); });
            grid->addWidget(add, 0, 0, Qt::AlignCenter);
        }
        for (qsizetype i = 0; i < board.tiles.size(); ++i) {
            const auto tile = board.tiles[i];
            auto *button = new QPushButton(tile.label);
            button->setProperty("boardTile", true);
            button->setMinimumSize(92, 108);
            button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            button->setAccessibleName(tile.label);
            if (!tile.image.isEmpty()) {
                button->setIcon(QIcon(tile.image));
                button->setIconSize(QSize(42, 42));
            }
            connect(button, &QPushButton::clicked, this, [this, button, tile] { play(tile, button); });
            button->setContextMenuPolicy(Qt::CustomContextMenu);
            connect(button, &QWidget::customContextMenuRequested, this, [this, i, button](const QPoint &point) {
                QMenu menu;
                menu.addAction(tr("Tile controls"), this, [this, i] { editTile(i); });
                menu.addAction(tr("Add sound"), this, [this] { editTile(-1); });
                auto *settings = menu.addMenu(tr("Board settings"));
                settings->addActions(boardMenu->actions());
                menu.exec(button->mapToGlobal(point));
            });
            grid->addWidget(button, i / board.columns, i % board.columns);
        }
        if (auto *previous = tilesArea->takeWidget()) {
            previous->hide();
            previous->deleteLater();
        }
        tilesArea->setWidget(surface);
    }

    void play(const Tile &tile, QPushButton *button = nullptr)
    {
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

    void editTile(qsizetype index)
    {
        const Tile original = index < 0 ? Tile{} : board.tiles[index];
        QDialog dialog(this);
        dialog.setWindowTitle(index < 0 ? tr("Add sound") : tr("Tile controls"));
        auto *form = new QFormLayout(&dialog);
        auto *label = new QLineEdit(original.label);
        auto *sound = new QLineEdit(original.sound);
        auto *image = new QLineEdit(original.image);
        const auto picker = [&](QLineEdit *field, const QString &filter, bool isSound) {
            auto *row = new QWidget;
            auto *layout = new QHBoxLayout(row);
            layout->setContentsMargins(0, 0, 0, 0);
            auto *browse = new QPushButton(tr("Browse…"));
            layout->addWidget(field);
            layout->addWidget(browse);
            connect(browse, &QPushButton::clicked, &dialog, [&, field, filter, isSound] {
                const auto url = QFileDialog::getOpenFileUrl(&dialog, tr("Choose file"), {}, filter);
                if (!url.isEmpty()) {
                    field->setText(url.isLocalFile() ? url.toLocalFile() : url.toString());
                    if (isSound && label->text().trimmed().isEmpty())
                        label->setText(QFileInfo(url.fileName()).completeBaseName());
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
        auto *delay = new QDoubleSpinBox;
        delay->setRange(0, 60);
        delay->setSuffix(tr(" s"));
        delay->setValue(original.cooldownMs / 1000.);
        delay->setEnabled(original.playback == Playback::Cooldown);
        connect(mode, &QComboBox::currentIndexChanged, delay, [delay](int i) {
            delay->setEnabled(i == static_cast<int>(Playback::Cooldown));
        });
        form->addRow(tr("Name"), label);
        form->addRow(tr("Sound"), picker(sound, tr("Audio (*.wav *.mp3);;All files (*)"), true));
        form->addRow(tr("Picture"), picker(image, tr("Images (*.png *.jpg *.jpeg *.webp);;All files (*)"), false));
        form->addRow(tr("Volume"), volume);
        form->addRow(tr("Press behavior"), mode);
        form->addRow(tr("Time between presses"), delay);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        auto *preview = buttons->addButton(tr("Preview sound"), QDialogButtonBox::ActionRole);
        form->addRow(buttons);
        const auto edited = [&] {
            return Tile{label->text().trimmed(), sound->text().trimmed(), image->text().trimmed(),
                        volume->value(), static_cast<Playback>(mode->currentIndex()), qRound(delay->value() * 1000)};
        };
        connect(preview, &QPushButton::clicked, &dialog, [&] { play(edited()); });
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
            const auto tile = edited();
            if (tile.label.isEmpty() || tile.sound.isEmpty()) {
                QMessageBox::information(&dialog, tr("Tile needs a name and sound"), tr("Enter a name and choose a sound file."));
                return;
            }
            Board next = board;
            if (index < 0)
                next.tiles.append(tile);
            else
                next.tiles[index] = tile;
            if (save(next))
                dialog.accept();
        });
        dialog.exec();
    }

    bool save(const Board &next)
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
            save(previous);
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
