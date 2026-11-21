#include "core/categorizer.h"

#include <QTest>

namespace {
class TestCategorizer : public QObject {
    Q_OBJECT

private slots:
    void assignsCategory_data() const;
    void assignsCategory() const;
    void inheritsDominantCategory() const;
    void returnsTemplates() const;
    void sortsCategoriesByName() const;
};
}

void TestCategorizer::assignsCategory_data() const {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("typesCategory");
    QTest::addColumn<QString>("expected");

    QTest::newRow("ammo box before ammo") << QString("TTC_AmmoBox_8mm_20Rnd") << QString("weapons") << QString("Ammo_Boxes");
    QTest::newRow("ammo") << QString("TTC_Ammo_338") << QString("weapons") << QString("Ammo");
    QTest::newRow("magazine without prefix") << QString("Mag_SG_30Rnd") << QString("weapons") << QString("Magazines");
    QTest::newRow("stanag") << QString("TTC_308Stanag") << QString("weapons") << QString("Magazines");
    QTest::newRow("mag suffix") << QString("TTC_SCARHMag") << QString("weapons") << QString("Magazines");
    QTest::newRow("suppressor") << QString("TTC_Universal_Suppressor_BLACK") << QString("weapons") << QString("Muzzles");
    QTest::newRow("optic") << QString("TTC_G3_Optic") << QString("weapons") << QString("Optics");
    QTest::newRow("hndguard spelling") << QString("TTC_DMR_Hndguard") << QString("weapons") << QString("Handguards");
    QTest::newRow("buttstock") << QString("TTC_Buttstock_Honey") << QString("weapons") << QString("Buttstocks");
    QTest::newRow("bipod") << QString("TTC_DMR_Bipod") << QString("weapons") << QString("Attachments");
    QTest::newRow("foregrip") << QString("TTC_DMR_AFG_Tan") << QString("weapons") << QString("Attachments");
    QTest::newRow("weapon fallback") << QString("TTC_HK416Tan") << QString("weapons") << QString("Weapons");
    QTest::newRow("mag pouch is a pouch") << QString("MMG_Mag_Pouch_alpine") << QString("clothes") << QString("Holsters_And_Pouches");
    QTest::newRow("vest") << QString("MMG_JPC_Vest_alpine") << QString("clothes") << QString("Vests");
    QTest::newRow("armor") << QString("MMG_MK_III_Armor_alpine") << QString("clothes") << QString("Vests");
    QTest::newRow("armored helmet") << QString("mmg_armored_helmet_black") << QString("clothes") << QString("Helmets");
    QTest::newRow("backpack") << QString("MMG_carrier_backpack_alpine") << QString("clothes") << QString("Backpacks");
    QTest::newRow("bottle") << QString("MMG_bottle_alpine") << QString("clothes") << QString("Drinks");
    QTest::newRow("patch") << QString("MMG_patch_rubber_medic") << QString("clothes") << QString("Armbands");
    QTest::newRow("nvg") << QString("mmg_gp_nvg_black") << QString("clothes") << QString("Eyewear");
    QTest::newRow("hoodie") << QString("mm_hoodie_hooded_green") << QString("clothes") << QString("Sweaters_And_Hoodies");
    QTest::newRow("jeans") << QString("mm_padded_jeans_black") << QString("clothes") << QString("Pants_And_Shorts");
    QTest::newRow("clothing fallback") << QString("MMG_carbine_blue") << QString("clothes") << QString("Clothing");
    QTest::newRow("kit before locker") << QString("mmg_equipment_locker_green_kit") << QString("tools") << QString("Kits");
    QTest::newRow("locker") << QString("mmg_equipment_locker_green") << QString("tools") << QString("Containers");
    QTest::newRow("furnishing") << QString("mmg_wall_shelf_wood") << QString("tools") << QString("Furnishings");
    QTest::newRow("unknown category") << QString("mmg_greenhouse") << QString("lantia") << QString("Gardening");
    QTest::newRow("camel case hat") << QString("TurbanHat_Green") << QString("clothes") << QString("Hats_And_Hoods");
    QTest::newRow("camel case cap") << QString("MilitaryCap_BDU") << QString("clothes") << QString("Hats_And_Hoods");
    QTest::newRow("short sleeve is a shirt") << QString("ShortSleeveShirt_White") << QString("clothes") << QString("Shirts_And_TShirts");
    QTest::newRow("ghillie hood") << QString("GhillieHood_Desert") << QString("clothes") << QString("Ghillies");
    QTest::newRow("keffiyeh") << QString("Keffiyeh_Black") << QString("clothes") << QString("Masks");
    QTest::newRow("nbc pack") << QString("NBCPack_Grey") << QString("") << QString("Backpacks");
    QTest::newRow("bag in wrong types category") << QString("TortillaBag_Desert") << QString("weapons") << QString("Backpacks");
    QTest::newRow("knife in weapons") << QString("Akinaka") << QString("weapons") << QString("Knifes");
    QTest::newRow("baton") << QString("PoliceBaton") << QString("weapons") << QString("Melee_Weapons");
    QTest::newRow("winchester is no chest") << QString("TTC_Winchester1873") << QString("weapons") << QString("Weapons");
    QTest::newRow("crackers are no rack") << QString("SpicyCrackers") << QString("food") << QString("Food");
    QTest::newRow("drink") << QString("SodaCan_Takola") << QString("food") << QString("Drinks");
    QTest::newRow("ceramic pot") << QString("CeramicPot_White") << QString("containers") << QString("Containers");
    QTest::newRow("code lock") << QString("DigitalCodeLock") << QString("tools") << QString("Locks");
    QTest::newRow("planks") << QString("PileOfWoodenPlanks") << QString("tools") << QString("Supplies");
    QTest::newRow("tools fallback") << QString("SmallStone") << QString("tools") << QString("Tools");
    QTest::newRow("vehicle hood") << QString("Offroad_02_Hood_Beige") << QString("lootdispatch") << QString("Vehicle_Parts");
    QTest::newRow("motorbike shield") << QString("Motorbike_02_ShieldLeft_Blue") << QString("") << QString("Vehicle_Parts");
    QTest::newRow("motorbike") << QString("Motorbike_01_Blue") << QString("") << QString("Cars");
    QTest::newRow("other fallback") << QString("Something") << QString("") << QString("Other");
}

