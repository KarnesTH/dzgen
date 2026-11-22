#pragma once

#include "core/types_file.h"

#include <QList>
#include <QString>

struct ItemCategory {
    QString name;
    QString templateCategory;
    QList<TypeEntry> items;
};

class Categorizer {
public:
    /// Assigns every entry to a market category and returns the categories sorted by name. Entries without a
    /// types.xml category are treated as having the most common category of the other entries.
    static QList<ItemCategory> categorize(const QList<TypeEntry> &entries);

    /// Picks the rule group from the types.xml category and returns the category of the first matching rule in that
    /// group, then of the first matching rule in all groups, then the fallback of the group (Weapons, Clothing,
    /// Containers, Tools, Food, Vehicle_Parts or Other).
    static QString categoryOf(const QString &name, const QString &typesCategory);

    /// Returns the vanilla market category whose traders and trader mode the given category takes over, or an empty
    /// string for Other.
    static QString templateOf(const QString &category);

    /// Returns the prefix, a space and the category name with underscores replaced by spaces.
    static QString displayName(const QString &prefix, const ItemCategory &category);

    /// Returns the name in lowercase with everything but letters and digits removed.
    static QString normalized(const QString &name);

private:
    /// Returns the most frequent non-empty types.xml category of the entries.
    static QString dominantCategory(const QList<TypeEntry> &entries);
};
