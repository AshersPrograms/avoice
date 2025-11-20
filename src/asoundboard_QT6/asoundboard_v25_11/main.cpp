#include <QApplication>
#include <QWidget>
#include <QPushButton>
#include <QDir>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QFileInfoList>
#include <QProcess>
#include <QIcon>
#include <QScreen>
#include <QStringList>
#include <QFileDialog>
#include <QFileInfo>
#include <QString>
#include <QSplashScreen>
#include <QTimer>
// #include <QDebug>
class GameButtonWidget : public QWidget {
public:
    GameButtonWidget(const QStringList& gamesDirectoryPaths, QWidget *parent = nullptr) : QWidget(parent) {
        auto layout = new QVBoxLayout(this); // Main layout
        auto scrollArea = new QScrollArea(this);
        auto containerWidget = new QWidget();
        auto gridLayout = new QGridLayout(containerWidget); // Use QGridLayout
        scrollArea->setWidget(containerWidget);
        scrollArea->setWidgetResizable(true);
        layout->addWidget(scrollArea);
        QScreen *screen = QGuiApplication::primaryScreen();
        QRect screenGeometry = screen->geometry();
        int screenWidth = screenGeometry.width();
        int rowCount;
        if(screenWidth > 1920 && screenWidth <= 5000){
            rowCount = 20;
        }else if(screenWidth > 1280 && screenWidth <= 1920){ // width is 5 per row
            rowCount = 10;
        }else if(screenWidth > 1024 && screenWidth <= 1280){ // width is 4 per row
            rowCount = 8;
        }else{ // screenWidth <= 1024 // width is 3 per row
            rowCount = 5;
        }
        QString defaultCoverLocation = ("/usr/share/ashersprograms/asoundboard/img/");
        QString defaultCoverPath = (defaultCoverLocation + "asoundboard_250x250.png");
        this->setWindowIcon(QIcon(defaultCoverLocation + "icon.png"));
        int i=0;
        bool fileExists;
        foreach(const QString &directoryPath, gamesDirectoryPaths){ // start of foreach 1
            QDir gamesDir(directoryPath);
            QDir coversDir = gamesDir.filePath("IMAGES");
            QStringList filters;
//            filters << "*.gen" << "*.GEN" << "*.smc" << "*.SMC" << "*.smd" << "*.SMD" << "*.iso" << "*.ISO" << "*.32x" << "*.bin" << "*.BIN" << ".Z64" << "*.z64" << ".n64" << "*.N64" << "*.nes" << "*.NES" << "*.sg" << "*.SG";
//            filters << "*.wav" << "*.WAV" << "*.mp3" << "*.MP3" << "*.AIFF" << "*.aiff" << "*.flac" << "*.FLAC" << "*.m4a" << "*.M4A" << "*.ogg" << "*.OGG";
            filters << "*.wav" << "*.WAV" << "*.mp3" << "*.MP3";
            QStringList gameFiles = gamesDir.entryList(filters, QDir::Files);
            int FilesCount = 0;
            foreach (const QString &file, gameFiles) { // start of foreach 2
                FilesCount++;
                fileExists=true;
                QPushButton *button = new QPushButton(QString("Game %1").arg(i + 1));
                int row = i / rowCount;
                int col = i % rowCount;
                if (row >= 2) col = i % rowCount;
                QString coverPath;
                QFileInfo fileInfo(file);
                QString extension = fileInfo.suffix();
                if(extension == "sg" || extension == "SG"){
                        coverPath = coversDir.filePath(file.chopped(3) + ".png"); // Remove .sg and add .png
                }else{
                        coverPath = coversDir.filePath(file.chopped(4) + ".png"); // Remove .smc and add .png
                }
                if (!QFile::exists(coverPath)) { // change the defaultCoverPath to the correct picture.
                    fileExists=false;
                    coverPath = defaultCoverPath; // this changes to the Logo now.
                }
                button->setFixedSize(150, 150);
                button->setIcon(QIcon(coverPath));
                if (fileExists){
                    button->setIconSize(QSize(275, 275)); 
                    button->setText(""); // if the picture is present then the name can be seen by hoovering over the button.
                }else{
                    button->setIconSize(QSize(100, 100)); 
                    button->setText(fileInfo.baseName()); // if the picture is NOT present then make the picture smaller and display the name on the button.
                }
                button->setToolTip(fileInfo.baseName()); // set on hoover pop up
                QString gamePath = gamesDir.filePath(file);
                QString gamePathOriginal = gamePath;
                connect(button, &QPushButton::clicked, this, [gamePath, extension](){
                    QString output = "/usr/bin/play " + gamePath;
                    output += " &";
                    system(output.toLocal8Bit());
                    // QApplication::quit();
                });
                gridLayout->addWidget(button, row, col);
                i++;
            }
            if(FilesCount == 0){ // There were no files found exiting.
                exit(1);
            }
        }
    }
};
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QStringList args = QCoreApplication::arguments();
    QStringList gamesDirectoryPaths;
    if (args.count() > 1) {
        for(int i = 1; i < args.count(); ++i) {
            gamesDirectoryPaths << args.at(i);
        }
    } else {
        // 
        // add this
        // 
        // if the directory $HOME/Music/A_Sound_Board
        // 
        //     const QString userConfigDir2 = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
        // 

        // QString selectedDirectory = QFileDialog::getExistingDirectory(nullptr, "A Sound Board Select Music Directory", "/home");
        QString selectedDirectory = "/usr/share/ashersprograms/asoundboard/snd";
        if (selectedDirectory.isEmpty()) { // User canceled or did not select a directory
            return 1; // Exit or handle appropriately
        } else {
            gamesDirectoryPaths << selectedDirectory; // Only append if not empty
        }
    }
    QSplashScreen *splash=new QSplashScreen;
    splash->setPixmap(QPixmap("/usr/share/ashersprograms/asoundboard/img/asoundboard_800x600.png"));
    splash->show();
    QTimer::singleShot(5500, splash, SLOT(close()));
    GameButtonWidget widget(gamesDirectoryPaths);
    widget.setWindowTitle("A Sound Board"); // Set the window title
    widget.showMaximized();
    app.connect(&app, SIGNAL(aboutToQuit()), &widget, SLOT(aboutToQuit()));
    return app.exec();
}
