#include "core/expansion_market_writer.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {
class TestExpansionMarketWriter : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void rendersExpansionLayout() const;
    void rendersEmptyCategory() const;
    void appendsToCategories() const;
    void fillsEmptyCategories() const;
    void keepsWindowsLineEndings() const;
    void rejectsTextWithoutCategories() const;
    void writesCategoryFile() const;
    void refusesToOverwrite() const;
    void assignsToTradersWithTemplateMode() const;
    void skipsExistingAndTemplatelessCategories() const;

private:
    void writeFile(const QString &relativePath, const QByteArray &content) const;
    QByteArray readFile(const QString &relativePath) const;

    std::unique_ptr<QTemporaryDir> m_dir;
};

PricedGroup priced(const QString &base, const QStringList &variants, int maxPrice, int minPrice) {
    ItemGroup group{{base, {}, {}, {}}, {}};
    for (const QString &variant : variants) {
        group.variants.append({variant, {}, {}, {}});
    }
    return {group, maxPrice, minPrice, false};
}

const QByteArray TraderFile = R"({
    "m_Version": 13,
    "DisplayName": "#STR_EXPANSION_MARKET_TRADER_WEAPONS",
    "TraderIcon": "Shotgun",
    "Currencies": [
        "expansionbanknotehryvnia"
    ],
    "Categories": [
        "Assault_Rifles",
        "Magazines:3"
    ],
    "Items": {
        "tlrlight": 3
    }
})";
}

void TestExpansionMarketWriter::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
    QVERIFY(QDir(m_dir->path()).mkpath("ExpansionMod/Market"));
    QVERIFY(QDir(m_dir->path()).mkpath("ExpansionMod/Traders"));
}

void TestExpansionMarketWriter::cleanup() {
    m_dir.reset();
}

void TestExpansionMarketWriter::rendersExpansionLayout() const {
    const QString text = ExpansionMarketWriter::render(
        "TTC Weapons", {priced("TTCSR25", {"TTCSR25_Desert", "TTCSR25_Snow"}, 2320, 1390), priced("TTC_KAC", {}, 4645, 2785)});

    QCOMPARE(text, QString(R"({
    "m_Version": 12,
    "DisplayName": "TTC Weapons",
    "Icon": "Deliver",
    "Color": "FBFCFEFF",
    "IsExchange": 0,
    "InitStockPercent": 75.0,
    "Items": [
        {
            "ClassName": "ttcsr25",
            "MaxPriceThreshold": 2320,
            "MinPriceThreshold": 1390,
            "SellPricePercent": -1.0,
            "MaxStockThreshold": 100,
            "MinStockThreshold": 1,
            "QuantityPercent": -1,
            "SpawnAttachments": [],
            "Variants": [
                "ttcsr25_desert",
                "ttcsr25_snow"
            ]
        },
        {
            "ClassName": "ttc_kac",
            "MaxPriceThreshold": 4645,
            "MinPriceThreshold": 2785,
            "SellPricePercent": -1.0,
            "MaxStockThreshold": 100,
            "MinStockThreshold": 1,
            "QuantityPercent": -1,
            "SpawnAttachments": [],
            "Variants": []
        }
    ]
})"));
    QJsonParseError error;
    QJsonDocument::fromJson(text.toUtf8(), &error);
    QCOMPARE(error.error, QJsonParseError::NoError);
}

void TestExpansionMarketWriter::rendersEmptyCategory() const {
    const QString text = ExpansionMarketWriter::render("Empty", {});

    QVERIFY(text.contains("\"Items\": []\n}"));
}

void TestExpansionMarketWriter::appendsToCategories() const {
    const auto updated = ExpansionMarketWriter::appendCategories(QString::fromUtf8(TraderFile),
                                                                 {"TTC_Weapons", "TTC_Magazines:3"});

    QVERIFY(updated.has_value());
    QVERIFY(updated->contains("        \"Magazines:3\",\n        \"TTC_Weapons\",\n        \"TTC_Magazines:3\"\n    ],"));
    QVERIFY(updated->contains("\"Items\": {\n        \"tlrlight\": 3\n    }"));
}

void TestExpansionMarketWriter::fillsEmptyCategories() const {
    const auto updated = ExpansionMarketWriter::appendCategories("{\n    \"Categories\": [],\n    \"Items\": {}\n}",
                                                                 {"TTC_Weapons"});

    QVERIFY(updated.has_value());
    QCOMPARE(*updated, QString("{\n    \"Categories\": [\n        \"TTC_Weapons\"\n    ],\n    \"Items\": {}\n}"));
}

