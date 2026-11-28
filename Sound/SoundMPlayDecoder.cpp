#include "SoundMPlayDecoder.h"

#include <algorithm>

namespace Sound
{
    namespace
    {
        const char *waitNames[] = {
            "W00", "W01", "W02", "W03", "W04", "W05", "W06", "W07",
            "W08", "W09", "W10", "W11", "W12", "W13", "W14", "W15",
            "W16", "W17", "W18", "W19", "W20", "W21", "W22", "W23",
            "W24", "W28", "W30", "W32", "W36", "W40", "W42", "W44",
            "W48", "W52", "W54", "W56", "W60", "W64", "W66", "W68",
            "W72", "W76", "W78", "W80", "W84", "W88", "W90", "W92",
            "W96"
        };

        const char *noteNames[] = {
            "N01", "N02", "N03", "N04", "N05", "N06", "N07", "N08",
            "N09", "N10", "N11", "N12", "N13", "N14", "N15", "N16",
            "N17", "N18", "N19", "N20", "N21", "N22", "N23", "N24",
            "N28", "N30", "N32", "N36", "N40", "N42", "N44", "N48",
            "N52", "N54", "N56", "N60", "N64", "N66", "N68", "N72",
            "N76", "N78", "N80", "N84", "N88", "N90", "N92", "N96"
        };

        quint32 readU32(const unsigned char *rom, quint32 offset, quint32 romSize)
        {
            if (!rom || offset + 4 > romSize)
                return 0xFFFFFFFFu;
            return static_cast<quint32>(rom[offset]) |
                   (static_cast<quint32>(rom[offset + 1]) << 8) |
                   (static_cast<quint32>(rom[offset + 2]) << 16) |
                   (static_cast<quint32>(rom[offset + 3]) << 24);
        }

        quint32 pointerToOffset(quint32 pointer)
        {
            if (!pointer)
                return 0xFFFFFFFFu;
            return pointer >= 0x08000000u ? pointer - 0x08000000u : pointer;
        }

        bool hasBytes(const unsigned char *rom, quint32 romSize, quint32 pc, int count)
        {
            return rom && pc + static_cast<quint32>(count) <= romSize;
        }
    } // namespace

    MPlayCommandInfo MPlayDecoder::commandInfo(quint8 opcode)
    {
        MPlayCommandInfo info;
        if (opcode >= 0x80 && opcode <= 0xB0)
        {
            info.kind = MPlayCommandKind::Wait;
            info.fixedLength = 1;
            return info;
        }
        switch (opcode)
        {
        case 0xB1: info.kind = MPlayCommandKind::Fine; info.name = "FINE"; break;
        case 0xB2: info.kind = MPlayCommandKind::Goto; info.name = "GOTO";
            info.fixedLength = 5; info.pointerOffset = 1; break;
        case 0xB3: info.kind = MPlayCommandKind::Patt; info.name = "PATT";
            info.fixedLength = 5; info.pointerOffset = 1; break;
        case 0xB4: info.kind = MPlayCommandKind::Pend; info.name = "PEND"; break;
        case 0xB5: info.kind = MPlayCommandKind::Rept; info.name = "REPT";
            info.fixedLength = 6; info.pointerOffset = 2; break;
        case 0xB9: info.kind = MPlayCommandKind::MemAcc; info.name = "MEMACC";
            info.fixedLength = 4; info.argumentCount = 3; break;
        case 0xBA: info.kind = MPlayCommandKind::Prio; info.name = "PRIO";
            info.fixedLength = 2; info.argumentCount = 1; break;
        case 0xBB: info.kind = MPlayCommandKind::Tempo; info.name = "TEMPO";
            info.fixedLength = 2; info.argumentCount = 1; break;
        case 0xBC: info.kind = MPlayCommandKind::Keysh; info.name = "KEYSH";
            info.fixedLength = 2; info.argumentCount = 1; break;
        case 0xBD: info.kind = MPlayCommandKind::Voice; info.name = "VOICE";
            info.fixedLength = 2; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xBE: info.kind = MPlayCommandKind::Vol; info.name = "VOL";
            info.fixedLength = 2; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xBF: info.kind = MPlayCommandKind::Pan; info.name = "PAN";
            info.fixedLength = 2; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xC0: info.kind = MPlayCommandKind::Bend; info.name = "BEND";
            info.fixedLength = 2; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xC1: info.kind = MPlayCommandKind::Bendr; info.name = "BENDR";
            info.fixedLength = 2; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xC2: info.kind = MPlayCommandKind::Lfos; info.name = "LFOS";
            info.fixedLength = 2; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xC3: info.kind = MPlayCommandKind::Lfodl; info.name = "LFODL";
            info.fixedLength = 2; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xC4: info.kind = MPlayCommandKind::Mod; info.name = "MOD";
            info.fixedLength = 2; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xC5: info.kind = MPlayCommandKind::Modt; info.name = "MODT";
            info.fixedLength = 2; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xC8: info.kind = MPlayCommandKind::Tune; info.name = "TUNE";
            info.fixedLength = 2; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xCD: info.kind = MPlayCommandKind::Xcmd; info.name = "XCMD";
            info.fixedLength = 3; info.argumentCount = 2; info.updatesLastCommand = true; break;
        case 0xCE: info.kind = MPlayCommandKind::Eot; info.name = "EOT";
            info.fixedLength = 1; info.argumentCount = 1; info.updatesLastCommand = true; break;
        case 0xCF: info.kind = MPlayCommandKind::Tie; info.name = "TIE";
            info.fixedLength = 1; info.noteLike = true; info.updatesLastCommand = true; break;
        default:
            break;
        }
        if (opcode >= 0xD0)
        {
            info.kind = MPlayCommandKind::Note;
            info.fixedLength = 1;
            info.noteLike = true;
            info.updatesLastCommand = true;
        }
        return info;
    }

