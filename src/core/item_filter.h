#pragma once

#include "core/market_catalog.h"
#include "core/types_file.h"

#include <QList>
#include <QRegularExpression>
#include <QStringList>
#include <optional>

enum class ExclusionReason {
    InMarket,
    AdminItem,
    Template,
    WorldObject,
    EventItem,
    ItemState,
    Crafted,
    ExcludePattern,
};

struct ExcludedEntry {
    TypeEntry entry;
    ExclusionReason reason;
};

struct FilterResult {
    QList<TypeEntry> kept;
    QList<ExcludedEntry> excluded;
};

class ItemFilter {
public:
    /// Converts the exclude and include patterns from wildcards (* and ?) into case-insensitive regular expressions.
    ItemFilter(const MarketCatalog &catalog, const QStringList &excludePatterns, const QStringList &includePatterns);

    /// Checks every entry in this order: already in the market, matching an include pattern (kept), matching an
    /// exclude pattern, then the default exclusions for admin items, templates, world objects, event and quest
    /// items, item states and crafted items.
    FilterResult apply(const QList<TypeEntry> &entries) const;

private:
    /// Returns the reason the entry is excluded, or no value if it is kept.
    std::optional<ExclusionReason> reasonFor(const TypeEntry &entry) const;

    /// Returns true if any of the patterns matches the whole name.
    static bool matchesAny(const QList<QRegularExpression> &patterns, const QString &name);

    /// Converts wildcard patterns into anchored, case-insensitive regular expressions.
    static QList<QRegularExpression> wildcards(const QStringList &patterns);

    MarketCatalog m_catalog;
    QList<QRegularExpression> m_excludePatterns;
    QList<QRegularExpression> m_includePatterns;
};