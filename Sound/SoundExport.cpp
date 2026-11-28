#include "SoundExport.h"

#include "SoundFontWriter.h"
#include "SoundMidiExporter.h"
#include "SoundProjectLayout.h"
#include "SoundPsgIO.h"
#include "SoundVanillaReference.h"
#include "SoundSExporter.h"
#include "SoundWavIO.h"
#include "WL4Constants.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace Sound
{
    namespace
    {
        QString hexValue(quint32 value)
        {
            return QStringLiteral("0x") + QString::number(value, 16).toUpper();
        }

        quint32 readU32(const unsigned char *data, quint32 size, quint32 offset)
        {
            if (!data || offset + 4 > size)
                return 0;
            return static_cast<quint32>(data[offset]) |
                   (static_cast<quint32>(data[offset + 1]) << 8) |
                   (static_cast<quint32>(data[offset + 2]) << 16) |
                   (static_cast<quint32>(data[offset + 3]) << 24);
        }

        QString sanitizeFileName(const QString &name)
        {
            QString result;
            for (const QChar ch : name)
            {
                if (ch.isLetterOrNumber() || ch == QLatin1Char('_') || ch == QLatin1Char('-'))
                    result.append(ch);
                else if (ch.isSpace())
                    result.append(QLatin1Char('_'));
            }
            if (result.isEmpty())
                result = QStringLiteral("song");
            return result.left(48);
        }

        QString roleName(BankRole role)
        {
            switch (role)
            {
            case BankRole::Music: return QStringLiteral("music");
            case BankRole::SubBank: return QStringLiteral("sub-bank");
            case BankRole::Custom: return QStringLiteral("custom");
            }
            return QStringLiteral("music");
        }

        QString stateName(SongState state)
        {
            switch (state)
            {
            case SongState::Empty: return QStringLiteral("empty");
            case SongState::Vanilla: return QStringLiteral("vanilla");
            case SongState::Custom: return QStringLiteral("custom");
            }
            return QStringLiteral("empty");
        }

        bool voiceHasSf2Sample(const Voice &voice, const ParseResult &data)
        {
            auto sampleOk = [&data](int sampleId)
            {
                return sampleId >= 0 && sampleId < data.samples.size() &&
                       !data.samples[sampleId].pcm.isEmpty();
            };

            switch (voice.type)
            {
            case VoiceType::Sample:
            case VoiceType::SampleFixed:
                return sampleOk(voice.sampleId);
            case VoiceType::KeySplit:
                for (const SubVoice &sub : voice.subVoices)
                {
                    if (sampleOk(sub.sampleId))
                        return true;
                }
                return false;
            case VoiceType::DrumKit:
                for (const SubVoice &sub : voice.subVoices)
                {
                    if (sampleOk(sub.sampleId))
                        return true;
                }
                return false;
            default:
                return false;
            }
        }
    } // namespace

    QString SoundExport::defaultFolder(const QString &romPath)
    {
        if (romPath.isEmpty())
            return QDir::current().filePath(QStringLiteral("WL4_sound"));
        const QFileInfo info(romPath);
        return info.dir().filePath(info.completeBaseName() + QStringLiteral("_sound"));
    }

    QString SoundExport::exportAll(const ParseResult &data, const unsigned char *rom,
                                   quint32 romSize, const QString &folder,
                                   const std::function<void(int, int)> &progress,
                                   QStringList *warningsOut)
    {
        if (!rom || romSize < 0x800000)
            return QStringLiteral("Invalid ROM data.");

        QDir folderDir(folder);
        if (!folderDir.exists() && !QDir().mkpath(folder))
            return QStringLiteral("Cannot create export folder: %1").arg(folder);

        const QString baseFolder = SoundProjectLayout::baseFolder(folder);
        const QString overridesFolder = SoundProjectLayout::overridesFolder(folder);
        if (QDir(baseFolder).exists() && !QDir(baseFolder).removeRecursively())
            return QStringLiteral("Cannot clear the generated base folder: %1").arg(baseFolder);
        if (!QDir().mkpath(baseFolder + QStringLiteral("/songs")))
            return QStringLiteral("Cannot create base songs folder in %1").arg(baseFolder);
        if (!QDir().mkpath(baseFolder + QStringLiteral("/soundfont")))
            return QStringLiteral("Cannot create base soundfont folder in %1").arg(baseFolder);
        if (!QDir().mkpath(baseFolder + QStringLiteral("/samples")))
            return QStringLiteral("Cannot create base samples folder in %1").arg(baseFolder);
        if (!QDir().mkpath(overridesFolder))
            return QStringLiteral("Cannot create overrides folder in %1").arg(overridesFolder);

        const ParseResult vanillaData = SoundVanillaReference::parse(rom, romSize);
        if (!vanillaData.error.isEmpty())
            return QStringLiteral("Cannot build the vanilla baseline: %1").arg(vanillaData.error);

        // The generated .s files include this clean-room constant file. The
        // compiler also has an embedded copy, but the project ships it so GBA
        // developers can assemble the exported songs directly with EABI.
        QFile compatSource(QStringLiteral(":/Sound/MPlayCompat.s"));
        if (!compatSource.open(QIODevice::ReadOnly))
            return QStringLiteral("Cannot load the built-in MPlay compatibility constants.");
        QFile compatTarget(baseFolder + QStringLiteral("/songs/MPlayCompat.s"));
        if (!compatTarget.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return QStringLiteral("Cannot write songs/MPlayCompat.s: %1")
                    .arg(compatTarget.errorString());
        compatTarget.write(compatSource.readAll());
        compatTarget.close();
        compatSource.close();

        int songCount = 0;
        for (const Song &song : vanillaData.songs)
        {
            if (song.state != SongState::Empty)
                ++songCount;
        }
        int sampleCount = 0;
        for (const Sample &sample : vanillaData.samples)
        {
            if (!sample.pcm.isEmpty())
                ++sampleCount;
        }
        const int total = songCount + sampleCount + 3;
        int current = 0;
        if (progress)
            progress(0, total);

        QStringList warnings;
        QJsonArray songsArray;

        for (const Song &song : vanillaData.songs)
        {
            if (song.state == SongState::Empty)
                continue;

            const QString fileName = QStringLiteral("%1.s")
                    .arg(song.id, 4, 10, QLatin1Char('0'));
            const QString filePath = baseFolder + QStringLiteral("/songs/") + fileName;

            const QString error = SoundSExporter::exportSong(vanillaData, song, rom, romSize,
                                                             filePath, &warnings);
            if (!error.isEmpty())
                return error;

            QFile sourceFile(filePath);
            QByteArray sourceHash;
            if (sourceFile.open(QIODevice::ReadOnly))
            {
                sourceHash = QCryptographicHash::hash(sourceFile.readAll(),
                                                      QCryptographicHash::Sha1).toHex();
                sourceFile.close();
            }

            const QString midiFileName = QStringLiteral("%1.mid")
                    .arg(song.id, 4, 10, QLatin1Char('0'));
            const QString midiPath = baseFolder + QStringLiteral("/songs/") + midiFileName;
            const QString midiError = SoundMidiExporter::exportSong(vanillaData, song, rom, romSize,
                                                                   midiPath, &warnings);
            if (!midiError.isEmpty())
                return midiError;

            QJsonObject object;
            object.insert(QStringLiteral("id"), song.id);
            object.insert(QStringLiteral("name"), song.name);
            object.insert(QStringLiteral("state"), stateName(song.state));
            object.insert(QStringLiteral("romAddress"), hexValue(song.romAddress));
            object.insert(QStringLiteral("trackCount"), song.trackCount);
            object.insert(QStringLiteral("ms"), song.ms);
            object.insert(QStringLiteral("me"), song.me);
            object.insert(QStringLiteral("priority"), song.priority);
            object.insert(QStringLiteral("echo"), song.echo);
            object.insert(QStringLiteral("bankId"), song.bankId);
            object.insert(QStringLiteral("sFile"), QStringLiteral("base/songs/") + fileName);
            object.insert(QStringLiteral("sHash"), QString::fromLatin1(sourceHash));
            object.insert(QStringLiteral("mFile"), QStringLiteral("base/songs/") + midiFileName);

            const QJsonObject vanillaEntry = SoundVanillaReference::songEntry(song.id);
            if (!vanillaEntry.isEmpty())
            {
                QJsonObject baseEntry;
                baseEntry.insert(QStringLiteral("pointer"),
                                 vanillaEntry.value(QStringLiteral("pointer")).toString());
                baseEntry.insert(QStringLiteral("ms"),
                                 vanillaEntry.value(QStringLiteral("ms")).toInt());
                baseEntry.insert(QStringLiteral("me"),
                                 vanillaEntry.value(QStringLiteral("me")).toInt());
                object.insert(QStringLiteral("baseState"), QStringLiteral("vanilla"));
                object.insert(QStringLiteral("baseEntry"), baseEntry);
            }

            QJsonArray tracks;
            for (quint32 address : song.trackAddresses)
                tracks.append(hexValue(address));
            object.insert(QStringLiteral("trackAddresses"), tracks);
            songsArray.append(object);

            ++current;
            if (progress)
                progress(current, total);
        }

        QHash<int, QString> sampleWavFiles;
        QHash<int, QString> sampleWavHashes;
        for (const Sample &sample : vanillaData.samples)
        {
            if (sample.pcm.isEmpty())
                continue;

            const QString fileName = QStringLiteral("samples/%1_%2.wav")
                    .arg(sample.id, 4, 10, QLatin1Char('0'))
                    .arg(sanitizeFileName(sample.name));
            const QString filePath = baseFolder + QLatin1Char('/') + fileName;
            const QString wavError = SoundWavIO::write(sample, filePath);
            if (!wavError.isEmpty())
                return wavError;

            QFile wavFile(filePath);
            if (wavFile.open(QIODevice::ReadOnly))
            {
                sampleWavHashes.insert(sample.id,
                                       QString::fromLatin1(QCryptographicHash::hash(
                                                               wavFile.readAll(),
                                                               QCryptographicHash::Sha1).toHex()));
                wavFile.close();
            }
            sampleWavFiles.insert(sample.id, fileName);

            ++current;
            if (progress)
                progress(current, total);
        }

        const QString psgPath = baseFolder + QStringLiteral("/psg.json");
        const QString psgError = SoundPsgIO::write(vanillaData, psgPath);
        if (!psgError.isEmpty())
            return psgError;
        ++current;
        if (progress)
            progress(current, total);

        const QString sf2Path = baseFolder + QStringLiteral("/soundfont/WL4.sf2");
        const QString sf2Error = SoundFontWriter::write(vanillaData, sf2Path, &warnings);
        if (!sf2Error.isEmpty())
            return sf2Error;
        ++current;
        if (progress)
            progress(current, total);

        QJsonObject romObject;
        romObject.insert(QStringLiteral("sha1"),
                         QString::fromLatin1(QCryptographicHash::hash(
                                                 QByteArray(reinterpret_cast<const char *>(rom),
                                                            static_cast<int>(romSize)),
                                                 QCryptographicHash::Sha1).toHex()));
        romObject.insert(QStringLiteral("size"), static_cast<int>(romSize));

        QJsonObject layout;
        layout.insert(QStringLiteral("songTable"), hexValue(data.layout.songTable));
        layout.insert(QStringLiteral("playerTable"), hexValue(data.layout.playerTable));
        layout.insert(QStringLiteral("voicePoolStart"), hexValue(data.layout.voicePoolStart));
        layout.insert(QStringLiteral("sampleRegionStart"), hexValue(data.layout.sampleRegionStart));
        layout.insert(QStringLiteral("songRegionStart"), hexValue(data.layout.songRegionStart));
        layout.insert(QStringLiteral("songCount"), data.layout.songCount);
        layout.insert(QStringLiteral("playerCount"), data.layout.playerCount);
        romObject.insert(QStringLiteral("layout"), layout);

        QJsonArray banksArray;
        for (const Bank &bank : vanillaData.banks)
        {
            QJsonObject bankObject;
            bankObject.insert(QStringLiteral("id"), bank.id);
            bankObject.insert(QStringLiteral("name"), bank.name);
            bankObject.insert(QStringLiteral("role"), roleName(bank.role));
            bankObject.insert(QStringLiteral("base"), hexValue(bank.base));
            bankObject.insert(QStringLiteral("isCustom"), bank.isCustom);

            QJsonArray programsArray;
            for (const Program &program : bank.programs)
            {
                if (!program.used)
                    continue;
                QJsonObject programObject;
                programObject.insert(QStringLiteral("index"), program.index);
                programObject.insert(QStringLiteral("name"), program.name);
                programObject.insert(QStringLiteral("type"),
                                     VoiceTypeName(program.voice.type));
                if (program.voice.sampleId >= 0 &&
                        program.voice.sampleId < vanillaData.samples.size())
                {
                    programObject.insert(QStringLiteral("sample"),
                                         vanillaData.samples[program.voice.sampleId].name);
                }
                programObject.insert(QStringLiteral("exportedToSf2"),
                                     voiceHasSf2Sample(program.voice, data));
                programsArray.append(programObject);
            }
            bankObject.insert(QStringLiteral("programs"), programsArray);
            banksArray.append(bankObject);
        }

        QJsonArray samplesArray;
        for (const Sample &sample : vanillaData.samples)
        {
            if (sample.id < 0 || sample.pcm.isEmpty())
                continue;
            QJsonObject object;
            object.insert(QStringLiteral("id"), sample.id);
            object.insert(QStringLiteral("name"), sample.name);
            object.insert(QStringLiteral("romAddress"), hexValue(sample.romAddress));
            object.insert(QStringLiteral("pitch"), hexValue(sample.pitch));
            object.insert(QStringLiteral("sampleRate"), sample.sampleRate());
            object.insert(QStringLiteral("looped"), sample.isLooped());
            object.insert(QStringLiteral("loopStart"), static_cast<int>(sample.loopStart));
            object.insert(QStringLiteral("size"), static_cast<int>(sample.size));
            object.insert(QStringLiteral("sha1"), QString::fromLatin1(sample.sha1));
            object.insert(QStringLiteral("wavFile"),
                          QStringLiteral("base/") + sampleWavFiles.value(sample.id));
            object.insert(QStringLiteral("wavHash"), sampleWavHashes.value(sample.id));
            samplesArray.append(object);
        }

        QJsonArray warningsArray;
        for (const QString &warning : warnings)
            warningsArray.append(warning);

        QJsonObject root;
        root.insert(QStringLiteral("format"), QStringLiteral("WL4Editor.soundProject"));
        root.insert(QStringLiteral("version"), 2);
        root.insert(QStringLiteral("layoutVersion"), 2);
        root.insert(QStringLiteral("generated"),
                    QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        root.insert(QStringLiteral("rom"), romObject);
        root.insert(QStringLiteral("songs"), songsArray);
        root.insert(QStringLiteral("banks"), banksArray);
        root.insert(QStringLiteral("samples"), samplesArray);
        root.insert(QStringLiteral("warnings"), warningsArray);
        QJsonObject soundfont;
        soundfont.insert(QStringLiteral("file"), QStringLiteral("base/soundfont/WL4.sf2"));
        QFile sf2File(sf2Path);
        if (sf2File.open(QIODevice::ReadOnly))
        {
            soundfont.insert(QStringLiteral("hash"),
                             QString::fromLatin1(QCryptographicHash::hash(
                                                     sf2File.readAll(),
                                                     QCryptographicHash::Sha1).toHex()));
            sf2File.close();
        }
        root.insert(QStringLiteral("soundfont"), soundfont);

        QJsonObject psgObject;
        psgObject.insert(QStringLiteral("file"), QStringLiteral("base/psg.json"));
        QFile psgFile(psgPath);
        if (psgFile.open(QIODevice::ReadOnly))
        {
            psgObject.insert(QStringLiteral("hash"),
                             QString::fromLatin1(QCryptographicHash::hash(
                                                     psgFile.readAll(),
                                                     QCryptographicHash::Sha1).toHex()));
            psgFile.close();
        }
        root.insert(QStringLiteral("psg"), psgObject);

        QFile manifest(baseFolder + QStringLiteral("/soundmanifest.json"));
        if (!manifest.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return QStringLiteral("Cannot write soundmanifest.json: %1").arg(manifest.errorString());
        manifest.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        manifest.close();

        QFile readme(baseFolder + QStringLiteral("/README.txt"));
        if (readme.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            const QByteArray text =
                    "WL4Editor Sound Project\r\n"
                    "======================\r\n\r\n"
                    "base/songs/*.s   Generated MPlay source. Rebuilt by Export All.\r\n"
                    "songs/MPlayCompat.s  Clean-room MPlay symbolic constants used by the sources.\r\n"
                    "songs/*.mid      Lossy MuseScore convenience export; .s is authoritative.\r\n"
                    "soundfont/*.sf2  SoundFont 2 bank for Polyphone. PSG Programs are omitted.\r\n"
                    "samples/*.wav    Editable sample PCM; import replaces existing sample slots.\r\n"
                    "psg.json         Raw PSG Program/sub-voice records (SF2 cannot represent PSG).\r\n"
                    "soundmanifest.json  IDs, names, ROM addresses, hashes and SF2 mapping.\r\n\r\n"
                    "Notes:\r\n"
                    "- All addresses are ROM file offsets (the GBA 0x08000000 base is not shown).\r\n"
                    "- SF2 does not contain GBA PSG Programs, and Phase 1 does not approximate ADSR.\r\n"
                    "- MIDI is a lossy convenience export; .s is the authoritative song format.\r\n";
            readme.write(text);
            readme.close();
        }

        QJsonObject overrideRoot;
        {
            QFile existing(SoundProjectLayout::overrideIndexPath(folder));
            if (existing.open(QIODevice::ReadOnly))
            {
                overrideRoot = QJsonDocument::fromJson(existing.readAll()).object();
                existing.close();
            }
            overrideRoot.insert(QStringLiteral("format"), 1);

            QJsonArray overrideSongs = overrideRoot.value(QStringLiteral("songs")).toArray();
            QHash<int, int> songIndices;
            for (int i = 0; i < overrideSongs.size(); ++i)
                songIndices.insert(overrideSongs.at(i).toObject()
                                   .value(QStringLiteral("id")).toInt(-1), i);

            for (const Song &song : data.songs)
            {
                if (song.state == SongState::Empty)
                    continue;
                const QString path = SoundProjectLayout::overrideSongPath(folder, song.id);
                if (QFileInfo::exists(path))
                    continue;
                if (SoundVanillaReference::matches(song, rom, romSize))
                    continue;

                if (!QDir().mkpath(QFileInfo(path).dir().path()))
                    return QStringLiteral("Cannot create override folder for %1.").arg(path);
                const QString error = SoundSExporter::exportSong(
                            data, song, rom, romSize, path, &warnings);
                if (!error.isEmpty())
                    return error;

                QFile source(path);
                if (!source.open(QIODevice::ReadOnly))
                    continue;
                const QString hash = QString::fromLatin1(QCryptographicHash::hash(
                            source.readAll(), QCryptographicHash::Sha1).toHex());
                source.close();
                QJsonObject object;
                object.insert(QStringLiteral("id"), song.id);
                object.insert(QStringLiteral("sFile"),
                              QDir(folder).relativeFilePath(path));
                object.insert(QStringLiteral("hash"), hash);
                if (songIndices.contains(song.id))
                    overrideSongs.replace(songIndices.value(song.id), object);
                else
                {
                    songIndices.insert(song.id, overrideSongs.size());
                    overrideSongs.append(object);
                }
            }
            overrideRoot.insert(QStringLiteral("songs"), overrideSongs);

            QJsonArray overrideSamples = overrideRoot.value(QStringLiteral("samples")).toArray();
            QHash<int, int> sampleIndices;
            for (int i = 0; i < overrideSamples.size(); ++i)
                sampleIndices.insert(overrideSamples.at(i).toObject()
                                     .value(QStringLiteral("id")).toInt(-1), i);
            for (const Sample &sample : data.samples)
            {
                if (sample.pcm.isEmpty())
                    continue;
                const QString path = SoundProjectLayout::overrideSamplePath(folder, sample.id);
                if (QFileInfo::exists(path))
                    continue;
                const Sample *baseSample = nullptr;
                for (const Sample &candidate : vanillaData.samples)
                {
                    if (candidate.id == sample.id)
                    {
                        baseSample = &candidate;
                        break;
                    }
                }
                if (baseSample && baseSample->sha1 == sample.sha1 &&
                        baseSample->size == sample.size)
                    continue;
                if (!QDir().mkpath(QFileInfo(path).dir().path()))
                    return QStringLiteral("Cannot create override folder for %1.").arg(path);
                const QString error = SoundWavIO::write(sample, path);
                if (!error.isEmpty())
                    return error;
                QFile source(path);
                if (!source.open(QIODevice::ReadOnly))
                    continue;
                const QString hash = QString::fromLatin1(QCryptographicHash::hash(
                            source.readAll(), QCryptographicHash::Sha1).toHex());
                source.close();
                QJsonObject object;
                object.insert(QStringLiteral("id"), sample.id);
                object.insert(QStringLiteral("wavFile"),
                              QDir(folder).relativeFilePath(path));
                object.insert(QStringLiteral("hash"), hash);
                if (sampleIndices.contains(sample.id))
                    overrideSamples.replace(sampleIndices.value(sample.id), object);
                else
                {
                    sampleIndices.insert(sample.id, overrideSamples.size());
                    overrideSamples.append(object);
                }
            }
            overrideRoot.insert(QStringLiteral("samples"), overrideSamples);
        }
        QFile overrideOut(SoundProjectLayout::overrideIndexPath(folder));
        if (overrideOut.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            overrideOut.write(QJsonDocument(overrideRoot).toJson(QJsonDocument::Indented));
            overrideOut.close();
        }

        if (warningsOut)
            *warningsOut = warnings;
        if (progress)
            progress(total, total);
        return QString();
    }
} // namespace Sound
