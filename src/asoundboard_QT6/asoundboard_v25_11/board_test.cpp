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
    if (!writeBoard(file, Board{{tile, Tile{}}, 4, 5}, error) || !readBoard(file, loaded, error)
        || loaded.tiles.size() != 2 || loaded.columns != 4 || loaded.rows != 5
        || !loaded.tiles.last().label.isEmpty()
        || loaded.tiles.first().sound != tile.sound || loaded.tiles.first().volume != 35
        || loaded.tiles.first().playback != Playback::Cooldown
        || !writeBoard(backup, loaded, error) || !writeBoard(file, Board{}, error)
        || !readBoard(backup, loaded, error) || loaded.tiles.first().label != tile.label)
        return EXIT_FAILURE;

    QFile invalid(file);
    if (!invalid.open(QIODevice::WriteOnly) || invalid.write("{\"version\":2}") < 0)
        return EXIT_FAILURE;
    invalid.close();
    if (readBoard(file, loaded, error) || loaded.tiles.size() != 2)
        return EXIT_FAILURE;

    tile.sound = dir.filePath(QStringLiteral("sound.wav"));
    tile.image = dir.filePath(QStringLiteral("picture.png"));
    const auto writeFixture = [](const QString &path, const QByteArray &data) {
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
    };
    if (!writeFixture(tile.sound, "test sound") || !writeFixture(tile.image, "test image"))
        return EXIT_FAILURE;
    QTemporaryDir imported;
    const auto package = dir.filePath(QStringLiteral("board.avoice"));
    Board original{{tile}, 2, 4};
    original.labelPosition = LabelPosition::Bottom;
    original.fontSize = 24;
    original.fixedTileSize = true;
    original.tileWidth = 210;
    original.tileHeight = 130;
    if (!exportPackage(package, original, true, true, error)
        || !importPackage(package, imported.path(), loaded, error)
        || loaded.columns != 2 || loaded.rows != 4 || loaded.tiles.size() != 1
        || loaded.labelPosition != LabelPosition::Bottom || loaded.fontSize != 24
        || !loaded.fixedTileSize || loaded.tileWidth != 210 || loaded.tileHeight != 130)
        return EXIT_FAILURE;
    QFile sound(loaded.tiles.first().sound);
    QFile image(loaded.tiles.first().image);
    if (!sound.open(QIODevice::ReadOnly) || sound.readAll() != "test sound"
        || !image.open(QIODevice::ReadOnly) || image.readAll() != "test image"
        || !exportPackage(package, original, false, true, error)
        || !importPackage(package, imported.path(), loaded, error)
        || !loaded.tiles.first().image.isEmpty() || loaded.tiles.first().sound.isEmpty()
        || !exportPackage(package, original, false, false, error)
        || !importPackage(package, imported.path(), loaded, error)
        || !loaded.tiles.first().image.isEmpty() || !loaded.tiles.first().sound.isEmpty())
        return EXIT_FAILURE;
    if (!writeFixture(package, R"({"format":"avoice-package-1","board":{"version":1,"columns":3,"tiles":[{"label":"Invalid","sound":"../escape.wav","volume":80,"playback":0,"cooldownMs":1000}]},"assets":{}})")
        || importPackage(package, imported.path(), loaded, error))
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
