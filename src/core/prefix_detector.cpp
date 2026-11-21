#include "prefix_detector.h"

#include <QHash>

std::optional<QString> PrefixDetector::detect(const QList<TypeEntry> &entries) {
    QHash<QString, int> counts;
    QHash<QString, QHash<QString, int>> spellings;
    for (const TypeEntry &entry : entries) {
        if (!entry.name.contains('_')) {
            continue;
        }
        const QString part = entry.name.section('_', 0, 0);
        if (part.isEmpty()) {
            continue;
        }
        ++counts[part.toLower()];
        ++spellings[part.toLower()][part];
    }

    if (counts.isEmpty()) {
        return std::nullopt;
    }

    const QString prefix = mostFrequent(counts);
    if (counts.value(prefix) * 2 <= entries.size()) {
        return std::nullopt;
    }
    return mostFrequent(spellings.value(prefix));
}

QString PrefixDetector::mostFrequent(const QHash<QString, int> &counts) {
    QString best;
    int highest = 0;
    for (auto it = counts.cbegin(); it != counts.cend(); ++it) {
        if (it.value() > highest || (it.value() == highest && it.key() < best)) {
            best = it.key();
            highest = it.value();
        }
    }
    return best;
}