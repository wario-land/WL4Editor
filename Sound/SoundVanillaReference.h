#ifndef SOUNDVANILLAREFERENCE_H
#define SOUNDVANILLAREFERENCE_H

#include "SoundTypes.h"

#include <QByteArray>
#include <QJsonObject>

namespace Sound
{
    class SoundVanillaReference
    {
    public:
        static QJsonObject songEntry(int songId);
        static ParseResult parse(const unsigned char *rom, quint32 romSize);
        static bool matches(const Song &song, const unsigned char *rom, quint32 romSize);
        static QByteArray songBytes(const Song &song, const unsigned char *rom, quint32 romSize);
    };
} // namespace Sound

#endif // SOUNDVANILLAREFERENCE_H