void TestCategorizer::assignsCategory() const {
    QFETCH(QString, name);
    QFETCH(QString, typesCategory);
    QFETCH(QString, expected);

    QCOMPARE(Categorizer::categoryOf(name, typesCategory), expected);
}

void TestCategorizer::inheritsDominantCategory() const {
    const QList<TypeEntry> entries{
        {"TTC_KAC", "weapons", 6, {}},
        {"TTC_M4_Optic", "weapons", 4, {}},
        {"TTC_AKMod", "", std::nullopt, {}},
    };

    const QList<ItemCategory> categories = Categorizer::categorize(entries);

    QCOMPARE(categories.size(), 2);
    QCOMPARE(categories.at(1).name, QString("Weapons"));
    QCOMPARE(categories.at(1).items.size(), 2);
    QCOMPARE(categories.at(1).items.at(1).name, QString("TTC_AKMod"));
}

void TestCategorizer::returnsTemplates() const {
    QCOMPARE(Categorizer::templateOf("Magazines"), QString("Magazines"));
    QCOMPARE(Categorizer::templateOf("Weapons"), QString("Assault_Rifles"));
    QCOMPARE(Categorizer::templateOf("Attachments"), QString("Handguards"));
    QCOMPARE(Categorizer::templateOf("Clothing"), QString("Shirts_And_TShirts"));
    QCOMPARE(Categorizer::templateOf("Other"), QString());
}

void TestCategorizer::sortsCategoriesByName() const {
    const QList<TypeEntry> entries{
        {"MMG_boots_black", "clothes", 5, {}},
        {"MMG_JPC_Vest_black", "clothes", 5, {}},
        {"MMG_balaclava_black", "clothes", 5, {}},
    };

    const QList<ItemCategory> categories = Categorizer::categorize(entries);

    QCOMPARE(categories.size(), 3);
    QCOMPARE(categories.at(0).name, QString("Boots_And_Shoes"));
    QCOMPARE(categories.at(1).name, QString("Masks"));
    QCOMPARE(categories.at(2).name, QString("Vests"));
}

QTEST_APPLESS_MAIN(TestCategorizer)
#include "test_categorizer.moc"