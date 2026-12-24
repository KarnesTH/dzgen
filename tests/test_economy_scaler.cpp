#include "core/economy_scaler.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {
    const QString Mission = "mpmissions/dayzOffline.chernarusplus/";
    const QString Vanilla = Mission + "db/types.xml";
    const QString Mod = Mission + "ce_test/types.xml";
    const QString Market = "profiles/ExpansionMod/Market/Assault_Rifles.json";
    const QString Trader = "profiles/Trader/TraderConfig.txt";
    const QString TraderPlus = "profiles/TraderPlus/TraderPlusConfig/TraderPlusPriceConfig.json";

    const QByteArray VanillaTypes = "<types>\r\n"
            "  <!-- <type name=\"Old\"><nominal>9</nominal></type> -->\r\n"
            "  <type name=\"AKM\">\r\n    <nominal>10</nominal>\r\n    <lifetime>7200</lifetime>\r\n    <min>4</min>\r\n"
            "    <category name=\"weapons\"/>\r\n  </type>\r\n"
            "  <type name=\"Admin\"><nominal>0</nominal><min>0</min></type>\r\n</types>\r\n";
    const QByteArray ModTypes = R"(<types><type name="TTC_KAC"><nominal>1</nominal><min>1</min></type></types>)";
    const QByteArray MarketFile = R"({"m_Version": 12, "Items": [
    {"ClassName": "akm", "MaxPriceThreshold": 1000, "MinPriceThreshold": 600, "Variants": []},
    {"ClassName": "base", "MaxPriceThreshold": 3, "MinPriceThreshold": -1, "Variants": ["ttc_kac"]},
    {"ClassName": "hatchback", "MaxPriceThreshold": 9000, "MinPriceThreshold": 5000, "Variants": []}
]})";
    const QByteArray TraderFile = "<Trader> Guns\n\t<Category> Rifles // AKM, 1, 2, 3\n"
            "\t\tAKM,\t\tW,\t\t1000,\t\t600 // note\n\t\tAdmin,\t\t*,\t\t50,\t\t-1\n<FileEnd>\n";
    const QByteArray TraderPlusFile =
            R"({"TraderCategories": [{"CategoryName": "Rifles", "Products": ["AKM,1,-1,1,1000,600", "Admin,1,-1,1,50,20"]}]})";

    class TestEconomyScaler : public QObject {
        Q_OBJECT

    private slots:
        void init();

        void cleanup();

        void parsesFactor_data() const;

        void parsesFactor() const;

        void scalesLootAndPrices() const;

        void calculatesFromOriginal() const;

        void restoresOriginals() const;

        void keepsChangesSinceLastRun() const;

        void readsAbortedRun() const;

        void scalesSelectedSources() const;

        void readsOlderBackup() const;

        void selectsSources_data() const;

        void selectsSources() const;

        void rejectsDamagedBackup() const;

    private:
        void write(const QString &path, const QByteArray &content) const;

        QByteArray read(const QString &path) const;

        void scale(double factor, const QStringList &sources = {"db", "ce_test"}) const;

        QStringList backups() const;

        std::unique_ptr<QTemporaryDir> m_dir;
    };
}

void TestEconomyScaler::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
    write("serverDZ.cfg", "template = \"dayzOffline.chernarusplus\";\n");
    write(Mission + "cfgeconomycore.xml",
          R"(<economycore><ce folder="ce_test"><file name="types.xml" type="types" /></ce></economycore>)");
    write(Vanilla, VanillaTypes);
    write(Mod, ModTypes);
    write(Market, MarketFile);
    write(Trader, TraderFile);
    write(TraderPlus, TraderPlusFile);
    write("profiles/TraderPlus/TraderPlusConfig/TraderPlusGeneralConfig.json", "{}");
}

void TestEconomyScaler::cleanup() {
    m_dir.reset();
}

