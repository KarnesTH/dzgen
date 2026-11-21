#include "item_filter.h"

namespace {
QRegularExpression pattern(const QString &expression) {
    return QRegularExpression(expression, QRegularExpression::CaseInsensitiveOption);
}
}

ItemFilter::ItemFilter(const MarketCatalog &catalog, const QStringList &excludePatterns,
                       const QStringList &includePatterns)
    : m_catalog(catalog), m_excludePatterns(wildcards(excludePatterns)), m_includePatterns(wildcards(includePatterns)) {
}

FilterResult ItemFilter::apply(const QList<TypeEntry> &entries) const {
    FilterResult result;
    for (const TypeEntry &entry : entries) {
        if (const auto reason = reasonFor(entry)) {
            result.excluded.append({entry, *reason});
        } else {
            result.kept.append(entry);
        }
    }
    return result;
}

std::optional<ExclusionReason> ItemFilter::reasonFor(const TypeEntry &entry) const {
    static const QRegularExpression admin = pattern("(^|_)admin(_|$)");
    static const QRegularExpression templateEntry = pattern("^example$");
    static const QRegularExpression worldObject = pattern("^(zmb[mf]_|animal_|static_|staticobj_|land_|wreck_)|^(contaminatedarea|bonfire$|christmastree$)");
    static const QRegularExpression eventItem = pattern("keys(_|$)|^scientificbriefcase|^morsecodeleaflet");
    static const QRegularExpression itemState = pattern("_(ruined|opened)$");

    if (m_catalog.contains(entry.name)) {
        return ExclusionReason::InMarket;
    }
    if (matchesAny(m_includePatterns, entry.name)) {
        return std::nullopt;
    }
    if (matchesAny(m_excludePatterns, entry.name)) {
        return ExclusionReason::ExcludePattern;
    }
    if (admin.match(entry.name).hasMatch()) {
        return ExclusionReason::AdminItem;
    }
    if (templateEntry.match(entry.name).hasMatch()) {
        return ExclusionReason::Template;
    }
    if (worldObject.match(entry.name).hasMatch()) {
        return ExclusionReason::WorldObject;
    }
    if (eventItem.match(entry.name).hasMatch()) {
        return ExclusionReason::EventItem;
    }
    if (itemState.match(entry.name).hasMatch()) {
        return ExclusionReason::ItemState;
    }
    if (entry.crafted) {
        return ExclusionReason::Crafted;
    }
    return std::nullopt;
}

bool ItemFilter::matchesAny(const QList<QRegularExpression> &patterns, const QString &name) {
    for (const QRegularExpression &expression : patterns) {
        if (expression.match(name).hasMatch()) {
            return true;
        }
    }
    return false;
}

QList<QRegularExpression> ItemFilter::wildcards(const QStringList &patterns) {
    QList<QRegularExpression> expressions;
    for (const QString &wildcard : patterns) {
        expressions.append(pattern(QRegularExpression::wildcardToRegularExpression(wildcard)));
    }
    return expressions;
}