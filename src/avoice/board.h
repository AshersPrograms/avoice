#pragma once

#include <QString>
#include <QList>

enum class Playback { EveryPress, WaitForFinish, Cooldown };

struct Tile;

struct ScreenFolder {
    QString label;
    QList<Tile> tiles;
};

struct Tile {
    QString label;
    QString sound;
    QString image;
    int volume = 80;
    Playback playback = Playback::WaitForFinish;
    int cooldownMs = 1000;
    bool folder = false;
    QList<Tile> children;
    ScreenFolder upperFolder{QStringLiteral("Top_Folder"), {}};
    ScreenFolder lowerFolder{QStringLiteral("Bottom_Folder"), {}};

};

enum class LabelPosition { Right, Left, Top, Bottom, Hidden };

struct Board {
    QList<Tile> tiles;
    int columns = 3;
    int rows = 2;
    LabelPosition labelPosition = LabelPosition::Right;
    int fontSize = 16;
    bool fixedTileSize = false;
    int tileWidth = 170;
    int tileHeight = 120;
    ScreenFolder upperFolder{QStringLiteral("Top_Folder"), {}};
    ScreenFolder lowerFolder{QStringLiteral("Bottom_Folder"), {}};
};

bool canPlay(const Tile &tile, bool busy, qint64 msSinceLastPress);
bool readBoard(const QString &path, Board &board, QString &error);
bool writeBoard(const QString &path, const Board &board, QString &error);

bool exportPackage(const QString &path, Board board, bool pictures, bool sounds, QString &error);
bool importPackage(const QString &path, const QString &mediaDirectory, Board &board, QString &error);
