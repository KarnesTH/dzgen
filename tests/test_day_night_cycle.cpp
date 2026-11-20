#include "core/day_night_cycle.h"

#include <QTest>

namespace {
    class TestDayNightCycle : public QObject {
        Q_OBJECT

    private slots:
        static void calculatesAccelerations_data();
        static void calculatesAccelerations();
        static void rejectsInvalidInput_data();
        static void rejectsInvalidInput();
    };
}

void TestDayNightCycle::calculatesAccelerations_data() {
    QTest::addColumn<QString>("day");
    QTest::addColumn<QString>("night");
    QTest::addColumn<double>("timeAcceleration");
    QTest::addColumn<double>("nightTimeAcceleration");

    QTest::newRow("hours and minutes") << QString("8h") << QString("10min") << 1.5 << 48.0;
    QTest::newRow("short cycle") << QString("2h") << QString("30min") << 6.0 << 4.0;
    QTest::newRow("combined and decimal") << QString("1h30min") << QString("1.5h") << 8.0 << 1.0;
    QTest::newRow("whitespace") << QString(" 2 h ") << QString("30 min") << 6.0 << 4.0;
}

void TestDayNightCycle::calculatesAccelerations() {
    QFETCH(QString, day);
    QFETCH(QString, night);
    QFETCH(double, timeAcceleration);
    QFETCH(double, nightTimeAcceleration);

    const auto cycle = DayNightCycle::fromDurations(day, night);

    QVERIFY(cycle.has_value());
    QCOMPARE(cycle->timeAcceleration(), timeAcceleration);
    QCOMPARE(cycle->nightTimeAcceleration(), nightTimeAcceleration);
}

void TestDayNightCycle::rejectsInvalidInput_data() {
    QTest::addColumn<QString>("day");
    QTest::addColumn<QString>("night");

    QTest::newRow("empty") << QString("") << QString("10min");
    QTest::newRow("missing unit") << QString("8") << QString("10min");
    QTest::newRow("unknown unit") << QString("8hours") << QString("10min");
    QTest::newRow("text") << QString("abc") << QString("10min");
    QTest::newRow("zero") << QString("0h") << QString("10min");
    QTest::newRow("day too fast") << QString("5min") << QString("10min");
    QTest::newRow("night too fast") << QString("12h") << QString("1min");
}

void TestDayNightCycle::rejectsInvalidInput() {
    QFETCH(QString, day);
    QFETCH(QString, night);

    QVERIFY(!DayNightCycle::fromDurations(day, night).has_value());
}

QTEST_APPLESS_MAIN(TestDayNightCycle)
#include "test_day_night_cycle.moc"
