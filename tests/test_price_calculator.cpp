#include "core/price_calculator.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

namespace {
class TestPriceCalculator : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void sumsGroupNominal() const;
    void limitsRarityFactor() const;
    void usesHighestTier() const;
    void roundsPrices() const;
    void pricesCategory() const;
    void usesDefaultPriceWithoutTemplate() const;
    void usesFallbackWithoutMarket() const;

private:
    std::optional<MarketCatalog> m_catalog;
};

TypeEntry entry(const QString &name, std::optional<int> nominal, const QStringList &tiers = {}) {
    return {name, "weapons", nominal, tiers};
}

ItemGroup single(const TypeEntry &entry) {
    return {entry, {}};
}
}

void TestPriceCalculator::initTestCase() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    QFile rifles(dir.filePath("Assault_Rifles.json"));
    QVERIFY(rifles.open(QIODevice::WriteOnly));
    rifles.write(R"({"Items": [
        {"ClassName": "a", "MaxPriceThreshold": 4000},
        {"ClassName": "b", "MaxPriceThreshold": 6000},
        {"ClassName": "c", "MaxPriceThreshold": 5000}
    ]})");
    rifles.close();

    QFile pistols(dir.filePath("Pistols.json"));
    QVERIFY(pistols.open(QIODevice::WriteOnly));
    pistols.write(R"({"Items": [{"ClassName": "d", "MaxPriceThreshold": 1000}]})");
    pistols.close();

    const auto catalog = MarketCatalog::load(dir.path());
    QVERIFY(catalog.has_value());
    m_catalog = catalog.value();
}

void TestPriceCalculator::sumsGroupNominal() const {
    const ItemGroup group{entry("TTCSR25", 6), {entry("TTCSR25_Desert", 4), entry("TTCSR25_Snow", 0),
                                                entry("TTCSR25_OD", std::nullopt)}};

    QCOMPARE(PriceCalculator::groupNominal(group), std::optional<int>(10));
    QVERIFY(!PriceCalculator::groupNominal(single(entry("TTC_AKMod", std::nullopt))).has_value());
    QVERIFY(!PriceCalculator::groupNominal(single(entry("MMG_tt_vest_admin", 0))).has_value());
}

void TestPriceCalculator::limitsRarityFactor() const {
    QCOMPARE(PriceCalculator::rarityFactor(16, 4), 0.5);
    QCOMPARE(PriceCalculator::rarityFactor(1, 100), 4.0);
    QCOMPARE(PriceCalculator::rarityFactor(100, 1), 0.25);
}

void TestPriceCalculator::usesHighestTier() const {
    const ItemGroup group{entry("A", 5, {"Tier2"}), {entry("B", 5, {"Tier3", "Tier4"})}};

    QCOMPARE(PriceCalculator::tierFactor(group), 1.25);
    QCOMPARE(PriceCalculator::tierFactor(single(entry("C", 5))), 1.0);
    QCOMPARE(PriceCalculator::tierFactor(single(entry("D", 5, {"Tier1"}))), 0.8);
}

void TestPriceCalculator::roundsPrices() const {
    QCOMPARE(PriceCalculator::roundPrice(1234.0), 1235);
    QCOMPARE(PriceCalculator::roundPrice(1232.4), 1230);
    QCOMPARE(PriceCalculator::roundPrice(1.0), 5);
}

void TestPriceCalculator::pricesCategory() const {
    const ItemCategory category{"Weapons", "Assault_Rifles", {}};
    const QList<ItemGroup> groups{
        single(entry("Rare", 4, {"Tier3"})),
        single(entry("Common", 16)),
        single(entry("Unknown", std::nullopt, {"Tier4"})),
    };

    const QList<PricedGroup> priced = PriceCalculator(*m_catalog).price(category, groups);

    QCOMPARE(priced.size(), 3);
    QCOMPARE(priced.at(0).maxPrice, 8695);
    QCOMPARE(priced.at(0).minPrice, 5215);
    QVERIFY(!priced.at(0).estimated);
    QCOMPARE(priced.at(1).maxPrice, 3955);
    QCOMPARE(priced.at(1).minPrice, 2375);
    QCOMPARE(priced.at(2).maxPrice, 6250);
    QCOMPARE(priced.at(2).minPrice, 3750);
    QVERIFY(priced.at(2).estimated);
}

void TestPriceCalculator::usesDefaultPriceWithoutTemplate() const {
    const ItemCategory category{"Other", "", {}};

    const QList<PricedGroup> priced = PriceCalculator(*m_catalog).price(category, {single(entry("Thing", 5))});

    QCOMPARE(priced.first().maxPrice, 3000);
    QCOMPARE(priced.first().minPrice, 1800);
}

void TestPriceCalculator::usesFallbackWithoutMarket() const {
    QTemporaryDir dir;
    const auto empty = MarketCatalog::load(dir.path());
    QVERIFY(empty.has_value());

    const QList<PricedGroup> priced = PriceCalculator(*empty).price({"Weapons", "Assault_Rifles", {}},
                                                                    {single(entry("Thing", 5))});

    QCOMPARE(priced.first().maxPrice, 1000);
}

QTEST_APPLESS_MAIN(TestPriceCalculator)
#include "test_price_calculator.moc"