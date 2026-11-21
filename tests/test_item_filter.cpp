#include "core/item_filter.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

Q_DECLARE_METATYPE(ExclusionReason)

namespace {
class TestItemFilter : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void excludesByDefault_data() const;
    void excludesByDefault() const;
    void keepsRegularItems_data() const;
    void keepsRegularItems() const;
    void excludesByPattern() const;
    void includeOverridesDefaultsAndPatterns() const;
    void includeDoesNotOverrideMarket() const;
    void keepsOrder() const;

private:
    std::optional<MarketCatalog> m_catalog;
};

TypeEntry entry(const QString &name, bool crafted = false) {
    return {name, "weapons", 5, {}, crafted};
}
}

void TestItemFilter::initTestCase() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QFile file(dir.filePath("Assault_Rifles.json"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(R"({"Items": [{"ClassName": "akm", "Variants": ["akm_gold"]}]})");
    file.close();

    const auto catalog = MarketCatalog::load(dir.path());
    QVERIFY(catalog.has_value());
    m_catalog = catalog.value();
}

void TestItemFilter::excludesByDefault_data() const {
    QTest::addColumn<QString>("name");
    QTest::addColumn<bool>("crafted");
    QTest::addColumn<ExclusionReason>("reason");

    QTest::newRow("in market") << QString("AKM") << false << ExclusionReason::InMarket;
    QTest::newRow("variant in market") << QString("AKM_Gold") << false << ExclusionReason::InMarket;
    QTest::newRow("admin suffix") << QString("MMG_tt_vest_admin") << false << ExclusionReason::AdminItem;
    QTest::newRow("template") << QString("EXAMPLE") << false << ExclusionReason::Template;
    QTest::newRow("zombie") << QString("ZmbM_HermitSkinny_Red") << false << ExclusionReason::WorldObject;
    QTest::newRow("animal") << QString("Animal_CanisLupus_Grey") << false << ExclusionReason::WorldObject;
    QTest::newRow("static object") << QString("StaticObj_Misc_SupplyBox3_DE") << false << ExclusionReason::WorldObject;
    QTest::newRow("land object") << QString("Land_Container_1Mo_DE") << false << ExclusionReason::WorldObject;
    QTest::newRow("static") << QString("Static_FrozenScientist_DE") << false << ExclusionReason::WorldObject;
    QTest::newRow("wreck") << QString("Wreck_UH1Y") << false << ExclusionReason::WorldObject;
    QTest::newRow("contaminated area") << QString("ContaminatedArea_Dynamic") << false << ExclusionReason::WorldObject;
    QTest::newRow("bonfire") << QString("Bonfire") << false << ExclusionReason::WorldObject;
    QTest::newRow("christmas tree") << QString("ChristmasTree") << false << ExclusionReason::WorldObject;
    QTest::newRow("container keys") << QString("ShippingContainerKeys_Blue") << false << ExclusionReason::EventItem;
    QTest::newRow("gun case keys") << QString("GunCaseKeys_Red") << false << ExclusionReason::EventItem;
    QTest::newRow("briefcase keys") << QString("ScientificBriefcaseKeys") << false << ExclusionReason::EventItem;
    QTest::newRow("briefcase") << QString("ScientificBriefcase") << false << ExclusionReason::EventItem;
    QTest::newRow("leaflet") << QString("MorsecodeLeaflet_blood") << false << ExclusionReason::EventItem;
    QTest::newRow("ruined") << QString("CivSedanWheel_Ruined") << false << ExclusionReason::ItemState;
    QTest::newRow("opened") << QString("TunaCan_Opened") << false << ExclusionReason::ItemState;
    QTest::newRow("crafted") << QString("TTC_ModDMR_556") << true << ExclusionReason::Crafted;
}

void TestItemFilter::excludesByDefault() const {
    QFETCH(QString, name);
    QFETCH(bool, crafted);
    QFETCH(ExclusionReason, reason);

    const FilterResult result = ItemFilter(*m_catalog, {}, {}).apply({entry(name, crafted)});

    QVERIFY(result.kept.isEmpty());
    QCOMPARE(result.excluded.size(), 1);
    QCOMPARE(result.excluded.first().reason, reason);
}

void TestItemFilter::keepsRegularItems_data() const {
    QTest::addColumn<QString>("name");

    QTest::newRow("weapon") << QString("TTC_KAC");
    QTest::newRow("admin inside word") << QString("MMG_administrator_cap");
    QTest::newRow("example inside word") << QString("MMG_example_vest");
    QTest::newRow("land inside word") << QString("MMG_landing_bag");
    QTest::newRow("new vanilla item") << QString("Luger");
    QTest::newRow("gun case") << QString("GunCase_Black");
}

void TestItemFilter::keepsRegularItems() const {
    QFETCH(QString, name);

    const FilterResult result = ItemFilter(*m_catalog, {}, {}).apply({entry(name)});

    QCOMPARE(result.kept.size(), 1);
    QVERIFY(result.excluded.isEmpty());
}

void TestItemFilter::excludesByPattern() const {
    const FilterResult result = ItemFilter(*m_catalog, {"ttc_moddmr*"}, {}).apply(
        {entry("TTC_ModDMR_Barrel"), entry("TTC_KAC")});

    QCOMPARE(result.kept.size(), 1);
    QCOMPARE(result.kept.first().name, QString("TTC_KAC"));
    QCOMPARE(result.excluded.first().reason, ExclusionReason::ExcludePattern);
}

void TestItemFilter::includeOverridesDefaultsAndPatterns() const {
    const FilterResult result = ItemFilter(*m_catalog, {"TTC_*"}, {"TTC_ModDMR_*", "*_admin"}).apply(
        {entry("TTC_ModDMR_556", true), entry("MMG_tt_vest_admin"), entry("TTC_KAC")});

    QCOMPARE(result.kept.size(), 2);
    QCOMPARE(result.kept.at(0).name, QString("TTC_ModDMR_556"));
    QCOMPARE(result.kept.at(1).name, QString("MMG_tt_vest_admin"));
    QCOMPARE(result.excluded.size(), 1);
    QCOMPARE(result.excluded.first().entry.name, QString("TTC_KAC"));
}

void TestItemFilter::includeDoesNotOverrideMarket() const {
    const FilterResult result = ItemFilter(*m_catalog, {}, {"akm*"}).apply({entry("AKM")});

    QVERIFY(result.kept.isEmpty());
    QCOMPARE(result.excluded.first().reason, ExclusionReason::InMarket);
}

void TestItemFilter::keepsOrder() const {
    const FilterResult result = ItemFilter(*m_catalog, {}, {}).apply(
        {entry("TTC_R700"), entry("EXAMPLE"), entry("TTC_KAC"), entry("TTC_M24")});

    QCOMPARE(result.kept.size(), 3);
    QCOMPARE(result.kept.at(0).name, QString("TTC_R700"));
    QCOMPARE(result.kept.at(1).name, QString("TTC_KAC"));
    QCOMPARE(result.kept.at(2).name, QString("TTC_M24"));
}

QTEST_APPLESS_MAIN(TestItemFilter)
#include "test_item_filter.moc"