#include "core/trader_config.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {
    const QByteArray MainFile = "// Only Singleline Comments work.\r\n"
            "<CurrencyName> #tm_ruble\r\n"
            "\t<Currency> MoneyRuble1, 1\r\n"
            "\r\n"
            "//Marker 0\r\n"
            "<Trader> Weapon Supplies\t\t// first trader\r\n"
            "\t<Category> Ammunition\r\n"
            "\t\tAmmo_9x19,\t\t1,\t\t2,\t\t-1\r\n"
            "\t\tAmmo_762x39,\t1,\t\t6,\t\t3\t// comment\r\n"
            "\t\t//Ammo_Old,\t1,\t\t100,\t\t50\r\n"
            "\t<Category> Magazines\r\n"
            "\t\tMag_AKM_30Rnd,\tM,\t\t40,\t\t20\r\n"
            "\r\n"
            "//Marker 1\r\n"
            "<Trader> Clothing Trader\r\n"
            "\t<Category> Glasses\r\n"
            "\t\tSportGlasses_Black,\t*,\t\t10,\t\t5\r\n"
            "\r\n"
            "<OpenFile> TraderConfig_Vehicles.txt\t// Links to another File;\r\n";

    const QByteArray VehicleFile = "<Trader> Vehicles Trader\r\n"
            "\t<Category> Vehicles\r\n"
            "\t\tOffroadHatchback,\tVNK,\t14000,\t8000\r\n"
            "\r\n"
            "<FileEnd>\r\n"
            "<Trader> Ignored Trader\r\n";

    class TestTraderConfig : public QObject {
        Q_OBJECT

    private slots:
        void init();

        void cleanup();

        void readsTradersAcrossLinkedFiles() const;

        void readsItemsAndPrices() const;

        void buildsCatalogWithDefaultNames() const;

        void skipsOwnPrefixInCatalog() const;

        void findsTraderByDefaultNames() const;

        void insertsBehindLastCategory() const;

        void insertsIntoLinkedFile() const;

        void skipsBackupWhenDisabled() const;

        void refusesExistingWithoutOverwrite() const;

        void replacesExistingWithOverwrite() const;

        void buildsItemLines() const;

    private:
        void writeFile(const QString &name, const QByteArray &content) const;

        QByteArray readFile(const QString &name) const;

        TraderConfig load() const;

        std::unique_ptr<QTemporaryDir> m_dir;
    };

    void TestTraderConfig::init() {
        m_dir = std::make_unique<QTemporaryDir>();
        QVERIFY(m_dir->isValid());
        writeFile("TraderConfig.txt", MainFile);
        writeFile("TraderConfig_Vehicles.txt", VehicleFile);
    }

    void TestTraderConfig::cleanup() {
        m_dir.reset();
    }

    void TestTraderConfig::readsTradersAcrossLinkedFiles() const {
        const QList<TraderModTrader> traders = load().traders();

        QCOMPARE(traders.size(), 3);
        QCOMPARE(traders.at(0).name, QString("Weapon Supplies"));
        QCOMPARE(traders.at(1).name, QString("Clothing Trader"));
        QCOMPARE(traders.at(2).name, QString("Vehicles Trader"));
        QCOMPARE(traders.at(2).file, qsizetype(1));
    }

    void TestTraderConfig::readsItemsAndPrices() const {
        const TraderModCategory ammo = load().traders().at(0).categories.at(0);

        QCOMPARE(ammo.name, QString("Ammunition"));
        QCOMPARE(ammo.classNames, QStringList({"Ammo_9x19", "Ammo_762x39"}));
        QCOMPARE(ammo.buyPrices, QList<int>({2, 6}));
        QCOMPARE(ammo.lastLine, qsizetype(8));
    }

    void TestTraderConfig::buildsCatalogWithDefaultNames() const {
        const MarketCatalog catalog = load().catalog("TTC");

        QVERIFY(catalog.contains("ammo_9x19"));
        QVERIFY(catalog.contains("OffroadHatchback"));
        QVERIFY(!catalog.contains("Ammo_Old"));
        QCOMPARE(catalog.medianMaxPrice("Ammo"), std::optional<int>(4));
        QCOMPARE(catalog.medianMaxPrice("Magazines"), std::optional<int>(40));
        QCOMPARE(catalog.medianMaxPrice("Eyewear"), std::optional<int>(10));
    }

    void TestTraderConfig::skipsOwnPrefixInCatalog() const {
        TraderConfig config = load();
        QVERIFY(config.write({{0, "TTC Ammo", {"TTC_Ammo_8mm,\t\t1,\t\t10,\t\t5"}}}, false).has_value());

        const MarketCatalog catalog = load().catalog("TTC");

        QVERIFY(!catalog.contains("TTC_Ammo_8mm"));
        QVERIFY(load().catalog("Other").contains("TTC_Ammo_8mm"));
    }

    void TestTraderConfig::findsTraderByDefaultNames() const {
        const TraderConfig config = load();

        QCOMPARE(config.traderFor("Ammo"), std::optional<qsizetype>(0));
        QCOMPARE(config.traderFor("Eyewear"), std::optional<qsizetype>(1));
        QCOMPARE(config.traderFor("Cars"), std::optional<qsizetype>(2));
        QVERIFY(!config.traderFor("Tents").has_value());
        QVERIFY(!config.traderFor("").has_value());
    }

    void TestTraderConfig::insertsBehindLastCategory() const {
        const auto written = load().write({{0, "TTC Ammo", {"TTC_Ammo_8mm,\t\t1,\t\t10,\t\t5"}}}, false);

        QVERIFY(written.has_value());
        QCOMPARE(written->size(), 1);
        const QByteArray content = readFile("TraderConfig.txt");
        QVERIFY(content.contains(
            "\t\tMag_AKM_30Rnd,\tM,\t\t40,\t\t20\r\n\r\n\t<Category> TTC Ammo\r\n\t\tTTC_Ammo_8mm,\t\t1,\t\t10,\t\t5\r\n\r\n//Marker 1\r\n"
        ));
        QCOMPARE(readFile("TraderConfig.txt.bak"), MainFile);
    }

    void TestTraderConfig::skipsBackupWhenDisabled() const {
        QVERIFY(load().write({{0, "TTC Ammo", {"TTC_Ammo_8mm,\t\t1,\t\t10,\t\t5"}}}, false, false).has_value());

        QVERIFY(readFile("TraderConfig.txt").contains("<Category> TTC Ammo"));
        QVERIFY(!QFile::exists(QDir(m_dir->path()).filePath("TraderConfig.txt.bak")));
    }

    void TestTraderConfig::insertsIntoLinkedFile() const {
        QVERIFY(load().write({{2, "TTC Cars", {"TTC_Car,\t\tVNK,\t\t100,\t\t60"}}}, false).has_value());

        QCOMPARE(readFile("TraderConfig.txt"), MainFile);
        QVERIFY(readFile("TraderConfig_Vehicles.txt").contains(
            "8000\r\n\r\n\t<Category> TTC Cars\r\n\t\tTTC_Car,\t\tVNK,\t\t100,\t\t60\r\n\r\n<FileEnd>"));
    }

    void TestTraderConfig::refusesExistingWithoutOverwrite() const {
        QVERIFY(!load().write({{0, "ammunition", {}}}, false).has_value());
        QCOMPARE(readFile("TraderConfig.txt"), MainFile);
    }

    void TestTraderConfig::replacesExistingWithOverwrite() const {
        QVERIFY(load().write({{0, "TTC Ammo", {"TTC_Ammo_8mm,\t\t1,\t\t10,\t\t5"}}}, false).has_value());
        const QByteArray first = readFile("TraderConfig.txt");

        QVERIFY(load().write({{0, "TTC Ammo", {"TTC_Ammo_8mm,\t\t1,\t\t10,\t\t5"}}}, true).has_value());

        QCOMPARE(readFile("TraderConfig.txt"), first);
    }

    void TestTraderConfig::buildsItemLines() const {
        ItemCategory category{"Magazines", "Magazines", {}};
        TypeEntry base{"Mag_TTC_30Rnd", {}, {}, {}, false};
        TypeEntry variant{"Mag_TTC_30Rnd_Black", {}, {}, {}, false};
        const QList<PricedGroup> groups{{{base, {variant}}, 100, 60, false}};

        QCOMPARE(TraderConfig::itemLines(category, groups),
                 QStringList({"Mag_TTC_30Rnd,\t\tM,\t\t100,\t\t60", "Mag_TTC_30Rnd_Black,\t\tM,\t\t100,\t\t60"}));
        QCOMPARE(TraderConfig::quantityOf("Weapons"), QString("W"));
        QCOMPARE(TraderConfig::quantityOf("Ammo"), QString("1"));
        QCOMPARE(TraderConfig::quantityOf("Cars"), QString("VNK"));
        QCOMPARE(TraderConfig::quantityOf("Vests"), QString("*"));
    }

    void TestTraderConfig::writeFile(const QString &name, const QByteArray &content) const {
        QFile file(QDir(m_dir->path()).filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    QByteArray TestTraderConfig::readFile(const QString &name) const {
        QFile file(QDir(m_dir->path()).filePath(name));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    TraderConfig TestTraderConfig::load() const {
        auto config = TraderConfig::load(m_dir->path());
        if (!config) {
            qFatal("%s", qPrintable(config.error()));
        }
        return *config;
    }
}

QTEST_APPLESS_MAIN(TestTraderConfig)

#include "test_trader_config.moc"
