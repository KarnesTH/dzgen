#include "variant_grouper.h"

#include <QHash>
#include <QRegularExpression>
#include <algorithm>

QList<ItemGroup> VariantGrouper::group(const QList<TypeEntry> &entries) {
    QStringList stems;
    QHash<QString, QList<TypeEntry>> members;
    for (const TypeEntry &entry : entries) {
        const QString stem = stemOf(entry.name).toLower();
        if (!members.contains(stem)) {
            stems.append(stem);
        }
        members[stem].append(entry);
    }

    QList<ItemGroup> groups;
    for (const QString &stem : stems) {
        QList<TypeEntry> group = members.value(stem);
        std::sort(group.begin(), group.end(), [](const TypeEntry &a, const TypeEntry &b) {
            return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
        });

        const auto exact = std::find_if(group.begin(), group.end(), [&stem](const TypeEntry &entry) {
            return entry.name.toLower() == stem;
        });
        const auto base = exact != group.end() ? exact : group.begin();

        ItemGroup result{*base, {}};
        group.erase(base);
        result.variants = group;
        groups.append(result);
    }
    return groups;
}

QString VariantGrouper::stemOf(const QString &name) {
    static const QRegularExpression suffix(
        "_((dark|light|multicam)_)?(black|green|blue|red|tan|grey|gray|brown|white|beige|woodland|yellow|ucp|olive|tropic|"
        "alpine|atacs|erdl|multicam|multicamblack|desert|orange|winter|camo|pink|khaki|navyblue|navy|natural|gold|"
        "purple|digitan|digi|upc|autumn|summer|spring|violet|wine|snow|wood|skyblue|lightblue|darkgrey|mossy|spotted|"
        "od|multi|nwu|worn|[a-z]+rust)$",
        QRegularExpression::CaseInsensitiveOption);

    QString stem = name;
    stem.remove(suffix);
    return stem;
}