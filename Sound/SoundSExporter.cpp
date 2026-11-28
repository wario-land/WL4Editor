#include "SoundSExporter.h"

#include "SoundMPlayDecoder.h"

#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QTextStream>
#include <QVector>

namespace Sound
{
    namespace
    {
        QString hexByte(int value)
        {
            return QStringLiteral("0x%1").arg(value, 2, 16, QLatin1Char('0')).toUpper();
        }

        QString trackLabel(int songId, int trackIndex)
        {
            return QStringLiteral("Song%1_Track%2")
                    .arg(songId, 4, 10, QLatin1Char('0'))
                    .arg(trackIndex, 2, 10, QLatin1Char('0'));
        }

        QString pointerLabel(const QString &track, quint32 target, quint32 trackStart)
        {
            if (target == trackStart)
                return track;
            return track + QStringLiteral("_L_%1")
                    .arg(target - trackStart, 4, 16, QLatin1Char('0')).toUpper();
        }

        QString memName(int value)
        {
            static const char *names[] = {
                "mem_set", "mem_add", "mem_sub", "mem_mem_set", "mem_mem_add",
                "mem_mem_sub", "mem_beq", "mem_bne", "mem_bhi", "mem_bhs",
                "mem_bls", "mem_blo", "mem_mem_beq", "mem_mem_bne", "mem_mem_bhi",
                "mem_mem_bhs", "mem_mem_bls", "mem_mem_blo"
            };
            if (value >= 0 && value < static_cast<int>(sizeof(names) / sizeof(names[0])))
                return QString::fromLatin1(names[value]);
            return QString::number(value);
        }

        QString modName(int value)
        {
            switch (value)
            {
            case 0: return QStringLiteral("mod_vib");
            case 1: return QStringLiteral("mod_tre");
            case 2: return QStringLiteral("mod_pan");
            default: return QString::number(value);
            }
        }

        QString rawBytes(const QByteArray &bytes)
        {
            QStringList result;
            for (char value : bytes)
                result.append(hexByte(static_cast<quint8>(value)));
            return result.join(QStringLiteral(", "));
        }

        QString instructionLine(const MPlayDecodedCommand &command)
        {
            if (!command.known || command.name.isEmpty())
                return QString();

            const int argStart = command.running ? 0 : 1;
            const QByteArray args = command.raw.mid(argStart);
            QStringList operands;
            operands.append(command.name);

            const quint8 opcode = command.opcode;
            if (opcode >= 0x80 && opcode <= 0xB0)
            {
                operands = { command.name };
            }
            else if (opcode >= 0xD0 || opcode == 0xCF)
            {
                for (char value : args)
                    operands.append(hexByte(static_cast<quint8>(value)));
            }
            else if (opcode == 0xB9 && args.size() >= 3)
            {
                operands = { command.name,
                             memName(static_cast<quint8>(args[0])),
                             hexByte(static_cast<quint8>(args[1])),
                             hexByte(static_cast<quint8>(args[2])) };
            }
            else if (opcode == 0xCD && args.size() >= 2)
            {
                QString sub;
                if (static_cast<quint8>(args[0]) == 0x08)
                    sub = QStringLiteral("xIECV");
                else if (static_cast<quint8>(args[0]) == 0x09)
                    sub = QStringLiteral("xIECL");
                else
                    sub = hexByte(static_cast<quint8>(args[0]));
                operands = { command.name, sub, hexByte(static_cast<quint8>(args[1])) };
            }
            else if (opcode == 0xC5 && args.size() >= 1)
            {
                operands = { command.name, modName(static_cast<quint8>(args[0])) };
            }
            else if ((opcode == 0xBF || opcode == 0xC0 || opcode == 0xC8) &&
                     args.size() >= 1 && static_cast<quint8>(args[0]) == 0x40)
            {
                operands = { command.name, QStringLiteral("c_v") };
            }
            else if (args.isEmpty())
            {
                operands = { command.name };
            }
            else
            {
                for (char value : args)
                    operands.append(hexByte(static_cast<quint8>(value)));
            }

            QString line = QStringLiteral(".byte ") + operands.join(QStringLiteral(", "));
            if (command.running)
            {
                line += QStringLiteral("   @ running status: opcode omitted; raw args: ")
                        + rawBytes(args);
            }
            else
            {
                line += QStringLiteral("   @ raw: ") + rawBytes(command.raw);
            }
            return line;
        }

