#ifndef SOUNDMPLAYDECODER_H
#define SOUNDMPLAYDECODER_H

#include <QByteArray>
#include <QMap>
#include <QString>
#include <QVector>

namespace Sound
{
    enum class MPlayCommandKind
    {
        Unknown,
        Wait,
        Note,
        Tie,
        Eot,
        Fine,
        Goto,
        Patt,
        Pend,
        Rept,
        MemAcc,
        Prio,
        Tempo,
        Keysh,
        Voice,
        Vol,
        Pan,
        Bend,
        Bendr,
        Lfos,
        Lfodl,
        Mod,
        Modt,
        Tune,
        Xcmd
    };

    struct MPlayCommandInfo
    {
        const char *name = "";
        MPlayCommandKind kind = MPlayCommandKind::Unknown;
        int fixedLength = 1;
        int pointerOffset = -1; // -1 = no pointer
        int argumentCount = 0;
        bool noteLike = false;
        bool updatesLastCommand = false;
    };

    struct MPlayDecodedCommand
    {
        quint32 offset = 0;
        quint8 opcode = 0;
        int length = 0;
        bool known = false;
        bool running = false;       // command byte was omitted
        MPlayCommandKind kind = MPlayCommandKind::Unknown;
        QByteArray raw;             // bytes actually consumed from the track
        quint32 pointerTarget = 0xFFFFFFFFu;
        bool hasPointer = false;
        QString name;
    };

    struct MPlayDecodedTrack
    {
        quint32 start = 0;
        quint32 end = 0;
        QVector<MPlayDecodedCommand> commands;
        QMap<quint32, quint32> pointerTargets; // command offset -> target
        bool foundFine = false;
        QString warning;
    };

    class MPlayDecoder
    {
    public:
        static MPlayCommandInfo commandInfo(quint8 opcode);
        static QString commandName(quint8 opcode);
        static MPlayDecodedTrack decodeTrack(const unsigned char *rom, quint32 romSize,
                                             quint32 start);
    };
} // namespace Sound

#endif // SOUNDMPLAYDECODER_H
