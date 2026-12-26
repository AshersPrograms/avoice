#include "board.h"

#include <QFile>
#include <QTemporaryDir>
#include <cstdlib>

int main()
{
    Tile tile{QStringLiteral("Hello"), QStringLiteral("/media/a sound.wav"), QString(), 35};
    if (tile.playback != Playback::WaitForFinish || canPlay(tile, true, 5000) || !canPlay(tile, false, 0))
        return EXIT_FAILURE;
    tile.playback = Playback::EveryPress;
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

    Tile emptyFolder{"Empty folder"};
    emptyFolder.folder = true;
    Tile nestedFolder{"Fruit"};
    nestedFolder.folder = true;
    nestedFolder.children = {tile};
    nestedFolder.upperFolder.tiles = {tile};
    nestedFolder.lowerFolder.label = QStringLiteral("Snacks");
    Tile folder{"Food"};
    folder.folder = true;
    folder.image = tile.image;
    folder.children = {nestedFolder, emptyFolder};
    Board grouped{{tile, folder}, 3, 2};
    grouped.upperFolder.tiles = {folder};
    grouped.lowerFolder.label = QStringLiteral("Activities");
    grouped.lowerFolder.tiles = {tile};
    if (!writeBoard(file, grouped, error) || !readBoard(file, loaded, error)
        || loaded.tiles.size() != 2 || loaded.tiles.first().folder
        || !loaded.tiles.last().folder || loaded.tiles.last().children.size() != 2
        || !loaded.tiles.last().children.last().folder || !loaded.tiles.last().children.last().children.isEmpty()
        || loaded.tiles.last().children.first().children.first().sound != tile.sound
        || loaded.upperFolder.label != QStringLiteral("Top_Folder") || loaded.upperFolder.tiles.size() != 1
        || loaded.upperFolder.tiles.first().children.first().children.first().sound != tile.sound
        || loaded.lowerFolder.label != QStringLiteral("Activities") || loaded.lowerFolder.tiles.first().image != tile.image)
        return EXIT_FAILURE;
    if (!exportPackage(package, grouped, true, true, error)
        || !importPackage(package, imported.path(), loaded, error))
        return EXIT_FAILURE;
    const auto &importedFolder = loaded.tiles.last();
    const auto &nested = importedFolder.children.first();
    if (nested.lowerFolder.label != QStringLiteral("Snacks")
        || !QFile::exists(nested.upperFolder.tiles.first().sound)
        || nested.upperFolder.tiles.first().sound == tile.sound)
        return 40;
    const auto &importedTile = importedFolder.children.first().children.first();
    QFile nestedSound(importedTile.sound);
    QFile folderImage(importedFolder.image);
    QFile upperSound(loaded.upperFolder.tiles.first().children.first().children.first().sound);
    QFile lowerImage(loaded.lowerFolder.tiles.first().image);
    if (!nestedSound.open(QIODevice::ReadOnly) || nestedSound.readAll() != "test sound"
        || !folderImage.open(QIODevice::ReadOnly) || folderImage.readAll() != "test image"
        || !upperSound.open(QIODevice::ReadOnly) || upperSound.readAll() != "test sound"
        || !lowerImage.open(QIODevice::ReadOnly) || lowerImage.readAll() != "test image")
        return EXIT_FAILURE;
    if (!exportPackage(package, grouped, false, false, error)
        || !importPackage(package, imported.path(), loaded, error)
        || !loaded.tiles.last().image.isEmpty()
        || !loaded.tiles.last().children.first().children.first().sound.isEmpty()
        || !loaded.tiles.last().children.first().children.first().image.isEmpty()
        || !loaded.upperFolder.tiles.first().children.first().children.first().sound.isEmpty()
        || !loaded.lowerFolder.tiles.first().image.isEmpty())
        return EXIT_FAILURE;
    if (!writeFixture(file, R"({"version":2,"columns":3,"tiles":[{"label":"Old folder","sound":"","image":"","volume":80,"playback":0,"cooldownMs":1000,"children":[]}]})")
        || !readBoard(file, loaded, error) || !loaded.tiles.first().folder
        || loaded.upperFolder.label != QStringLiteral("Top_Folder") || !loaded.upperFolder.tiles.isEmpty()
        || loaded.lowerFolder.label != QStringLiteral("Bottom_Folder") || !loaded.lowerFolder.tiles.isEmpty())
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
