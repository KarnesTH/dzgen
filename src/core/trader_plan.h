#pragma once

#include "core/categorizer.h"
#include "core/item_filter.h"
#include "core/price_calculator.h"
#include "core/server_directory.h"

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>
#include <expected>
#include <optional>

struct PlannedCategory {
    ItemCategory category;
    QList<PricedGroup> groups;
};

class TraderPlan {
    Q_DECLARE_TR_FUNCTIONS(TraderPlan)

public:
    /// Lists the folder names of all types sources of the server, starting with db.
    static std::expected<QStringList, QString> sources(const ServerDirectory &server);

    /// Loads the types of the given source and detects the prefix from all its entries (or uses the given one, or
    /// always Vanilla for db). Filters the entries against the Expansion market of the server without the market files of
    /// this prefix, then categorizes, groups variants and prices every group.
    static std::expected<TraderPlan, QString> create(const ServerDirectory &server, const QString &source,
                                                     const QStringList &excludePatterns,
                                                     const QStringList &includePatterns,
                                                     const std::optional<QString> &prefix);

    /// Returns profiles/ExpansionMod/Market below the profiles folder of the server.
    static QString marketPath(const ServerDirectory &server);

    QString prefix() const;

    QList<PlannedCategory> categories() const;

    QList<ExcludedEntry> excluded() const;

private:
    TraderPlan(const QString &prefix, const QList<PlannedCategory> &categories, const QList<ExcludedEntry> &excluded);

    QString m_prefix;
    QList<PlannedCategory> m_categories;
    QList<ExcludedEntry> m_excluded;
};
