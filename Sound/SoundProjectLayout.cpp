#include "SoundProjectLayout.h"

#include <QDir>
#include <QFileInfo>

namespace Sound
{
    QString SoundProjectLayout::baseFolder(const QString &projectFolder)
    {
        return QDir(projectFolder).filePath(QStringLiteral("base"));
    }

    QString SoundProjectLayout::overridesFolder(const QString &projectFolder)
    {
        return QDir(projectFolder).filePath(QStringLiteral("overrides"));
    }

    QString SoundProjectLayout::baseManifestPath(const QString &projectFolder)
    {
        return QDir(baseFolder(projectFolder)).filePath(QStringLiteral("soundmanifest.json"));
    }

    QString SoundProjectLayout::overrideIndexPath(const QString &projectFolder)
    {
        return QDir(overridesFolder(projectFolder)).filePath(QStringLiteral("overrides.json"));
    }

    QString SoundProjectLayout::baseSongsFolder(const QString &projectFolder)
    {
        return QDir(baseFolder(projectFolder)).filePath(QStringLiteral("songs"));
    }

    QString SoundProjectLayout::baseSamplesFolder(const QString &projectFolder)
    {
        return QDir(baseFolder(projectFolder)).filePath(QStringLiteral("samples"));
    }

    QString SoundProjectLayout::baseSoundfontFolder(const QString &projectFolder)
    {
        return QDir(baseFolder(projectFolder)).filePath(QStringLiteral("soundfont"));
    }

    QString SoundProjectLayout::basePsgPath(const QString &projectFolder)
    {
        return QDir(baseFolder(projectFolder)).filePath(QStringLiteral("psg.json"));
    }

    QString SoundProjectLayout::overrideSongPath(const QString &projectFolder, int songId)
    {
        return QDir(overridesFolder(projectFolder)).filePath(
                    QStringLiteral("songs/%1.s").arg(songId, 4, 10, QLatin1Char('0')));
    }

    QString SoundProjectLayout::overrideSamplePath(const QString &projectFolder, int sampleId)
    {
        return QDir(overridesFolder(projectFolder)).filePath(
                    QStringLiteral("samples/%1.wav").arg(sampleId, 4, 10, QLatin1Char('0')));
    }

    QString SoundProjectLayout::overrideSf2Path(const QString &projectFolder)
    {
        return QDir(overridesFolder(projectFolder)).filePath(QStringLiteral("soundfont/WL4.sf2"));
    }

    QString SoundProjectLayout::overridePsgPath(const QString &projectFolder)
    {
        return QDir(overridesFolder(projectFolder)).filePath(QStringLiteral("psg.json"));
    }

    QString SoundProjectLayout::effectiveSongPath(const QString &projectFolder, int songId,
                                                  const QString &basePath)
    {
        const QString override = overrideSongPath(projectFolder, songId);
        return QFileInfo::exists(override) ? override : basePath;
    }

    QString SoundProjectLayout::effectiveSamplePath(const QString &projectFolder, int sampleId,
                                                    const QString &basePath)
    {
        const QString override = overrideSamplePath(projectFolder, sampleId);
        return QFileInfo::exists(override) ? override : basePath;
    }

    QString SoundProjectLayout::effectiveSf2Path(const QString &projectFolder, const QString &basePath)
    {
        const QString override = overrideSf2Path(projectFolder);
        return QFileInfo::exists(override) ? override : basePath;
    }

    QString SoundProjectLayout::effectivePsgPath(const QString &projectFolder, const QString &basePath)
    {
        const QString override = overridePsgPath(projectFolder);
        return QFileInfo::exists(override) ? override : basePath;
    }
} // namespace Sound
