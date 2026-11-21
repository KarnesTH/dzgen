#pragma once

#include "core/types_file.h"

#include <QList>
#include <QString>

struct ItemGroup {
    TypeEntry base;
    QList<TypeEntry> variants;
};

class VariantGrouper {
public:
    /// Removes a trailing color or camo suffix (e.g. _black, _dark_woodland, _multicam_tropic, _bluerust) from every name and groups
    /// entries with the same remaining stem. The entry named exactly like the stem becomes the base, otherwise the
    /// alphabetically first one. Groups keep the order in which their stems first appear.
    static QList<ItemGroup> group(const QList<TypeEntry> &entries);

    /// Returns the name without its trailing color or camo suffix, or the unchanged name if it has none.
    static QString stemOf(const QString &name);
};