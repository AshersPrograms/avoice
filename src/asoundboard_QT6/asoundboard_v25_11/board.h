#pragma once

#include <QString>
#include <QList>

enum class Playback { EveryPress, WaitForFinish, Cooldown };

struct Tile {
    QString label;
    QString sound;
    QString image;
    int volume = 80;
    Playback playback = Playback::EveryPress;
    int cooldownMs = 1000;
};

struct Board {
    QList<Tile> tiles;
    int columns = 3;
};

bool canPlay(const Tile &tile, bool busy, qint64 msSinceLastPress);
bool readBoard(const QString &path, Board &board, QString &error);
bool writeBoard(const QString &path, const Board &board, QString &error);