    QString MPlayDecoder::commandName(quint8 opcode)
    {
        if (opcode >= 0x80 && opcode <= 0xB0)
            return QString::fromLatin1(waitNames[opcode - 0x80]);
        if (opcode >= 0xD0)
        {
            const int index = opcode - 0xD0;
            if (index >= 0 && index < static_cast<int>(sizeof(noteNames) / sizeof(noteNames[0])))
                return QString::fromLatin1(noteNames[index]);
        }
        const MPlayCommandInfo info = commandInfo(opcode);
        return info.name ? QString::fromLatin1(info.name) : QString();
    }

    MPlayDecodedTrack MPlayDecoder::decodeTrack(const unsigned char *rom, quint32 romSize,
                                                quint32 start)
    {
        MPlayDecodedTrack track;
        track.start = start;
        if (!rom || start >= romSize)
        {
            track.end = start;
            track.warning = QStringLiteral("track start is outside the ROM");
            return track;
        }

        const quint32 limit = std::min<quint32>(romSize, start + 0x20000u);
        quint32 pc = start;
        quint8 lastCommand = 0;

        auto appendRaw = [&](quint32 offset, int length)
        {
            MPlayDecodedCommand command;
            command.offset = offset;
            command.opcode = rom[offset];
            command.length = length;
            command.known = false;
            command.raw = QByteArray(reinterpret_cast<const char *>(rom + offset), length);
            track.commands.append(command);
        };

        while (pc < limit)
        {
            const quint8 commandByte = rom[pc];

            if (commandByte >= 0x80)
            {
                MPlayCommandInfo info = commandInfo(commandByte);
                int length = info.fixedLength;
                if (info.noteLike || commandByte == 0xCE)
                {
                    length = 1;
                    while (length < 4 && hasBytes(rom, romSize, pc, length + 1) &&
                           rom[pc + length] < 0x80)
                        ++length;
                }
                if (length < 1 || !hasBytes(rom, romSize, pc, length))
                    break;

                MPlayDecodedCommand command;
                command.offset = pc;
                command.opcode = commandByte;
                command.length = length;
                command.kind = info.kind;
                command.name = commandName(commandByte);
                command.known = !command.name.isEmpty();
                command.raw = QByteArray(reinterpret_cast<const char *>(rom + pc), length);
                if (info.pointerOffset >= 0 && info.pointerOffset + 4 <= length)
                {
                    command.hasPointer = true;
                    command.pointerTarget = pointerToOffset(readU32(rom, pc + info.pointerOffset,
                                                                    romSize));
                    track.pointerTargets.insert(pc, command.pointerTarget);
                }
                track.commands.append(command);

                if (info.updatesLastCommand)
                    lastCommand = commandByte;

                pc += static_cast<quint32>(length);
                if (commandByte == 0xB1)
                {
                    track.foundFine = true;
                    break;
                }
                continue;
            }

            // Bytes below 0x80 are omitted-command data only when the engine
            // has a previous command that can be repeated.
            if (lastCommand < 0xBD)
            {
                appendRaw(pc, 1);
                ++pc;
                continue;
            }

            const MPlayCommandInfo lastInfo = commandInfo(lastCommand);
            const bool noteLike = lastInfo.noteLike;
            int length = 0;
            if (noteLike)
            {
                // ply_note consumes key, then optional velocity and gate.
                length = 1;
                while (length < 4 && hasBytes(rom, romSize, pc, length + 1) &&
                       rom[pc + length] < 0x80)
                    ++length;
            }
            else
            {
                const MPlayCommandInfo info = commandInfo(lastCommand);
                const int args = std::max(0, info.argumentCount);
                length = 0;
                while (length < args && hasBytes(rom, romSize, pc, length + 1) &&
                       rom[pc + length] < 0x80)
                    ++length;
                if (args == 0 || length < args)
                {
                    appendRaw(pc, 1);
                    ++pc;
                    continue;
                }
            }

            MPlayDecodedCommand command;
            command.offset = pc;
            command.opcode = lastCommand;
            command.length = length;
            command.running = true;
            command.kind = commandInfo(command.opcode).kind;
            command.name = commandName(command.opcode);
            command.known = !command.name.isEmpty();
            command.raw = QByteArray(reinterpret_cast<const char *>(rom + pc), length);
            track.commands.append(command);
            pc += static_cast<quint32>(length);
        }

        track.end = pc;
        if (!track.foundFine)
            track.warning = QStringLiteral("FINE was not found before the scan limit");
        return track;
    }
} // namespace Sound
