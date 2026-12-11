#include "board.h"

#include <QFile>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QDir>
#include <QRegularExpression>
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

static bool decodeBoard(const QJsonObject &json, Board &board, QString &error)
{
    Board loaded;
    loaded.columns = json.value("columns").toInt();
    loaded.rows = json.value("rows").toInt(2);
    const auto position = json.value("labelPosition").toInt(0);
    loaded.labelPosition = static_cast<LabelPosition>(position);
    loaded.fontSize = json.value("fontSize").toInt(16);
    loaded.fixedTileSize = json.value("fixedTileSize").toBool();
    loaded.tileWidth = json.value("tileWidth").toInt(170);
    loaded.tileHeight = json.value("tileHeight").toInt(120);
    if (json.value("version").toInt() != 1 || !json.value("tiles").isArray()
        || loaded.columns < 1 || loaded.columns > 8 || loaded.rows < 1 || loaded.rows > 8
        || position < 0 || position > static_cast<int>(LabelPosition::Hidden)
        || loaded.fontSize < 8 || loaded.fontSize > 48
        || loaded.tileWidth < 64 || loaded.tileWidth > 600
        || loaded.tileHeight < 64 || loaded.tileHeight > 600) {
        error = QStringLiteral("This board file is invalid or uses an unsupported version.");
        return false;
    }
    for (const auto &value : json.value("tiles").toArray()) {
        const auto entry = value.toObject();
        const auto mode = entry.value("playback").toInt(-1);
        Tile tile{entry.value("label").toString(), entry.value("sound").toString(),
                  entry.value("image").toString(), entry.value("volume").toInt(-1),
                  static_cast<Playback>(mode), entry.value("cooldownMs").toInt(-1)};
        if ((tile.label.trimmed().isEmpty() && (!tile.sound.isEmpty() || !tile.image.isEmpty()))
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

static QJsonObject encodeBoard(const Board &board)
{
    QJsonArray tiles;
    for (const auto &tile : board.tiles) {
        tiles.append(QJsonObject{{"label", tile.label}, {"sound", tile.sound},
                                {"image", tile.image}, {"volume", tile.volume},
                                {"playback", static_cast<int>(tile.playback)},
                                {"cooldownMs", tile.cooldownMs}});
    }
    return {{"version", 1}, {"columns", board.columns}, {"rows", board.rows}, {"tiles", tiles},
            {"labelPosition", static_cast<int>(board.labelPosition)}, {"fontSize", board.fontSize},
            {"fixedTileSize", board.fixedTileSize}, {"tileWidth", board.tileWidth}, {"tileHeight", board.tileHeight}};
}

static bool writeBytes(const QString &path, const QByteArray &data, QString &error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        error = file.errorString();
        return false;
    }
    if (file.write(data) != data.size() || !file.commit()) {
        error = file.errorString();
        return false;
    }
    return true;
}

bool readBoard(const QString &path, Board &board, QString &error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    return decodeBoard(QJsonDocument::fromJson(file.readAll()).object(), board, error);
}

bool writeBoard(const QString &path, const Board &board, QString &error)
{
    return writeBytes(path, QJsonDocument(encodeBoard(board)).toJson(), error);
}

namespace {
constexpr qint64 maxPackageBytes = 128 * 1024 * 1024;
QString assetKey(const QByteArray &bytes, const QString &suffix)
{
    return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex())
           + "." + suffix;
}
const QRegularExpression mediaName(QStringLiteral("^[a-f0-9]{64}\\.(wav|mp3|png|jpg|jpeg|webp)$"));
}

bool exportPackage(const QString &path, Board board, bool pictures, bool sounds, QString &error)
{
    QJsonObject assets;
    qint64 encodedBytes = 0;
    const auto pack = [&](QString &source, bool include) {
        if (!include)
            source.clear();
        if (source.isEmpty() || source.startsWith("demo:"))
            return true;
        QFile file(source);
        if (!file.open(QIODevice::ReadOnly)) {
            error = source + ": " + file.errorString();
            return false;
        }
        const auto bytes = file.read(maxPackageBytes + 1);
        if (bytes.isEmpty() || !file.atEnd() || bytes.size() > maxPackageBytes) {
            error = QStringLiteral("This media file is empty or exceeds the package size limit.");
            return false;
        }
        const auto key = assetKey(bytes, QFileInfo(source).suffix().toLower());
        if (!mediaName.match(key).hasMatch()) {
            error = QStringLiteral("Unsupported media type: ") + source;
            return false;
        }
        if (!assets.contains(key)) {
            const auto encoded = bytes.toBase64();
            encodedBytes += encoded.size();
            if (encodedBytes > maxPackageBytes) {
                error = QStringLiteral("The package exceeds the 128 MiB limit.");
                return false;
            }
            assets.insert(key, QString::fromLatin1(encoded));
        }
        source = key;
        return true;
    };
    for (auto &tile : board.tiles) {
        if (!pack(tile.sound, sounds) || !pack(tile.image, pictures))
            return false;
    }
    const auto data = QJsonDocument(QJsonObject{{"format", "avoice-package-1"},
                                                {"board", encodeBoard(board)}, {"assets", assets}})
                          .toJson(QJsonDocument::Compact);
    if (data.size() > maxPackageBytes) {
        error = QStringLiteral("The package exceeds the 128 MiB limit.");
        return false;
    }
    return writeBytes(path, data, error);
}

bool importPackage(const QString &path, const QString &mediaDirectory, Board &board, QString &error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    const auto data = file.read(maxPackageBytes + 1);
    if (data.size() > maxPackageBytes) {
        error = QStringLiteral("The package exceeds the 128 MiB limit.");
        return false;
    }
    const auto json = QJsonDocument::fromJson(data).object();
    if (json.value("format").toString() != "avoice-package-1" || !json.value("assets").isObject()) {
        error = QStringLiteral("This is not a supported aVoice package.");
        return false;
    }
    Board next;
    if (!decodeBoard(json.value("board").toObject(), next, error))
        return false;
    const auto assets = json.value("assets").toObject();
    const auto unpack = [&](QString &reference, bool sound) {
        if (reference.isEmpty() || (sound && reference.startsWith("demo:")))
            return true;
        if (!mediaName.match(reference).hasMatch() || !assets.value(reference).isString()) {
            error = QStringLiteral("A packaged media reference is invalid or missing.");
            return false;
        }
        const auto suffix = QFileInfo(reference).suffix();
        if (sound != (suffix == "wav" || suffix == "mp3")) {
            error = QStringLiteral("A packaged media reference has the wrong file type.");
            return false;
        }
        const auto bytes = QByteArray::fromBase64Encoding(assets.value(reference).toString().toLatin1(),
                                                           QByteArray::AbortOnBase64DecodingErrors);
        if (!bytes || bytes.decoded.isEmpty() || assetKey(bytes.decoded, suffix) != reference) {
            error = QStringLiteral("A packaged media file failed its integrity check.");
            return false;
        }
        reference = QDir(mediaDirectory).filePath(reference);
        return QFile::exists(reference) || writeBytes(reference, bytes.decoded, error);
    };
    for (auto &tile : next.tiles) {
        if (!unpack(tile.sound, true) || !unpack(tile.image, false))
            return false;
    }
    board = next;
    return true;
}
