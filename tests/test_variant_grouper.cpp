#include "core/variant_grouper.h"

#include <QTest>

namespace {
class TestVariantGrouper : public QObject {
    Q_OBJECT

private slots:
    void removesColorSuffix_data() const;
    void removesColorSuffix() const;
    void usesExactStemAsBase() const;
    void usesAlphabeticalFirstWithoutBase() const;
    void keepsOrderOfStems() const;
    void keepsSingleItems() const;
};

QList<TypeEntry> entries(const QStringList &names) {
    QList<TypeEntry> result;
    for (const QString &name : names) {
        result.append({name, {}, {}, {}});
    }
    return result;
}

QStringList names(const QList<TypeEntry> &entries) {
    QStringList result;
    for (const TypeEntry &entry : entries) {
        result.append(entry.name);
    }
    return result;
}
}

void TestVariantGrouper::removesColorSuffix_data() const {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("stem");

    QTest::newRow("single word color") << QString("MMG_JPC_Vest_alpine") << QString("MMG_JPC_Vest");
    QTest::newRow("two word camo") << QString("MMG_JPC_Vest_dark_woodland") << QString("MMG_JPC_Vest");
    QTest::newRow("multicam camo") << QString("MMG_JPC_Vest_multicam_tropic") << QString("MMG_JPC_Vest");
    QTest::newRow("upper case") << QString("TTC_Universal_Suppressor_BLACK") << QString("TTC_Universal_Suppressor");
    QTest::newRow("rust color") << QString("Offroad_02_Door_1_1_BeigeRust") << QString("Offroad_02_Door_1_1");
    QTest::newRow("no color") << QString("TTC_KAC") << QString("TTC_KAC");
    QTest::newRow("caliber is no color") << QString("TTC_AACHoney_300blk") << QString("TTC_AACHoney_300blk");
    QTest::newRow("camel case color stays") << QString("TTC_HK416Tan") << QString("TTC_HK416Tan");
    QTest::newRow("color inside word stays") << QString("mm_shemagh1_blackgold") << QString("mm_shemagh1_blackgold");
}

void TestVariantGrouper::removesColorSuffix() const {
    QFETCH(QString, name);
    QFETCH(QString, stem);

    QCOMPARE(VariantGrouper::stemOf(name), stem);
}

void TestVariantGrouper::usesExactStemAsBase() const {
    const QList<ItemGroup> groups = VariantGrouper::group(entries({"TTCSR25_Desert", "TTCSR25", "TTCSR25_Snow"}));

    QCOMPARE(groups.size(), 1);
    QCOMPARE(groups.first().base.name, QString("TTCSR25"));
    QCOMPARE(names(groups.first().variants), QStringList({"TTCSR25_Desert", "TTCSR25_Snow"}));
}

void TestVariantGrouper::usesAlphabeticalFirstWithoutBase() const {
    const QList<ItemGroup> groups = VariantGrouper::group(
        entries({"MMG_JPC_Vest_erdl", "MMG_JPC_Vest_black", "MMG_JPC_Vest_alpine"}));

    QCOMPARE(groups.size(), 1);
    QCOMPARE(groups.first().base.name, QString("MMG_JPC_Vest_alpine"));
    QCOMPARE(names(groups.first().variants), QStringList({"MMG_JPC_Vest_black", "MMG_JPC_Vest_erdl"}));
}

void TestVariantGrouper::keepsOrderOfStems() const {
    const QList<ItemGroup> groups = VariantGrouper::group(
        entries({"MMG_boots_black", "MMG_JPC_Vest_black", "MMG_boots_tan"}));

    QCOMPARE(groups.size(), 2);
    QCOMPARE(groups.at(0).base.name, QString("MMG_boots_black"));
    QCOMPARE(groups.at(1).base.name, QString("MMG_JPC_Vest_black"));
}

void TestVariantGrouper::keepsSingleItems() const {
    const QList<ItemGroup> groups = VariantGrouper::group(entries({"TTC_KAC", "TTC_Ammo_8mm", "TTC_Ammo_338"}));

    QCOMPARE(groups.size(), 3);
    for (const ItemGroup &group : groups) {
        QVERIFY(group.variants.isEmpty());
    }
}

QTEST_APPLESS_MAIN(TestVariantGrouper)
#include "test_variant_grouper.moc"