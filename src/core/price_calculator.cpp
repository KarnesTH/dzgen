#include "price_calculator.h"

#include <QHash>
#include <algorithm>
#include <cmath>

namespace {
constexpr double MinPriceRatio = 0.6;
constexpr double MinRarity = 0.25;
constexpr double MaxRarity = 4.0;
constexpr int FallbackMaxPrice = 1000;
}

PriceCalculator::PriceCalculator(const MarketCatalog &catalog)
    : m_catalog(catalog) {
}

QList<PricedGroup> PriceCalculator::price(const ItemCategory &category, const QList<ItemGroup> &groups) const {
    const int basePrice = m_catalog.medianMaxPrice(category.templateCategory)
                              .value_or(m_catalog.defaultMaxPrice().value_or(FallbackMaxPrice));

    QList<int> nominals;
    for (const ItemGroup &group : groups) {
        if (const auto nominal = groupNominal(group)) {
            nominals.append(*nominal);
        }
    }
    const std::optional<int> medianNominal = MarketCatalog::median(nominals);

    QList<PricedGroup> priced;
    for (const ItemGroup &group : groups) {
        const std::optional<int> nominal = groupNominal(group);
        const bool estimated = !nominal.has_value();
        const double rarity = estimated ? 1.0 : rarityFactor(*nominal, *medianNominal);

        const int maxPrice = roundPrice(basePrice * rarity * tierFactor(group));
        priced.append({group, maxPrice, roundPrice(maxPrice * MinPriceRatio), estimated});
    }
    return priced;
}

std::optional<int> PriceCalculator::groupNominal(const ItemGroup &group) {
    int sum = 0;
    for (const TypeEntry &entry : QList<TypeEntry>{group.base} + group.variants) {
        if (entry.nominal.value_or(0) > 0) {
            sum += *entry.nominal;
        }
    }
    return sum > 0 ? std::optional<int>(sum) : std::nullopt;
}

double PriceCalculator::rarityFactor(int groupNominal, int medianNominal) {
    const double factor = std::sqrt(static_cast<double>(medianNominal) / groupNominal);
    return std::clamp(factor, MinRarity, MaxRarity);
}

double PriceCalculator::tierFactor(const ItemGroup &group) {
    static const QHash<QString, double> factors{
        {"tier1", 0.8},
        {"tier2", 0.9},
        {"tier3", 1.1},
        {"tier4", 1.25},
    };

    double highest = 0.0;
    for (const TypeEntry &entry : QList<TypeEntry>{group.base} + group.variants) {
        for (const QString &tier : entry.tiers) {
            highest = std::max(highest, factors.value(tier.toLower(), 0.0));
        }
    }
    return highest > 0.0 ? highest : 1.0;
}

int PriceCalculator::roundPrice(double price) {
    return std::max(5, static_cast<int>(std::lround(price / 5.0)) * 5);
}