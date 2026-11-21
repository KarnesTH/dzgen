#include "core/prefix_detector.h"

#include <QTest>

namespace {
    class TestPrefixDetector : public QObject {
        Q_OBJECT

    private slots:
        void detectsDominantPrefix() const;
        void ignoresCaseAndKeepsMostFrequentSpelling() const;
        void ignoresOutliers() const;
        void returnsNothingWithoutMajority() const;
        void returnsNothingForEmptyList() const;
        void ignoresNamesWithoutUnderscore() const;
    };

    QList<TypeEntry> entries(const QStringList &names) {
        QList<TypeEntry> result;
        for (const QString &name : names) {
            result.append({name, {}, {}, {}});
        }
        return result;
    }
}

void TestPrefixDetector::detectsDominantPrefix() const {
    QCOMPARE(PrefixDetector::detect(entries({"TTC_KAC", "TTC_R700", "TTC_M24"})), std::optional<QString>("TTC"));
}

void TestPrefixDetector::ignoresCaseAndKeepsMostFrequentSpelling() const {
    const auto prefix = PrefixDetector::detect(
        entries({"MMG_JPC_Vest_alpine", "MMG_boots_black", "mmg_gp_nvg_black", "MMG_belt_black"}));

    QCOMPARE(prefix, std::optional<QString>("MMG"));
}

void TestPrefixDetector::ignoresOutliers() const {
    const auto prefix = PrefixDetector::detect(
        entries({"TTC_KAC", "TTC_R700", "TTC_M24", "TTCSR25", "Mag_SG_30Rnd"}));

    QCOMPARE(prefix, std::optional<QString>("TTC"));
}

void TestPrefixDetector::returnsNothingWithoutMajority() const {
    QVERIFY(!PrefixDetector::detect(entries({"AKM", "Mag_AKM_30Rnd", "Luger", "MP18"})).has_value());
}

void TestPrefixDetector::returnsNothingForEmptyList() const {
    QVERIFY(!PrefixDetector::detect({}).has_value());
}

void TestPrefixDetector::ignoresNamesWithoutUnderscore() const {
    QVERIFY(!PrefixDetector::detect(entries({"Luger"})).has_value());
    QVERIFY(!PrefixDetector::detect(entries({"Luger", "MP18", "Mag_Luger_8Rnd"})).has_value());
}

QTEST_APPLESS_MAIN(TestPrefixDetector)
#include "test_prefix_detector.moc"