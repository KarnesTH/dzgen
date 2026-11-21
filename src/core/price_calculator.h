#pragma once

#include "core/categorizer.h"
#include "core/market_catalog.h"
#include "core/variant_grouper.h"

#include <QList>
#include <QStringList>
#include <optional>

struct PricedGroup {
    ItemGroup group;
    int maxPrice;
    int minPrice;
    bool estimated;
};

class PriceCalculator {
public:
    explicit PriceCalculator(const MarketCatalog &catalog);

    /// Prices every group of the category: base price from the median MaxPriceThreshold of the template category
    /// (or the default market price), multiplied by a rarity factor and a tier factor, rounded to a multiple of 5.
    /// The min price is 60 % of the max price. Groups without a nominal above 0 get rarity factor 1 and are marked as
    /// estimated.
    QList<PricedGroup> price(const ItemCategory &category, const QList<ItemGroup> &groups) const;

    /// Sums the nominal values above 0 of the base and all variants, or returns no value if there are none.
    static std::optional<int> groupNominal(const ItemGroup &group);

    /// Returns the square root of the category median nominal divided by the group nominal, limited to 0.25 to 4.
    static double rarityFactor(int groupNominal, int medianNominal);

    /// Returns the factor of the highest tier of the base and all variants: Tier1 0.8, Tier2 0.9, Tier3 1.1,
    /// Tier4 1.25, no tier 1.0.
    static double tierFactor(const ItemGroup &group);

    /// Rounds to the nearest multiple of 5, with 5 as the lowest result.
    static int roundPrice(double price);

private:
    MarketCatalog m_catalog;
};