void TestEconomyScaler::parsesFactor_data() const {
    QTest::addColumn<QString>("input");
    QTest::addColumn<double>("expected");
    QTest::newRow("suffix") << "5x" << 5.0;
    QTest::newRow("plain") << "3" << 3.0;
    QTest::newRow("comma") << "0,5X" << 0.5;
    QTest::newRow("zero") << "0x" << 0.0;
    QTest::newRow("too large") << "101x" << 0.0;
    QTest::newRow("negative") << "-2x" << 0.0;
    QTest::newRow("text") << "x" << 0.0;
}

void TestEconomyScaler::parsesFactor() const {
    QFETCH(const QString, input);
    QFETCH(const double, expected);
    QCOMPARE(EconomyScaler::parseFactor(input).value_or(0.0), expected);
}

void TestEconomyScaler::scalesLootAndPrices() const {
    scale(5);
    QByteArray types = VanillaTypes;
    types.replace("<nominal>10<", "<nominal>50<").replace("<min>4<", "<min>20<");
    QCOMPARE(read(Vanilla), types);
    QByteArray market = MarketFile;
    market.replace("1000", "445").replace("600", "270").replace("\": 3,", "\": 1,");
    QCOMPARE(read(Market), market);
    QByteArray trader = TraderFile;
    trader.replace("1000", "445").replace("600", "270");
    QCOMPARE(read(Trader), trader);
    QByteArray traderPlus = TraderPlusFile;
    traderPlus.replace("1000", "445").replace("600", "270");
    QCOMPARE(read(TraderPlus), traderPlus);
}

void TestEconomyScaler::calculatesFromOriginal() const {
    scale(5);
    const QByteArray types = read(Vanilla);
    const QByteArray market = read(Market);
    scale(5);
    QCOMPARE(read(Vanilla), types);
    QCOMPARE(read(Market), market);
    scale(0.1);
    QVERIFY(read(Mod).contains("<nominal>1</nominal>"));
    scale(5);
    QCOMPARE(read(Vanilla), types);
    QCOMPARE(read(Market), market);
    QCOMPARE(backups(), QStringList{EconomyScaler::BackupFileName});
}

void TestEconomyScaler::restoresOriginals() const {
    for (const double factor: {5.0, 0.3, 7.5, 100.0, 1.0}) {
        scale(factor);
    }
    QCOMPARE(read(Vanilla), VanillaTypes);
    QCOMPARE(read(Mod), ModTypes);
    QCOMPARE(read(Market), MarketFile);
    QCOMPARE(read(Trader), TraderFile);
    QCOMPARE(read(TraderPlus), TraderPlusFile);
    QCOMPARE(backups(), QStringList());
}

void TestEconomyScaler::keepsChangesSinceLastRun() const {
    scale(4);
    write(Mod, R"(<types><type name="TTC_KAC"><nominal>7</nominal><min>2</min></type></types>)");
    write(Market, read(Market).replace("\": 500,", "\": 800,"));
    scale(4);
    QVERIFY(read(Mod).contains("<nominal>28</nominal><min>8</min>"));
    QVERIFY(read(Market).contains("\": 800,"));
    scale(1);
    QVERIFY(read(Mod).contains("<nominal>7</nominal><min>2</min>"));
    QVERIFY(read(Market).contains("\": 1600,"));
}

void TestEconomyScaler::readsAbortedRun() const {
    scale(5);
    const QByteArray types = read(Vanilla);
    const QByteArray market = read(Market);
    scale(3);
    write(Vanilla, types);
    write(Market, market);
    scale(1);
    QCOMPARE(read(Vanilla), VanillaTypes);
    QCOMPARE(read(Market), MarketFile);
}

void TestEconomyScaler::scalesSelectedSources() const {
    scale(4, {"ce_test"});
    QCOMPARE(read(Vanilla), VanillaTypes);
    QVERIFY(read(Mod).contains("<nominal>4</nominal>"));
    QVERIFY(read(Market).contains("\"akm\", \"MaxPriceThreshold\": 1000,"));
    QVERIFY(read(Market).contains("\"base\", \"MaxPriceThreshold\": 2,"));
    scale(9, {"db"});
    QVERIFY(read(Vanilla).contains("<nominal>90</nominal>"));
    QVERIFY(read(Mod).contains("<nominal>4</nominal>"));
    QVERIFY(read(Market).contains("\"akm\", \"MaxPriceThreshold\": 335,"));

    const auto server = ServerDirectory::open(m_dir->path());
    QVERIFY(server);
    const auto factors = EconomyScaler::currentFactors(*server);
    QVERIFY(factors);
    QCOMPARE(EconomyScaler::rangeText(*factors), QString("4x to 9x"));
    scale(1, {"db"});
    QCOMPARE(backups(), QStringList{EconomyScaler::BackupFileName});
    scale(1);
    QCOMPARE(read(Mod), ModTypes);
    QCOMPARE(read(Market), MarketFile);
    QCOMPARE(read(Trader), TraderFile);
    QCOMPARE(backups(), QStringList());
}

