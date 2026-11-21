#pragma once

#include "core/types_file.h"

#include <QHash>
#include <QList>
#include <QString>
#include <optional>

class PrefixDetector {
public:
    /// Takes the part of every name before the first underscore (names without underscore have none), counts these
    /// parts case-insensitively and returns the most frequent one if it covers more than half of all entries, in its
    /// most frequent spelling.
    static std::optional<QString> detect(const QList<TypeEntry> &entries);

private:
    /// Returns the key with the highest count; on equal counts the alphabetically smaller key.
    static QString mostFrequent(const QHash<QString, int> &counts);
};