void TestExpansionMarketWriter::keepsWindowsLineEndings() const {
    const auto updated = ExpansionMarketWriter::appendCategories(
        "{\r\n    \"Categories\": [\r\n        \"Assault_Rifles\"\r\n    ]\r\n}", {"TTC_Weapons"});

    QVERIFY(updated.has_value());
    QCOMPARE(*updated,
             QString("{\r\n    \"Categories\": [\r\n        \"Assault_Rifles\",\r\n        \"TTC_Weapons\"\r\n    ]\r\n}"));
}

void TestExpansionMarketWriter::rejectsTextWithoutCategories() const {
    QVERIFY(!ExpansionMarketWriter::appendCategories("{\"Items\": {}}", {"TTC_Weapons"}).has_value());
}

void TestExpansionMarketWriter::writesCategoryFile() const {
    const ExpansionMarketWriter writer(m_dir->path(), "TTC");

    const auto path = writer.writeCategory({"Ammo_Boxes", "Ammo_Boxes", {}}, {priced("TTC_AmmoBox_8mm_20Rnd", {}, 300, 180)},
                                           false);

    QVERIFY2(path.has_value(), qPrintable(path ? QString() : path.error()));
    QCOMPARE(*path, m_dir->filePath("ExpansionMod/Market/TTC_Ammo_Boxes.json"));
    const QByteArray content = readFile("ExpansionMod/Market/TTC_Ammo_Boxes.json");
    QVERIFY(content.contains("\"DisplayName\": \"TTC Ammo Boxes\""));
    QVERIFY(content.contains("\"ClassName\": \"ttc_ammobox_8mm_20rnd\""));
    QVERIFY(!content.endsWith('\n'));
}

void TestExpansionMarketWriter::refusesToOverwrite() const {
    writeFile("ExpansionMod/Market/TTC_Weapons.json", "keep");
    const ExpansionMarketWriter writer(m_dir->path(), "TTC");

    QVERIFY(!writer.writeCategory({"Weapons", "Assault_Rifles", {}}, {}, false).has_value());
    QCOMPARE(readFile("ExpansionMod/Market/TTC_Weapons.json"), QByteArray("keep"));
    QVERIFY(writer.writeCategory({"Weapons", "Assault_Rifles", {}}, {}, true).has_value());
    QVERIFY(readFile("ExpansionMod/Market/TTC_Weapons.json").startsWith("{"));
}

void TestExpansionMarketWriter::assignsToTradersWithTemplateMode() const {
    writeFile("ExpansionMod/Traders/Weapons.json", TraderFile);
    writeFile("ExpansionMod/Traders/Clothing.json", "{\n    \"Categories\": [\n        \"Vests\"\n    ]\n}");
    const ExpansionMarketWriter writer(m_dir->path(), "TTC");

    const auto assignments = writer.assignToTraders(
        {{"Magazines", "Magazines", {}}, {"Weapons", "Assault_Rifles", {}}});

    QVERIFY2(assignments.has_value(), qPrintable(assignments ? QString() : assignments.error()));
    QCOMPARE(assignments->size(), 1);
    QCOMPARE(assignments->first().trader, QString("Weapons"));
    QCOMPARE(assignments->first().categories, QStringList({"TTC_Magazines:3", "TTC_Weapons"}));
    QVERIFY(readFile("ExpansionMod/Traders/Weapons.json").contains("\"TTC_Magazines:3\",\n        \"TTC_Weapons\"\n"));
    QCOMPARE(readFile("ExpansionMod/Traders/Clothing.json"), QByteArray("{\n    \"Categories\": [\n        \"Vests\"\n    ]\n}"));
}

void TestExpansionMarketWriter::skipsExistingAndTemplatelessCategories() const {
    writeFile("ExpansionMod/Traders/Weapons.json", TraderFile);
    const ExpansionMarketWriter writer(m_dir->path(), "TTC");
    QVERIFY(writer.assignToTraders({{"Weapons", "Assault_Rifles", {}}}).has_value());
    const QByteArray once = readFile("ExpansionMod/Traders/Weapons.json");

    const auto again = writer.assignToTraders({{"Weapons", "Assault_Rifles", {}}, {"Other", "", {}}});

    QVERIFY(again.has_value());
    QVERIFY(again->isEmpty());
    QCOMPARE(readFile("ExpansionMod/Traders/Weapons.json"), once);
}

void TestExpansionMarketWriter::writeFile(const QString &relativePath, const QByteArray &content) const {
    QFile file(m_dir->filePath(relativePath));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

QByteArray TestExpansionMarketWriter::readFile(const QString &relativePath) const {
    QFile file(m_dir->filePath(relativePath));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

QTEST_APPLESS_MAIN(TestExpansionMarketWriter)
#include "test_expansion_market_writer.moc"