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

enum class TradeTarget { Expansion, Trader, TraderPlus };

struct PlannedCategory {
    ItemCategory category;
    QList<PricedGroup> groups;
};

class TraderPlan {
    Q_DECLARE_TR_FUNCTIONS(TraderPlan)

public:
    /// Lists the folder names of all types sources of the server, starting with db.
    static std::expected<QStringList, QString> sources(const ServerDirectory &server);

    /// Returns the trade systems found in the profiles folder: the Expansion market folder, Trader/TraderConfig.txt and
    /// TraderPlus/TraderPlusConfig/TraderPlusGeneralConfig.json.
    static QList<TradeTarget> targets(const ServerDirectory &server);

    /// Loads the types of the given source and detects the prefix from all its entries (or uses the given one, or
    /// always Vanilla for db). Filters the entries against the catalog of the target without the categories of this
    /// prefix, then categorizes, groups variants and prices every group.
    static std::expected<TraderPlan, QString> create(const ServerDirectory &server, TradeTarget target,
                                                     const QString &source,
                                                     const QStringList &excludePatterns,
                                                     const QStringList &includePatterns,
                                                     const std::optional<QString> &prefix);

    /// Returns profiles/ExpansionMod/Market below the profiles folder of the server.
    static QString marketPath(const ServerDirectory &server);

    /// Returns profiles/Trader below the profiles folder of the server.
    static QString traderPath(const ServerDirectory &server);

    /// Returns profiles/TraderPlus/TraderPlusConfig below the profiles folder of the server.
    static QString traderPlusPath(const ServerDirectory &server);

    QString prefix() const;

    QList<PlannedCategory> categories() const;

    QList<ExcludedEntry> excluded() const;

private:
    TraderPlan(const QString &prefix, const QList<PlannedCategory> &categories, const QList<ExcludedEntry> &excluded);

    QString m_prefix;
    QList<PlannedCategory> m_categories;
    QList<ExcludedEntry> m_excluded;
};
