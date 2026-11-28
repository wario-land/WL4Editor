#ifndef SOUNDPROJECTLAYOUT_H
#define SOUNDPROJECTLAYOUT_H

#include <QString>

namespace Sound
{
    class SoundProjectLayout
    {
    public:
        static QString baseFolder(const QString &projectFolder);
        static QString overridesFolder(const QString &projectFolder);
        static QString baseManifestPath(const QString &projectFolder);
        static QString overrideIndexPath(const QString &projectFolder);

        static QString baseSongsFolder(const QString &projectFolder);
        static QString baseSamplesFolder(const QString &projectFolder);
        static QString baseSoundfontFolder(const QString &projectFolder);
        static QString basePsgPath(const QString &projectFolder);

        static QString overrideSongPath(const QString &projectFolder, int songId);
        static QString overrideSamplePath(const QString &projectFolder, int sampleId);
        static QString overrideSf2Path(const QString &projectFolder);
        static QString overridePsgPath(const QString &projectFolder);

        static QString effectiveSongPath(const QString &projectFolder, int songId,
                                         const QString &basePath);
        static QString effectiveSamplePath(const QString &projectFolder, int sampleId,
                                           const QString &basePath);
        static QString effectiveSf2Path(const QString &projectFolder, const QString &basePath);
        static QString effectivePsgPath(const QString &projectFolder, const QString &basePath);
    };
} // namespace Sound

#endif // SOUNDPROJECTLAYOUT_H
