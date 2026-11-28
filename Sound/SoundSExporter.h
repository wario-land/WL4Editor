#ifndef SOUNDSEXPORTER_H
#define SOUNDSEXPORTER_H

#include "SoundTypes.h"

#include <QString>
#include <QStringList>

namespace Sound
{
    // MPlay disassembler. It decodes the command stream, including
    // running-status notes/commands, and emits a self-contained .s file for
    // the external arm-none-eabi toolchain. Known commands become readable
    // .byte rows with mnemonic/raw comments; only genuinely unknown or
    // ambiguous bytes remain raw .byte data. All addresses are ROM file
    // offsets.
    class SoundSExporter
    {
    public:
        static QString exportSong(const ParseResult &data, const Song &song,
                                  const unsigned char *rom, quint32 romSize,
                                  const QString &filePath,
                                  QStringList *warnings = nullptr);
    };
} // namespace Sound

#endif // SOUNDSEXPORTER_H