void TestEconomyScaler::readsOlderBackup() const {
    write(Mod, R"(<types><type name="TTC_KAC"><nominal>5</nominal><min>5</min></type></types>)");
    write(EconomyScaler::BackupFileName, QString(R"({"factor":5,"previous":1,"files":{"%1":{"ttc_kac":[1,1]}}})")
          .arg(Mod).toUtf8());
    scale(1);
    QCOMPARE(read(Mod), ModTypes);
    QCOMPARE(backups(), QStringList());
}

void TestEconomyScaler::selectsSources_data() const {
    QTest::addColumn<QStringList>("exclude");
    QTest::addColumn<QStringList>("include");
    QTest::addColumn<QStringList>("expected");
    QTest::newRow("all") << QStringList() << QStringList() << QStringList{"db", "ce_test"};
    QTest::newRow("exclude") << QStringList{"db"} << QStringList() << QStringList{"ce_test"};
    QTest::newRow("include") << QStringList() << QStringList{"CE_*"} << QStringList{"ce_test"};
    QTest::newRow("both") << QStringList{"*"} << QStringList{"db"} << QStringList{"db"};
    QTest::newRow("nothing left") << QStringList{"*"} << QStringList() << QStringList();
    QTest::newRow("unknown") << QStringList{"ce_other"} << QStringList() << QStringList();
}

void TestEconomyScaler::selectsSources() const {
    QFETCH(const QStringList, exclude);
    QFETCH(const QStringList, include);
    QFETCH(const QStringList, expected);
    const auto server = ServerDirectory::open(m_dir->path());
    QVERIFY(server);
    QCOMPARE(EconomyScaler::selectSources(*server, exclude, include).value_or(QStringList()), expected);
}

void TestEconomyScaler::rejectsDamagedBackup() const {
    write(EconomyScaler::BackupFileName, "{");
    const auto server = ServerDirectory::open(m_dir->path());
    QVERIFY(server);
    QVERIFY(!EconomyScaler::create(*server, {{"db", 2}}));
    QCOMPARE(read(Vanilla), VanillaTypes);
}

void TestEconomyScaler::write(const QString &path, const QByteArray &content) const {
    const QString target = QDir(m_dir->path()).filePath(path);
    QVERIFY(QDir().mkpath(QFileInfo(target).path()));
    QFile file(target);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

QByteArray TestEconomyScaler::read(const QString &path) const {
    QFile file(QDir(m_dir->path()).filePath(path));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

void TestEconomyScaler::scale(double factor, const QStringList &sources) const {
    const auto server = ServerDirectory::open(m_dir->path());
    QVERIFY(server);
    QHash<QString, double> factors;
    for (const QString &source: sources) {
        factors.insert(source, factor);
    }
    const auto scaler = EconomyScaler::create(*server, factors);
    QVERIFY2(scaler, qPrintable(scaler ? QString() : scaler.error()));
    const auto written = scaler->write();
    QVERIFY2(written, qPrintable(written ? QString() : written.error()));
}

QStringList TestEconomyScaler::backups() const {
    QStringList names;
    QDirIterator files(m_dir->path(), {"*.bak"}, QDir::Files, QDirIterator::Subdirectories);
    while (files.hasNext()) {
        names.append(QDir(m_dir->path()).relativeFilePath(files.next()));
    }
    return names;
}

QTEST_GUILESS_MAIN(TestEconomyScaler)

#include "test_economy_scaler.moc"
