#include "SoundVanillaReference.h"

#include "SoundMPlayDecoder.h"
#include "SoundParser.h"
#include "WL4Constants.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonDocument>
#include <QJsonValue>

namespace Sound
{
    namespace
    {
        void writeU32(unsigned char *data, quint32 value)
        {
            data[0] = static_cast<unsigned char>(value & 0xFF);
            data[1] = static_cast<unsigned char>((value >> 8) & 0xFF);
            data[2] = static_cast<unsigned char>((value >> 16) & 0xFF);
            data[3] = static_cast<unsigned char>((value >> 24) & 0xFF);
        }

        void writeU16(unsigned char *data, quint16 value)
        {
            data[0] = static_cast<unsigned char>(value & 0xFF);
            data[1] = static_cast<unsigned char>((value >> 8) & 0xFF);
        }

        const QJsonObject &table()
        {
            static const QJsonObject result = []()
            {
                QFile file(QStringLiteral(":/SoundData/WL4VanillaSongTable.json"));
                if (!file.open(QIODevice::ReadOnly))
                    return QJsonObject();
                return QJsonDocument::fromJson(file.readAll()).object()
                        .value(QStringLiteral("songs")).toObject();
            }();
            return result;
        }
    } // namespace

    QJsonObject SoundVanillaReference::songEntry(int songId)
    {
        return table().value(QString::number(songId)).toObject();
    }

    QByteArray SoundVanillaReference::songBytes(const Song &song, const unsigned char *rom,
                                                quint32 romSize)
    {
        if (!rom || song.romAddress >= romSize)
            return QByteArray();
        quint32 end = song.romAddress + 8;
        for (quint32 start : song.trackAddresses)
        {
            const MPlayDecodedTrack track = MPlayDecoder::decodeTrack(rom, romSize, start);
            end = qMax(end, track.end);
        }
        if (end <= song.romAddress || end > romSize)
            return QByteArray();
        return QByteArray(reinterpret_cast<const char *>(rom + song.romAddress),
                          static_cast<int>(end - song.romAddress));
    }

    bool SoundVanillaReference::matches(const Song &song, const unsigned char *rom,
                                        quint32 romSize)
    {
        const QJsonObject entry = songEntry(song.id);
        if (entry.isEmpty())
            return false;
        const QByteArray bytes = songBytes(song, rom, romSize);
        if (bytes.size() != entry.value(QStringLiteral("length")).toInt())
            return false;
        return QString::fromLatin1(QCryptographicHash::hash(
                    bytes, QCryptographicHash::Sha1).toHex())
                .compare(entry.value(QStringLiteral("hash")).toString(),
                         Qt::CaseInsensitive) == 0;
    }

    ParseResult SoundVanillaReference::parse(const unsigned char *rom, quint32 romSize)
    {
        ParseResult result;
        if (!rom || romSize < 0x800000)
        {
            result.error = QStringLiteral("Invalid ROM data.");
            return result;
        }
        if (table().isEmpty())
        {
            result.error = QStringLiteral("Vanilla song table is missing.");
            return result;
        }

        QByteArray copy(reinterpret_cast<const char *>(rom), static_cast<int>(romSize));
        for (auto it = table().constBegin(); it != table().constEnd(); ++it)
        {
            bool ok = false;
            const int id = it.key().toInt(&ok);
            if (!ok || id < 0 || id >= 819)
                continue;
            const QJsonObject entry = it.value().toObject();
            const quint32 pointer = static_cast<quint32>(
                        entry.value(QStringLiteral("pointer")).toString().toUInt(nullptr, 0));
            const quint16 ms = static_cast<quint16>(entry.value(QStringLiteral("ms")).toInt());
            const quint16 me = static_cast<quint16>(entry.value(QStringLiteral("me")).toInt());
            const quint32 offset = WL4Constants::SongTable + static_cast<quint32>(id) * 8;
            if (offset + 8 > static_cast<quint32>(copy.size()))
                continue;
            unsigned char *data = reinterpret_cast<unsigned char *>(copy.data());
            writeU32(data + offset, pointer);
            writeU16(data + offset + 4, ms);
            writeU16(data + offset + 6, me);
        }

        result = SoundParser::parse(reinterpret_cast<const unsigned char *>(copy.constData()),
                                    static_cast<quint32>(copy.size()));
        return result;
    }
} // namespace Sound
