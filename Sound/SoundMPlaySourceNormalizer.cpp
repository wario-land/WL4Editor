#include "SoundMPlaySourceNormalizer.h"

#include <QHash>
#include <QRegularExpression>

namespace Sound
{
    namespace
    {
        struct HeaderCandidate
        {
            int labelLine = -1;
            int endLine = -1;
            int trackCount = -1;
            int priority = -1;
            int echo = -1;
            QString label;
            QStringList trackLabels;
        };

        QString stripComment(const QString &line)
        {
            const int at = line.indexOf(QLatin1Char('@'));
            return (at >= 0 ? line.left(at) : line).trimmed();
        }

        bool parseInteger(const QString &text, int *value)
        {
            bool ok = false;
            const int number = text.trimmed().toInt(&ok, 0);
            if (!ok)
                return false;
            *value = number;
            return true;
        }

        bool isLabel(const QString &line, QString *name = nullptr, int *indent = nullptr)
        {
            static const QRegularExpression expression(
                        QStringLiteral("^(\\s*)([A-Za-z_.$][A-Za-z0-9_.$]*):"));
            const QRegularExpressionMatch match = expression.match(line);
            if (!match.hasMatch())
                return false;
            if (name)
                *name = match.captured(2);
            if (indent)
                *indent = match.captured(1).size();
            return true;
        }

        void collectLabels(const QStringList &lines, QHash<QString, int> *labels)
        {
            for (int i = 0; i < lines.size(); ++i)
            {
                QString label;
                if (isLabel(lines[i], &label))
                    labels->insert(label, i);
            }
        }

        HeaderCandidate findHeader(const QStringList &lines,
                                   const QHash<QString, int> &labels,
                                   QString *error)
        {
            QVector<HeaderCandidate> candidates;
            for (int i = 0; i < lines.size(); ++i)
            {
                QString label;
                if (!isLabel(lines[i], &label))
                    continue;

                int j = i + 1;
                auto skipTrivia = [&]()
                {
                    while (j < lines.size())
                    {
                        const QString text = stripComment(lines[j]);
                        if (text.isEmpty() ||
                                text == QStringLiteral(".align") ||
                                text.startsWith(QStringLiteral(".align ")) ||
                                text.startsWith(QStringLiteral(".global ")) ||
                                text.startsWith(QStringLiteral(".type ")) ||
                                text.startsWith(QStringLiteral(".size ")))
                        {
                            ++j;
                            continue;
                        }
                        break;
                    }
                };
                skipTrivia();
                if (j >= lines.size())
                    continue;

                const QString byteText = stripComment(lines[j]);
                if (!byteText.startsWith(QStringLiteral(".byte ")))
                    continue;
                QStringList byteParts = byteText.mid(6).split(QLatin1Char(','));
                int trackCount = -1;
                int byteLine = j;
                int headerValues[4] = { -1, -1, -1, -1 };
                if (byteParts.size() == 4)
                {
                    bool valid = true;
                    for (int valueIndex = 0; valueIndex < 4; ++valueIndex)
                    {
                        if (!parseInteger(byteParts[valueIndex], &headerValues[valueIndex]))
                        {
                            valid = false;
                            break;
                        }
                    }
                    if (!valid)
                        continue;
                    trackCount = headerValues[0];
                }
                else if (byteParts.size() == 1)
                {
                    bool valid = true;
                    if (!parseInteger(byteParts[0], &headerValues[0]))
                        continue;
                    trackCount = headerValues[0];
                    int line = j + 1;
                    for (int extra = 1; extra <= 3; ++extra)
                    {
                        while (line < lines.size() && stripComment(lines[line]).isEmpty())
                            ++line;
                        if (line >= lines.size())
                        {
                            valid = false;
                            break;
                        }
                        const QString extraText = stripComment(lines[line]);
                        if (!extraText.startsWith(QStringLiteral(".byte ")))
                        {
                            valid = false;
                            break;
                        }
                        const QStringList extraParts = extraText.mid(6).split(QLatin1Char(','));
                        if (extraParts.size() != 1 ||
                                !parseInteger(extraParts[0], &headerValues[extra]))
                        {
                            valid = false;
                            break;
                        }
                        byteLine = line;
                        ++line;
                    }
                    if (!valid)
                        continue;
                }
                else
                {
                    continue;
                }
                const int priority = headerValues[2];
                const int echo = headerValues[3];
                if (trackCount < 1 || trackCount > 16)
                    continue;

                int k = byteLine + 1;
                auto skipTriviaFrom = [&]()
                {
                    while (k < lines.size())
                    {
                        const QString text = stripComment(lines[k]);
                        if (text.isEmpty() ||
                                text == QStringLiteral(".align") ||
                                text.startsWith(QStringLiteral(".align ")))
                        {
                            ++k;
                            continue;
                        }
                        break;
                    }
                };
                skipTriviaFrom();
                if (k >= lines.size())
                    continue;
                const QString bankText = stripComment(lines[k]);
                if (bankText.startsWith(QStringLiteral(".word ")))
                {
                    ++k; // bank pointer word
                }
                else if (bankText.startsWith(QStringLiteral(".byte ")))
                {
                    const QStringList bankParts = bankText.mid(6).split(QLatin1Char(','));
                    if (bankParts.size() != 4)
                        continue;
                    bool validBank = true;
                    for (const QString &part : bankParts)
                    {
                        int value = 0;
                        if (!parseInteger(part, &value))
                            validBank = false;
                    }
                    if (!validBank)
                        continue;
                    ++k; // four-byte bank pointer
                }
                else
                {
                    continue;
                }

                HeaderCandidate candidate;
                candidate.labelLine = i;
                candidate.label = label;
                candidate.trackCount = trackCount;
                candidate.priority = priority;
                candidate.echo = echo;
                bool valid = true;
                for (int track = 0; track < trackCount; ++track)
                {
                    skipTriviaFrom();
                    if (k >= lines.size())
                    {
                        valid = false;
                        break;
                    }
                    const QString wordText = stripComment(lines[k]);
                    if (!wordText.startsWith(QStringLiteral(".word ")))
                    {
                        valid = false;
                        break;
                    }
                    const QString target = wordText.mid(6).trimmed();
                    if (target.isEmpty() || target[0].isDigit() ||
                            !labels.contains(target))
                    {
                        valid = false;
                        break;
                    }
                    candidate.trackLabels.append(target);
                    ++k;
                }
                if (!valid)
                    continue;
                candidate.endLine = k - 1;
                candidates.append(candidate);
            }

            if (candidates.isEmpty())
            {
                if (error)
                    *error = QStringLiteral("No valid MPlay song header was found.");
                return {};
            }
            if (candidates.size() > 1)
            {
                if (error)
                    *error = QStringLiteral("Multiple possible MPlay song headers were found; refusing to guess.");
                return {};
            }
            return candidates.first();
        }

