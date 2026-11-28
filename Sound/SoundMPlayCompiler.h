#ifndef SOUNDMPLAYCOMPILER_H
#define SOUNDMPLAYCOMPILER_H

#include <QByteArray>
#include <QString>

namespace Sound
{
    // Compiles a standalone MPlay .s source into a song binary.
    //
    // Project metadata lives in soundmanifest.json and the Sound Manager, not
    // in @ wl4-* comments. The source may use the standard MPlay symbolic
    // constants; `.include "MPlayDef.s"` is replaced with WL4Editor's
    // clean-room constant file before assembly. A structurally valid
    // header-at-end source is normalized to the start of .text first.
    //
    // The ARM EABI assembler/linker remains the encoder backend. No automatic
    // compression, wait merging, or PATT/REPT generation is performed.
    class SoundMPlayCompiler
    {
    public:
        static QString compileFile(const QString &sFile, quint32 dataAddress,
                                   QByteArray &binary, QString *normalizedSource = nullptr);
    };
} // namespace Sound

#endif // SOUNDMPLAYCOMPILER_H
