#ifndef SOUNDEXPORT_H
#define SOUNDEXPORT_H

#include "SoundTypes.h"

#include <QString>
#include <QStringList>

#include <functional>

namespace Sound
{
    // Writes the generated baseline to
    // <rom directory>/<rom base name>_sound/base/:
    //   soundmanifest.json
    //   songs/<id>.s
    //   samples/*.wav
    //   soundfont/WL4.sf2
    //   psg.json
    // The sibling overrides/ folder is user-owned and is never modified here.
    //
    // The .s files are the authoritative song format. MIDI export is added in
    // the next phase. The function returns an error string, or an empty string
    // on success.
    class SoundExport
    {
    public:
        static QString defaultFolder(const QString &romPath);
        static QString exportAll(const ParseResult &data, const unsigned char *rom,
                                 quint32 romSize, const QString &folder,
                                 const std::function<void(int, int)> &progress = {},
                                 QStringList *warningsOut = nullptr);
    };
} // namespace Sound

#endif // SOUNDEXPORT_H
