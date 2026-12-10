#include "board.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

bool canPlay(const Tile &tile, bool busy, qint64 msSinceLastPress)
{
    switch (tile.playback) {
    case Playback::EveryPress:
        return true;
    case Playback::WaitForFinish:
        return !busy;
    case Playback::Cooldown:
        return msSinceLastPress < 0 || msSinceLastPress >= tile.cooldownMs;
    }
    return false;
}

bool readBoard(const QString &path, Board &board, QString &error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    const auto json = QJsonDocument::fromJson(file.readAll()).object();
    Board loaded;
    loaded.columns = json.value("columns").toInt();
    if (json.value("version").toInt() != 1 || !json.value("tiles").isArray()
        || loaded.columns < 1 || loaded.columns > 8) {
        error = QStringLiteral("This board file is invalid or uses an unsupported version.");
        return false;
    }
    for (const auto &value : json.value("tiles").toArray()) {
        const auto entry = value.toObject();
        const auto mode = entry.value("playback").toInt(-1);
        Tile tile{entry.value("label").toString(), entry.value("sound").toString(),
                  entry.value("image").toString(), entry.value("volume").toInt(-1),
                  static_cast<Playback>(mode), entry.value("cooldownMs").toInt(-1)};
        if (tile.label.trimmed().isEmpty() || tile.sound.isEmpty()
            || tile.volume < 0 || tile.volume > 100 || mode < 0 || mode > 2
            || tile.cooldownMs < 0 || tile.cooldownMs > 60000) {
            error = QStringLiteral("This board contains an invalid tile.");
            return false;
        }
        loaded.tiles.append(tile);
    }
    board = loaded;
    return true;
}

bool writeBoard(const QString &path, const Board &board, QString &error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        error = file.errorString();
        return false;
    }
    QJsonArray tiles;
    for (const auto &tile : board.tiles) {
        tiles.append(QJsonObject{{"label", tile.label}, {"sound", tile.sound},
                                {"image", tile.image}, {"volume", tile.volume},
                                {"playback", static_cast<int>(tile.playback)},
                                {"cooldownMs", tile.cooldownMs}});
    }
    const QJsonDocument json(QJsonObject{{"version", 1}, {"columns", board.columns}, {"tiles", tiles}});
    const auto data = json.toJson();
    if (file.write(data) != data.size() || !file.commit()) {
        error = file.errorString();
        return false;
    }
    return true;
}
