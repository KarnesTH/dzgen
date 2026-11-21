#include "core/market_catalog.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {
class TestMarketCatalog : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void collectsClassNamesAndVariants() const;
    void readsFileWithByteOrderMark() const;
    void ignoresOtherFiles() const;
    void storesMedianPrices() const;
    void calculatesMedian() const;
    void skipsIgnoredPrefix() const;
    void failsOnInvalidJson() const;
    void failsOnMissingFolder() const;

private:
    void writeFile(const QString &name, const QByteArray &content) const;

    std::unique_ptr<QTemporaryDir> m_dir;
};
}

void TestMarketCatalog::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
}

void TestMarketCatalog::cleanup() {
    m_dir.reset();
}

void TestMarketCatalog::collectsClassNamesAndVariants() const {
    writeFile("Assault_Rifles.json", R"({
    "m_Version": 12,
    "DisplayName": "#STR_EXPANSION_MARKET_CATEGORY_ASSAULT_RIFLES",
    "Icon": "Deliver",
    "Color": "FBFCFEFF",
    "IsExchange": 0,
    "InitStockPercent": 75.0,
    "Items": [
        {
            "ClassName": "akm",
            "MaxPriceThreshold": 11190,
            "MinPriceThreshold": 6715,
            "SellPricePercent": -1.0,
            "MaxStockThreshold": 100,
            "MinStockThreshold": 1,
            "QuantityPercent": -1,
            "SpawnAttachments": [
                "ak_woodbttstck",
                "mag_akm_30rnd"
            ],
            "Variants": [
                "akm_gold"
            ]
        }
    ]
})");
    writeFile("Pistols.json", R"({"Items": [{"ClassName": "Glock19", "Variants": []}]})");

    const auto catalog = MarketCatalog::load(m_dir->path());

    QVERIFY2(catalog.has_value(), qPrintable(catalog ? QString() : catalog.error()));
    QCOMPARE(catalog->size(), 3);
    QVERIFY(catalog->contains("AKM"));
    QVERIFY(catalog->contains("AKM_Gold"));
    QVERIFY(catalog->contains("glock19"));
    QVERIFY(!catalog->contains("ak_woodbttstck"));
}

void TestMarketCatalog::readsFileWithByteOrderMark() const {
    writeFile("Ammo.json", "\xEF\xBB\xBF{\"Items\": [{\"ClassName\": \"ammo_9x19\"}]}");

    const auto catalog = MarketCatalog::load(m_dir->path());

    QVERIFY(catalog.has_value());
    QVERIFY(catalog->contains("Ammo_9x19"));
}

void TestMarketCatalog::ignoresOtherFiles() const {
    writeFile("readme.txt", "no json");
    writeFile("Ammo.json", R"({"Items": [{"ClassName": "ammo_9x19"}]})");

    const auto catalog = MarketCatalog::load(m_dir->path());

    QVERIFY(catalog.has_value());
    QCOMPARE(catalog->size(), 1);
}

void TestMarketCatalog::storesMedianPrices() const {
    writeFile("Pistols.json", R"({"Items": [
        {"ClassName": "a", "MaxPriceThreshold": 1040},
        {"ClassName": "b", "MaxPriceThreshold": 625},
        {"ClassName": "c", "MaxPriceThreshold": 2000}
    ]})");
    writeFile("Ammo.json", R"({"Items": [{"ClassName": "d", "MaxPriceThreshold": 165}]})");
    writeFile("Empty.json", R"({"Items": []})");

    const auto catalog = MarketCatalog::load(m_dir->path());

    QVERIFY(catalog.has_value());
    QCOMPARE(catalog->medianMaxPrice("Pistols"), std::optional<int>(1040));
    QCOMPARE(catalog->medianMaxPrice("Ammo"), std::optional<int>(165));
    QVERIFY(!catalog->medianMaxPrice("Empty").has_value());
    QVERIFY(!catalog->medianMaxPrice("Missing").has_value());
    QCOMPARE(catalog->defaultMaxPrice(), std::optional<int>(602));
}

void TestMarketCatalog::calculatesMedian() const {
    QCOMPARE(MarketCatalog::median({5, 1, 3}), std::optional<int>(3));
    QCOMPARE(MarketCatalog::median({4, 1, 3, 2}), std::optional<int>(2));
    QVERIFY(!MarketCatalog::median({}).has_value());
}

void TestMarketCatalog::skipsIgnoredPrefix() const {
    writeFile("Assault_Rifles.json", R"({"Items": [{"ClassName": "akm", "MaxPriceThreshold": 4000}]})");
    writeFile("TTC_Weapons.json", R"({"Items": [{"ClassName": "ttc_kac", "MaxPriceThreshold": 9000}]})");
    writeFile("TTCX_Weapons.json", R"({"Items": [{"ClassName": "ttcx_gun", "MaxPriceThreshold": 100}]})");

    const auto catalog = MarketCatalog::load(m_dir->path(), "ttc");

    QVERIFY(catalog.has_value());
    QVERIFY(catalog->contains("akm"));
    QVERIFY(!catalog->contains("TTC_KAC"));
    QVERIFY(catalog->contains("ttcx_gun"));
    QVERIFY(!catalog->medianMaxPrice("TTC_Weapons").has_value());
}

void TestMarketCatalog::failsOnInvalidJson() const {
    writeFile("Broken.json", R"({"Items": [{"ClassName": "akm",}]})");

    QVERIFY(!MarketCatalog::load(m_dir->path()).has_value());
}

void TestMarketCatalog::failsOnMissingFolder() const {
    QVERIFY(!MarketCatalog::load(m_dir->filePath("Market")).has_value());
}

void TestMarketCatalog::writeFile(const QString &name, const QByteArray &content) const {
    QFile file(m_dir->filePath(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

QTEST_APPLESS_MAIN(TestMarketCatalog)
#include "test_market_catalog.moc"