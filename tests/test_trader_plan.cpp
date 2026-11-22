#include "core/trader_plan.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {
    class TestTraderPlan : public QObject {
        Q_OBJECT

    private slots:
        void init();

        void cleanup();

        void listsSources() const;

        void buildsPlanForModSource() const;

        void ignoresOwnMarketFiles() const;

        void usesVanillaPrefixForDb() const;

        void usesGivenPrefix() const;

        void failsForUnknownSource() const;

    private:
        void writeFile(const QString &relativePath, const QByteArray &content) const;

        std::unique_ptr<QTemporaryDir> m_dir;
    };

    const QByteArray ModTypes = R"(<types>
    <type name="TTC_KAC"><nominal>6</nominal><category name="weapons" /><value name="Tier3" /></type>
    <type name="TTC_R700"><nominal>14</nominal><category name="weapons" /></type>
    <type name="TTC_R700_Black"><nominal>2</nominal><category name="weapons" /></type>
    <type name="TTC_M24mag_5rnd"><nominal>5</nominal><category name="weapons" /></type>
    <type name="TTC_ModDMR_556"><flags crafted="1" /><category name="weapons" /></type>
    <type name="akm"><nominal>5</nominal><category name="weapons" /></type>
</types>)";
}

void TestTraderPlan::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
    const QDir root(m_dir->path());
    QVERIFY(root.mkpath("mpmissions/dayzOffline.chernarusplus/db"));
    QVERIFY(root.mkpath("mpmissions/dayzOffline.chernarusplus/ce_test"));
    QVERIFY(root.mkpath("profiles/ExpansionMod/Market"));

    writeFile("serverDZ.cfg", "template = \"dayzOffline.chernarusplus\";\n");
    writeFile("mpmissions/dayzOffline.chernarusplus/cfgeconomycore.xml",
              R"(<economycore><ce folder="ce_test"><file name="types.xml" type="types" /></ce></economycore>)");
    writeFile("mpmissions/dayzOffline.chernarusplus/db/types.xml",
              R"(<types><type name="Luger"><nominal>0</nominal><category name="weapons" /></type></types>)");
    writeFile("mpmissions/dayzOffline.chernarusplus/ce_test/types.xml", ModTypes);
    writeFile("profiles/ExpansionMod/Market/Assault_Rifles.json",
              R"({"Items": [{"ClassName": "akm", "MaxPriceThreshold": 4000}]})");
    writeFile("profiles/ExpansionMod/Market/Magazines.json",
              R"({"Items": [{"ClassName": "mag_akm_30rnd", "MaxPriceThreshold": 2000}]})");
}

void TestTraderPlan::cleanup() {
    m_dir.reset();
}

void TestTraderPlan::listsSources() const {
    const auto server = ServerDirectory::open(m_dir->path());
    QVERIFY(server.has_value());

    QCOMPARE(TraderPlan::sources(*server), (std::expected<QStringList, QString>(QStringList{"db", "ce_test"})));
}

void TestTraderPlan::buildsPlanForModSource() const {
    const auto server = ServerDirectory::open(m_dir->path());
    QVERIFY(server.has_value());

    const auto plan = TraderPlan::create(*server, TradeTarget::Expansion, "ce_test", {}, {}, std::nullopt);

    QVERIFY2(plan.has_value(), qPrintable(plan ? QString() : plan.error()));
    QCOMPARE(plan->prefix(), QString("TTC"));
    QCOMPARE(plan->categories().size(), 2);
    QCOMPARE(plan->categories().at(0).category.name, QString("Magazines"));
    QCOMPARE(plan->categories().at(1).category.name, QString("Weapons"));
    QCOMPARE(plan->categories().at(1).groups.size(), 2);
    QCOMPARE(plan->categories().at(1).groups.at(1).group.variants.size(), 1);
    QCOMPARE(plan->excluded().size(), 2);
}

void TestTraderPlan::ignoresOwnMarketFiles() const {
    writeFile("profiles/ExpansionMod/Market/TTC_Weapons.json",
              R"({"Items": [{"ClassName": "ttc_kac", "MaxPriceThreshold": 99999}]})");
    const auto server = ServerDirectory::open(m_dir->path());
    QVERIFY(server.has_value());

    const auto plan = TraderPlan::create(*server, TradeTarget::Expansion, "ce_test", {}, {}, std::nullopt);

    QVERIFY(plan.has_value());
    QCOMPARE(plan->categories().at(1).groups.size(), 2);
    QCOMPARE(plan->categories().at(1).groups.first().group.base.name, QString("TTC_KAC"));
}

void TestTraderPlan::usesVanillaPrefixForDb() const {
    const auto server = ServerDirectory::open(m_dir->path());
    QVERIFY(server.has_value());

    const auto plan = TraderPlan::create(*server, TradeTarget::Expansion, "db", {}, {}, std::nullopt);

    QVERIFY(plan.has_value());
    QCOMPARE(plan->prefix(), QString("Vanilla"));
    QCOMPARE(plan->categories().first().groups.first().group.base.name, QString("Luger"));
    QVERIFY(plan->categories().first().groups.first().estimated);
}

void TestTraderPlan::usesGivenPrefix() const {
    const auto server = ServerDirectory::open(m_dir->path());
    QVERIFY(server.has_value());

    const auto plan = TraderPlan::create(*server, TradeTarget::Expansion, "ce_test", {}, {}, QString("Morty"));

    QVERIFY(plan.has_value());
    QCOMPARE(plan->prefix(), QString("Morty"));
}

void TestTraderPlan::failsForUnknownSource() const {
    const auto server = ServerDirectory::open(m_dir->path());
    QVERIFY(server.has_value());

    QVERIFY(!TraderPlan::create(*server, TradeTarget::Expansion, "ce_missing", {}, {}, std::nullopt).has_value());
}

void TestTraderPlan::writeFile(const QString &relativePath, const QByteArray &content) const {
    QFile file(m_dir->filePath(relativePath));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

QTEST_APPLESS_MAIN(TestTraderPlan)
#include "test_trader_plan.moc"
