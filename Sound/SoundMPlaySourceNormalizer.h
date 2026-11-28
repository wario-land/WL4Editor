#ifndef SOUNDMPLAYSOURCENORMALIZER_H
#define SOUNDMPLAYSOURCENORMALIZER_H

#include <QString>
#include <QStringList>

namespace Sound
{
    struct MPlaySourceHeader
    {
        bool found = false;
        int trackCount = -1;
        int priority = -1;
        int echo = -1;
        int labelLine = -1;
        int endLine = -1;
        int firstTrackLine = -1;
        QString label;
        QString error;
    };

    // Moves an MPlay song header from the end of a .s file to the start of
    // .text. It only moves a structurally validated header block; it never
    // rewrites track bytes or guesses at numeric pointers.
    class MPlaySourceNormalizer
    {
    public:
        static QString normalize(const QString &source, QString *error = nullptr,
                                 MPlaySourceHeader *header = nullptr);
        static MPlaySourceHeader analyzeHeader(const QString &source);
    };
} // namespace Sound

#endif // SOUNDMPLAYSOURCENORMALIZER_H