        int firstTrackLine(const HeaderCandidate &candidate,
                           const QHash<QString, int> &labels)
        {
            int first = -1;
            for (const QString &label : candidate.trackLabels)
            {
                const int line = labels.value(label, -1);
                if (line >= 0 && (first < 0 || line < first))
                    first = line;
            }
            return first;
        }

        int findTextInsertionLine(const QStringList &lines)
        {
            int textLine = -1;
            for (int i = 0; i < lines.size(); ++i)
            {
                const QString text = stripComment(lines[i]);
                if (text == QStringLiteral(".text") ||
                        text == QStringLiteral(".section .text") ||
                        text.startsWith(QStringLiteral(".section .text,")))
                {
                    textLine = i;
                    break;
                }
            }
            if (textLine < 0)
                return -1;
            int insert = textLine + 1;
            while (insert < lines.size())
            {
                const QString text = stripComment(lines[insert]);
                if (text == QStringLiteral(".align") ||
                        text.startsWith(QStringLiteral(".align ")))
                {
                    ++insert;
                    continue;
                }
                break;
            }
            return insert;
        }
    } // namespace

    MPlaySourceHeader MPlaySourceNormalizer::analyzeHeader(const QString &source)
    {
        MPlaySourceHeader result;
        const QStringList lines = source.split(QLatin1Char('\n'));
        QHash<QString, int> labels;
        collectLabels(lines, &labels);
        QString error;
        const HeaderCandidate candidate = findHeader(lines, labels, &error);
        if (candidate.labelLine < 0)
        {
            result.error = error;
            return result;
        }
        result.found = true;
        result.trackCount = candidate.trackCount;
        result.priority = candidate.priority;
        result.echo = candidate.echo;
        result.labelLine = candidate.labelLine;
        result.endLine = candidate.endLine;
        result.label = candidate.label;
        result.firstTrackLine = firstTrackLine(candidate, labels);
        return result;
    }

    QString MPlaySourceNormalizer::normalize(const QString &source, QString *error,
                                             MPlaySourceHeader *header)
    {
        const QStringList lines = source.split(QLatin1Char('\n'));
        QHash<QString, int> labels;
        collectLabels(lines, &labels);
        QString localError;
        const HeaderCandidate candidate = findHeader(lines, labels, &localError);
        if (candidate.labelLine < 0)
        {
            if (error)
                *error = localError;
            return QString();
        }

        const int trackLine = firstTrackLine(candidate, labels);
        if (trackLine < 0)
        {
            if (error)
                *error = QStringLiteral("The song header has no resolvable track labels.");
            return QString();
        }

        if (header)
        {
            header->found = true;
            header->trackCount = candidate.trackCount;
            header->priority = candidate.priority;
            header->echo = candidate.echo;
            header->labelLine = candidate.labelLine;
            header->endLine = candidate.endLine;
            header->label = candidate.label;
            header->firstTrackLine = trackLine;
        }

        if (candidate.labelLine < trackLine)
        {
            if (error)
                error->clear();
            return source;
        }

        const int insertionLine = findTextInsertionLine(lines);
        if (insertionLine < 0)
        {
            if (error)
                *error = QStringLiteral("Cannot normalize header-at-end: no .text section was found.");
            return QString();
        }

        QStringList block;
        for (int i = candidate.labelLine; i <= candidate.endLine; ++i)
            block.append(lines[i]);

        QStringList result = lines;
        result.erase(result.begin() + candidate.labelLine,
                     result.begin() + candidate.endLine + 1);
        int insertAt = insertionLine;
        if (insertAt > candidate.endLine)
            insertAt -= block.size();
        for (int i = block.size() - 1; i >= 0; --i)
            result.insert(insertAt, block[i]);

        if (error)
            error->clear();
        return result.join(QLatin1Char('\n'));
    }
} // namespace Sound
