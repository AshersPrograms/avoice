#include "board.h"

#include <QFile>
#include <QTemporaryDir>
#include <cstdlib>

int main()
{
    Tile tile{QStringLiteral("Hello"), QStringLiteral("/media/a sound.wav"), QString(), 35};
    if (!canPlay(tile, true, 0))
        return EXIT_FAILURE;
    tile.playback = Playback::WaitForFinish;
    if (canPlay(tile, true, 5000) || !canPlay(tile, false, 0))
        return EXIT_FAILURE;
    tile.playback = Playback::Cooldown;
    if (!canPlay(tile, false, -1) || canPlay(tile, false, 999) || !canPlay(tile, true, 1000))
        return EXIT_FAILURE;

    QTemporaryDir dir;
    QString error;
    Board loaded;
    const auto file = dir.filePath(QStringLiteral("board.json"));
    const auto backup = dir.filePath(QStringLiteral("backup.json"));
    if (!writeBoard(file, Board{{tile}, 4}, error) || !readBoard(file, loaded, error)
        || loaded.tiles.size() != 1 || loaded.columns != 4
        || loaded.tiles.first().sound != tile.sound || loaded.tiles.first().volume != 35
        || loaded.tiles.first().playback != Playback::Cooldown
        || !writeBoard(backup, loaded, error) || !writeBoard(file, Board{}, error)
        || !readBoard(backup, loaded, error) || loaded.tiles.first().label != tile.label)
        return EXIT_FAILURE;

    QFile invalid(file);
    if (!invalid.open(QIODevice::WriteOnly) || invalid.write("{\"version\":2}") < 0)
        return EXIT_FAILURE;
    invalid.close();
    if (readBoard(file, loaded, error) || loaded.tiles.size() != 1)
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
