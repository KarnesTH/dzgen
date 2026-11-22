#include "trader_plan.h"

#include "core/economy_core.h"
#include "core/prefix_detector.h"
#include "core/trader_config.h"
#include "core/trader_plus_config.h"
#include "core/variant_grouper.h"

#include <QDir>
#include <QFile>

std::expected<QStringList, QString> TraderPlan::sources(const ServerDirectory &server) {
    const auto core = EconomyCore::load(server.missionPath());
    if (!core) {
        return std::unexpected(core.error());
    }

    QStringList folders;
    for (const TypesSource &source: core->typesSources()) {
        if (!folders.contains(source.folder)) {
            folders.append(source.folder);
        }
    }
    return folders;
}

QList<TradeTarget> TraderPlan::targets(const ServerDirectory &server) {
    QList<TradeTarget> found;
    if (QDir(marketPath(server)).exists()) {
        found.append(TradeTarget::Expansion);
    }
    if (QFile::exists(QDir(traderPath(server)).filePath(TraderConfig::FileName))) {
        found.append(TradeTarget::Trader);
    }
    if (QFile::exists(QDir(traderPlusPath(server)).filePath(TraderPlusConfig::GeneralFileName))) {
        found.append(TradeTarget::TraderPlus);
    }
    return found;
}

std::expected<TraderPlan, QString> TraderPlan::create(const ServerDirectory &server, TradeTarget target,
                                                      const QString &source,
                                                      const QStringList &excludePatterns,
                                                      const QStringList &includePatterns,
                                                      const std::optional<QString> &prefix) {
    const auto core = EconomyCore::load(server.missionPath());
    if (!core) {
        return std::unexpected(core.error());
    }

    QList<TypeEntry> entries;
    bool found = false;
    for (const TypesSource &typesSource: core->typesSources()) {
        if (typesSource.folder != source) {
            continue;
        }
        const auto types = TypesFile::load(typesSource.path);
        if (!types) {
            return std::unexpected(types.error());
        }
        entries.append(types->entries());
        found = true;
    }
    if (!found) {
        return std::unexpected(tr("No types source named %1").arg(source));
    }

    QString usedPrefix;
    if (prefix) {
        usedPrefix = *prefix;
    } else if (source == u"db") {
        usedPrefix = "Vanilla";
    } else if (const auto detected = PrefixDetector::detect(entries)) {
        usedPrefix = *detected;
    } else {
        return std::unexpected(tr("No common prefix found in %1, set one with --prefix").arg(source));
    }

    std::expected<MarketCatalog, QString> catalog = std::unexpected(QString());
    switch (target) {
        case TradeTarget::Expansion:
            catalog = MarketCatalog::load(marketPath(server), usedPrefix);
            break;
        case TradeTarget::Trader:
            if (const auto config = TraderConfig::load(traderPath(server))) {
                catalog = config->catalog(usedPrefix);
            } else {
                catalog = std::unexpected(config.error());
            }
            break;
        case TradeTarget::TraderPlus:
            if (const auto config = TraderPlusConfig::load(traderPlusPath(server))) {
                catalog = config->catalog(usedPrefix);
            } else {
                catalog = std::unexpected(config.error());
            }
            break;
    }
    if (!catalog) {
        return std::unexpected(catalog.error());
    }

    const FilterResult filtered = ItemFilter(*catalog, excludePatterns, includePatterns).apply(entries);

    const PriceCalculator calculator(*catalog);
    QList<PlannedCategory> categories;
    for (const ItemCategory &category: Categorizer::categorize(filtered.kept)) {
        categories.append({category, calculator.price(category, VariantGrouper::group(category.items))});
    }

    return TraderPlan(usedPrefix, categories, filtered.excluded);
}

QString TraderPlan::marketPath(const ServerDirectory &server) {
    return QDir(server.profilesPath()).filePath("ExpansionMod/Market");
}

QString TraderPlan::traderPath(const ServerDirectory &server) {
    return QDir(server.profilesPath()).filePath("Trader");
}

QString TraderPlan::traderPlusPath(const ServerDirectory &server) {
    return QDir(server.profilesPath()).filePath("TraderPlus/TraderPlusConfig");
}

QString TraderPlan::prefix() const {
    return m_prefix;
}

QList<PlannedCategory> TraderPlan::categories() const {
    return m_categories;
}

QList<ExcludedEntry> TraderPlan::excluded() const {
    return m_excluded;
}

TraderPlan::TraderPlan(const QString &prefix, const QList<PlannedCategory> &categories,
                       const QList<ExcludedEntry> &excluded)
    : m_prefix(prefix), m_categories(categories), m_excluded(excluded) {
}
