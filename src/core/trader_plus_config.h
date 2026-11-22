#pragma once

#include "core/categorizer.h"
#include "core/market_catalog.h"
#include "core/price_calculator.h"

#include <QCoreApplication>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QString>
#include <QStringList>

#include <expected>
#include <optional>

struct TraderPlusTrader {
    int id = 0;
    QString name;
    QString role;
};

struct TraderPlusInsertion {
    int trader = 0;
    QString category;
    QStringList products;
};

class TraderPlusConfig {
    Q_DECLARE_TR_FUNCTIONS(TraderPlusConfig)

public:
    static constexpr auto GeneralFileName = "TraderPlusGeneralConfig.json";
    static constexpr auto PriceFileName = "TraderPlusPriceConfig.json";
    static constexpr auto IdsFileName = "TraderPlusIDsConfig.json";

    /// Reads the traders from TraderPlusGeneralConfig.json in the folder, plus TraderPlusPriceConfig.json and
    /// TraderPlusIDsConfig.json when they exist.
    static std::expected<TraderPlusConfig, QString> load(const QString &folderPath);

    /// Returns the traders of the general config sorted by Id.
    QList<TraderPlusTrader> traders() const;

    /// Builds a catalog of the class names and buy prices above 0 of every price category, skipping categories whose
    /// name starts with the ignored prefix and a space.
    MarketCatalog catalog(const QString &ignoredPrefix) const;

    /// Returns the Id of the first trader whose categories contain the template category (compared normalized).
    std::optional<int> traderFor(const QString &templateCategory) const;

    /// Returns the number of categories in the price config.
    qsizetype categoryCount() const;

    /// Returns true when the price config has a category with this name (case-insensitive).
    bool hasCategory(const QString &name) const;

    /// Adds every category with its products to the price config and its name to the categories of its trader Id. The
    /// IDs config gets one entry per trader of the general config. Existing categories of the same name are removed
    /// first with `overwrite` and refused otherwise. Missing files are created, existing ones are copied to
    /// <file>.bak first when `backup` is set. Both files are written with 4-space indentation. Returns the written paths.
    std::expected<QStringList, QString> write(const QList<TraderPlusInsertion> &insertions, bool overwrite,
                                              bool backup = true) const;

    /// Returns 1 for Weapons, -1 for Ammo, 0 for Magazines and 1 otherwise.
    static int tradeQuantityOf(const QString &category);

    /// Returns one `Class,1,-1,TradeQuantity,Buy,Sell` product per base and variant of every group, with the max price
    /// as buy and the min price as sell price.
    static QStringList products(const ItemCategory &category, const QList<PricedGroup> &groups);

    /// Renders JSON with 4-space indentation. Object keys follow the TraderPlus order (Version, settings,
    /// TraderCategories, CategoryName, Products, IDs, Id, Categories, LicencesRequired, CurrenciesAccepted), all other
    /// keys follow in alphabetical order.
    static QString render(const QJsonValue &value, int depth = 0);

private:
    TraderPlusConfig() = default;

    /// Reads a JSON object file, stripping a UTF-8 BOM.
    static std::expected<QJsonObject, QString> readObject(const QString &path);

    /// Copies an existing file to <file>.bak when `backup` is set and writes the content.
    static std::expected<void, QString> save(const QString &path, const QString &content, bool backup);

    QString m_folderPath;
    QList<TraderPlusTrader> m_traders;
    QJsonObject m_price;
    QJsonObject m_ids;
};