        struct VanillaBar
        {
            quint32 tick = 0;
            int bar = 1;
            QString meter;
        };

        const QHash<int, QVector<VanillaBar>> &vanillaBars()
        {
            static const QHash<int, QVector<VanillaBar>> bars = []()
            {
                QHash<int, QVector<VanillaBar>> result;
                QFile file(QStringLiteral(":/SoundData/WL4VanillaBars.json"));
                if (!file.open(QIODevice::ReadOnly))
                    return result;
                const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
                const QJsonObject songs = root.value(QStringLiteral("songs")).toObject();
                for (auto it = songs.constBegin(); it != songs.constEnd(); ++it)
                {
                    bool ok = false;
                    const int id = it.key().toInt(&ok);
                    if (!ok)
                        continue;
                    QVector<VanillaBar> events;
                    for (const QJsonValue &value : it.value().toArray())
                    {
                        const QJsonObject object = value.toObject();
                        VanillaBar bar;
                        bar.tick = static_cast<quint32>(object.value(QStringLiteral("tick")).toInt());
                        bar.bar = object.value(QStringLiteral("bar")).toInt();
                        bar.meter = object.value(QStringLiteral("meter")).toString();
                        events.append(bar);
                    }
                    std::sort(events.begin(), events.end(),
                              [](const VanillaBar &a, const VanillaBar &b)
                              { return a.tick < b.tick; });
                    result.insert(id, events);
                }
                return result;
            }();
            return bars;
        }

        int commandTicks(quint8 opcode)
        {
            static const int durations[] = {
                0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
                16, 17, 18, 19, 20, 21, 22, 23, 24, 28, 30, 32, 36,
                40, 42, 44, 48, 52, 54, 56, 60, 64, 66, 68, 72, 76,
                78, 80, 84, 88, 90, 92, 96
            };
            if (opcode >= 0x80 && opcode <= 0xB0)
                return durations[opcode - 0x80];
            // MPlay notes start a note; the following Wxx commands advance
            // the track timeline. Note lengths are not added to the wait
            // timeline here, matching the vanilla bar layout.
            return 0;
        }

    } // namespace

