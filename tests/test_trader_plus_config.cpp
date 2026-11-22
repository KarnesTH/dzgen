#include "core/trader_plus_config.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {
    const QByteArray GeneralFile = R"({
    "Version": "",
    "Traders": [
        {"Id": 1, "Name": "TraderPlusSign", "GivenName": "Kevin", "Role": "Weapon Trader"},
        {"Id": 0, "Name": "TraderPlusSign", "GivenName": "Marie", "Role": "Food Trader"},
        {"Id": 2, "Name": "TraderPlusSign", "GivenName": "Bob", "Role": "Tool Trader"}
    ]
})";

    class TestTraderPlusConfig : public QObject {
        Q_OBJECT

    private slots:
        void init();

        void cleanup();

        void readsTradersSortedById() const;

        void failsWithoutGeneralConfig() const;

        void createsMissingFiles() const;

        void keepsExistingCategories() const;

        void skipsBackupWhenDisabled() const;

        void buildsCatalogAndFindsTrader() const;

        void refusesExistingWithoutOverwrite() const;

        void movesCategoryWithOverwrite() const;

        void buildsProducts() const;

        void rendersInTraderPlusOrder() const;

    private:
        void writeFile(const QString &name, const QByteArray &content) const;

        QJsonObject readObject(const QString &name) const;

        TraderPlusConfig load() const;

        std::unique_ptr<QTemporaryDir> m_dir;
    };

    void TestTraderPlusConfig::init() {
        m_dir = std::make_unique<QTemporaryDir>();
        QVERIFY(m_dir->isValid());
        writeFile(TraderPlusConfig::GeneralFileName, GeneralFile);
    }

    void TestTraderPlusConfig::cleanup() {
        m_dir.reset();
    }

    void TestTraderPlusConfig::readsTradersSortedById() const {
        const QList<TraderPlusTrader> traders = load().traders();

        QCOMPARE(traders.size(), 3);
        QCOMPARE(traders.at(0).id, 0);
        QCOMPARE(traders.at(1).name, QString("Kevin"));
        QCOMPARE(traders.at(1).role, QString("Weapon Trader"));
    }

    void TestTraderPlusConfig::failsWithoutGeneralConfig() const {
        QVERIFY(QFile::remove(QDir(m_dir->path()).filePath(TraderPlusConfig::GeneralFileName)));

        QVERIFY(!TraderPlusConfig::load(m_dir->path()).has_value());
    }

    void TestTraderPlusConfig::createsMissingFiles() const {
        const auto written = load().write({{1, "TTC Weapons", {"TTC_KAC,1,-1,1,1500,900"}}}, false);

        QVERIFY(written.has_value());
        const QJsonObject price = readObject(TraderPlusConfig::PriceFileName);
        QCOMPARE(price.value("EnableAutoCalculation").toInt(), 0);
        const QJsonObject category = price.value("TraderCategories").toArray().at(0).toObject();
        QCOMPARE(category.value("CategoryName").toString(), QString("TTC Weapons"));
        QCOMPARE(category.value("Products").toArray().at(0).toString(), QString("TTC_KAC,1,-1,1,1500,900"));

        const QJsonArray ids = readObject(TraderPlusConfig::IdsFileName).value("IDs").toArray();
        QCOMPARE(ids.size(), 3);
        QCOMPARE(ids.at(1).toObject().value("Id").toInt(), 1);
        QCOMPARE(ids.at(1).toObject().value("Categories").toArray(), QJsonArray({"TTC Weapons"}));
        QVERIFY(ids.at(0).toObject().value("CurrenciesAccepted").isArray());
        QVERIFY(!QFile::exists(QDir(m_dir->path()).filePath(QString(TraderPlusConfig::PriceFileName) + ".bak")));
    }

    void TestTraderPlusConfig::keepsExistingCategories() const {
        writeFile(TraderPlusConfig::PriceFileName,
                  R"({"Version": "2.5", "EnableAutoCalculation": 1, "TraderCategories": [
        {"CategoryName": "Ammo", "Products": ["Ammo_9x19,1,-1,-1,20,10"]}]})");
        writeFile(TraderPlusConfig::IdsFileName,
                  R"({"IDs": [{"Id": 0, "Categories": ["Ammo"], "LicencesRequired": ["Gun Licence"]}]})");

        QVERIFY(load().write({{2, "TTC Ammo", {"TTC_Ammo_8mm,1,-1,-1,30,20"}}}, false).has_value());

        const QJsonObject price = readObject(TraderPlusConfig::PriceFileName);
        QCOMPARE(price.value("Version").toString(), QString("2.5"));
        QCOMPARE(price.value("EnableAutoCalculation").toInt(), 1);
        QCOMPARE(price.value("TraderCategories").toArray().size(), 2);
        const QJsonArray ids = readObject(TraderPlusConfig::IdsFileName).value("IDs").toArray();
        QCOMPARE(ids.at(0).toObject().value("LicencesRequired").toArray(), QJsonArray({"Gun Licence"}));
        QCOMPARE(ids.at(2).toObject().value("Categories").toArray(), QJsonArray({"TTC Ammo"}));
        QVERIFY(QFile::exists(QDir(m_dir->path()).filePath(QString(TraderPlusConfig::PriceFileName) + ".bak")));
    }

    void TestTraderPlusConfig::skipsBackupWhenDisabled() const {
        writeFile(TraderPlusConfig::PriceFileName, R"({"TraderCategories": []})");

        QVERIFY(load().write({{2, "TTC Ammo", {"TTC_Ammo_8mm,1,-1,-1,30,20"}}}, false, false).has_value());

        QCOMPARE(readObject(TraderPlusConfig::PriceFileName).value("TraderCategories").toArray().size(), 1);
        QVERIFY(!QFile::exists(QDir(m_dir->path()).filePath(QString(TraderPlusConfig::PriceFileName) + ".bak")));
    }

    void TestTraderPlusConfig::buildsCatalogAndFindsTrader() const {
        writeFile(TraderPlusConfig::PriceFileName, R"({"TraderCategories": [
        {"CategoryName": "Ammo", "Products": ["Ammo_9x19,1,-1,-1,20,10", "Ammo_45ACP,1,-1,-1,40,20"]},
        {"CategoryName": "TTC Ammo", "Products": ["TTC_Ammo_8mm,1,-1,-1,30,20"]}]})");
        writeFile(TraderPlusConfig::IdsFileName,
                  R"({"IDs": [{"Id": 0, "Categories": []}, {"Id": 1, "Categories": ["Ammo"]}]})");
        const TraderPlusConfig config = load();

        const MarketCatalog catalog = config.catalog("TTC");

        QVERIFY(catalog.contains("ammo_9x19"));
        QVERIFY(!catalog.contains("TTC_Ammo_8mm"));
        QCOMPARE(catalog.medianMaxPrice("Ammo"), std::optional<int>(30));
        QCOMPARE(config.traderFor("Ammo"), std::optional<int>(1));
        QVERIFY(!config.traderFor("Ammunition").has_value());
        QCOMPARE(config.categoryCount(), qsizetype(2));
    }

    void TestTraderPlusConfig::refusesExistingWithoutOverwrite() const {
        QVERIFY(load().write({{1, "TTC Weapons", {}}}, false).has_value());

        QVERIFY(!load().write({{1, "ttc weapons", {}}}, false).has_value());
    }

    void TestTraderPlusConfig::movesCategoryWithOverwrite() const {
        QVERIFY(load().write({{1, "TTC Weapons", {"TTC_KAC,1,-1,1,1500,900"}}}, false).has_value());

        QVERIFY(load().write({{2, "TTC Weapons", {"TTC_KAC,1,-1,1,1600,960"}}}, true).has_value());

        const QJsonArray categories = readObject(TraderPlusConfig::PriceFileName).value("TraderCategories").toArray();
        QCOMPARE(categories.size(), 1);
        QCOMPARE(categories.at(0).toObject().value("Products").toArray().at(0).toString(),
                 QString("TTC_KAC,1,-1,1,1600,960"));
        const QJsonArray ids = readObject(TraderPlusConfig::IdsFileName).value("IDs").toArray();
        QVERIFY(ids.at(1).toObject().value("Categories").toArray().isEmpty());
        QCOMPARE(ids.at(2).toObject().value("Categories").toArray(), QJsonArray({"TTC Weapons"}));
    }

    void TestTraderPlusConfig::buildsProducts() const {
        ItemCategory category{"Ammo", "Ammo", {}};
        TypeEntry base{"TTC_Ammo_8mm", {}, {}, {}, false};
        const QList<PricedGroup> groups{{{base, {}}, 30, 20, false}};

        QCOMPARE(TraderPlusConfig::products(category, groups), QStringList({"TTC_Ammo_8mm,1,-1,-1,30,20"}));
        QCOMPARE(TraderPlusConfig::tradeQuantityOf("Magazines"), 0);
        QCOMPARE(TraderPlusConfig::tradeQuantityOf("Weapons"), 1);
    }

    void TestTraderPlusConfig::rendersInTraderPlusOrder() const {
        const QJsonObject object{{"TraderCategories", QJsonArray()}, {"Version", ""}, {"Zeta", 1}, {"Alpha", 0.5}};

        QCOMPARE(TraderPlusConfig::render(object),
                 QString(
                     "{\n    \"Version\": \"\",\n    \"TraderCategories\": [],\n    \"Alpha\": 0.5,\n    \"Zeta\": 1\n}"
                 ));
    }

    void TestTraderPlusConfig::writeFile(const QString &name, const QByteArray &content) const {
        QFile file(QDir(m_dir->path()).filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    QJsonObject TestTraderPlusConfig::readObject(const QString &name) const {
        QFile file(QDir(m_dir->path()).filePath(name));
        return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
    }

    TraderPlusConfig TestTraderPlusConfig::load() const {
        auto config = TraderPlusConfig::load(m_dir->path());
        if (!config) {
            qFatal("%s", qPrintable(config.error()));
        }
        return *config;
    }
}

QTEST_APPLESS_MAIN(TestTraderPlusConfig)

#include "test_trader_plus_config.moc"