    QString SoundSExporter::exportSong(const ParseResult &data, const Song &song,
                                       const unsigned char *rom, quint32 romSize,
                                       const QString &filePath, QStringList *warnings)
    {
        Q_UNUSED(data);

        if (song.trackAddresses.isEmpty())
            return QStringLiteral("Song %1 has no tracks.").arg(song.id);

        QVector<MPlayDecodedTrack> tracks;
        tracks.reserve(song.trackAddresses.size());
        for (quint32 start : song.trackAddresses)
        {
            MPlayDecodedTrack track = MPlayDecoder::decodeTrack(rom, romSize, start);
            if (!track.warning.isEmpty() && warnings)
                warnings->append(QStringLiteral("Song %1: %2").arg(song.id).arg(track.warning));
            tracks.append(track);
        }

        QMap<quint32, QString> labels;
        for (int i = 0; i < tracks.size(); ++i)
        {
            const MPlayDecodedTrack &track = tracks[i];
            const QString trackName = trackLabel(song.id, i);
            labels.insert(track.start, trackName);
            for (auto it = track.pointerTargets.constBegin(); it != track.pointerTargets.constEnd(); ++it)
            {
                const quint32 target = it.value();
                for (int j = 0; j < tracks.size(); ++j)
                {
                    if (target >= tracks[j].start && target < tracks[j].end)
                    {
                        labels.insert(target, pointerLabel(trackLabel(song.id, j), target,
                                                           tracks[j].start));
                        break;
                    }
                }
            }
        }

        QString output;
        QTextStream out(&output);
        out << "@ WL4Editor MPlay source\n";
        out << "@ Song metadata lives in soundmanifest.json and the Sound Manager.\n";
        out << "@ The bank pointer below is a placeholder. WL4Editor fills it\n";
        out << "@ from the model when the .s file is imported.\n\n";
        out << ".include \"MPlayCompat.s\"\n\n";
        out << ".text\n";
        out << ".align 2\n\n";
        out << ".global Song" << QStringLiteral("%1").arg(song.id, 4, 10, QLatin1Char('0')) << "\n";
        out << "Song" << QStringLiteral("%1").arg(song.id, 4, 10, QLatin1Char('0')) << ":\n";

        const quint8 unknown = (song.romAddress != 0xFFFFFFFFu && song.romAddress + 1 < romSize)
                ? rom[song.romAddress + 1] : 0;
        out << ".byte " << song.trackCount << ", " << static_cast<int>(unknown)
            << ", " << static_cast<int>(song.priority) << ", " << static_cast<int>(song.echo)
            << "   @ NumTrks, unknown, priority, echo\n";
        out << ".byte 0, 0, 0, 0   @ Bank pointer placeholder\n";
        for (int i = 0; i < tracks.size(); ++i)
            out << ".word " << trackLabel(song.id, i) << "\n";
        out << "\n";

        for (int i = 0; i < tracks.size(); ++i)
        {
            const MPlayDecodedTrack &track = tracks[i];
            const QString trackName = trackLabel(song.id, i);
            out << trackName << ":\n";

            const QVector<VanillaBar> bars = song.state == SongState::Vanilla
                    ? vanillaBars().value(song.id)
                    : QVector<VanillaBar>();
            int barIndex = 0;
            quint32 tick = 0;

            for (const MPlayDecodedCommand &command : track.commands)
            {
                while (barIndex < bars.size() && bars[barIndex].tick <= tick)
                {
                    const VanillaBar &bar = bars[barIndex];
                    if (bar.tick == tick)
                        out << "@ bar " << bar.bar << " (" << bar.meter << ")\n";
                    else
                        out << "@ bar " << bar.bar << " begins during the previous command; "
                            << "next command starts at tick " << tick << "\n";
                    ++barIndex;
                }
                const quint32 pc = command.offset;
                if (pc != track.start && labels.contains(pc))
                    out << labels.value(pc) << ":\n";

                if (command.hasPointer)
                {
                    QString commandName = command.name;
                    if (commandName.isEmpty())
                        commandName = QStringLiteral("POINTER");
                    if (command.opcode == 0xB5 && command.length >= 2)
                    {
                        out << ".byte REPT, " << static_cast<int>(static_cast<quint8>(command.raw[1]))
                            << "   @ raw: " << hexByte(command.opcode) << ", "
                            << hexByte(static_cast<quint8>(command.raw[1])) << "\n";
                    }
                    else
                    {
                        out << ".byte " << command.name
                            << "   @ raw: " << hexByte(command.opcode) << "\n";
                    }

                    if (labels.contains(command.pointerTarget))
                    {
                        out << ".word " << labels.value(command.pointerTarget) << "\n";
                    }
                    else
                    {
                        out << ".word 0x"
                            << QStringLiteral("%1").arg(command.pointerTarget, 8, 16,
                                                       QLatin1Char('0')).toUpper()
                            << "   @ external pointer (not relocated)\n";
                        if (warnings)
                        {
                            warnings->append(QStringLiteral("Song %1 track %2: external %3 target 0x%4.")
                                             .arg(song.id).arg(i).arg(command.name)
                                             .arg(command.pointerTarget, 8, 16,
                                                  QLatin1Char('0')));
                        }
                    }
                    tick += static_cast<quint32>(commandTicks(command.opcode));
                    continue;
                }

                if (command.known)
                {
                    const QString line = instructionLine(command);
                    if (!line.isEmpty())
                    {
                        out << line << "\n";
                        tick += static_cast<quint32>(commandTicks(command.opcode));
                        continue;
                    }
                }

                // Unknown bytes are emitted exactly as read. Do not guess a
                // running-status interpretation without a valid last command.
                out << ".byte " << rawBytes(command.raw)
                    << "   @ raw fallback (unknown command or omitted/running-status form); offset 0x"
                    << QStringLiteral("%1").arg(command.offset, 5, 16, QLatin1Char('0')).toUpper()
                    << "\n";
                tick += static_cast<quint32>(commandTicks(command.opcode));
            }
            out << "\n";
        }

        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return QStringLiteral("Cannot open %1 for writing: %2").arg(filePath, file.errorString());
        const QByteArray bytes = output.toUtf8();
        if (file.write(bytes) != bytes.size())
            return QStringLiteral("Cannot write %1: %2").arg(filePath, file.errorString());
        file.close();
        return QString();
    }
} // namespace Sound
