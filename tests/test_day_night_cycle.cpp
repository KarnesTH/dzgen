#include "core/day_night_cycle.h"

#include <QTest>
#include <QFile>
#include <QTemporaryDir>

namespace {
    class TestDayNightCycle : public QObject {
        Q_OBJECT

    private slots:
        static void calculatesAccelerations_data();
        static void calculatesAccelerations();
        static void rejectsInvalidInput_data();
        static void rejectsInvalidInput();
        static void writesValues_data();
        static void writesValues();
        static void failsOnMissingFile();

    private:
        static void writeFile(const QString &path, const QByteArray &content);
        static QByteArray readFile(const QString &path);
    };
};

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

void TestDayNightCycle::writesValues_data() {
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QByteArray>("after");

    QTest::newRow("default format with comments")
        << QByteArray("serverTimeAcceleration = 1; // Accelerated Time\n"
                      "serverNightTimeAcceleration = 1; // Accelerated Night Time\n")
        << QByteArray("serverTimeAcceleration = 6; // Accelerated Time\n"
                      "serverNightTimeAcceleration = 4; // Accelerated Night Time\n");

    QTest::newRow("compact format")
        << QByteArray("serverTimeAcceleration=12;\nserverNightTimeAcceleration=1;\n")
        << QByteArray("serverTimeAcceleration=6;\nserverNightTimeAcceleration=4;\n");

    QTest::newRow("windows line endings")
        << QByteArray("serverTimeAcceleration = 1;\r\nserverNightTimeAcceleration = 1;\r\n")
        << QByteArray("serverTimeAcceleration = 6;\r\nserverNightTimeAcceleration = 4;\r\n");

    QTest::newRow("missing entries")
        << QByteArray("hostname = \"Server\";")
        << QByteArray("hostname = \"Server\";\nserverTimeAcceleration = 6;\nserverNightTimeAcceleration = 4;\n");

    QTest::newRow("commented out entry")
        << QByteArray("//serverTimeAcceleration = 1;\nserverNightTimeAcceleration = 1;\n")
        << QByteArray("//serverTimeAcceleration = 1;\nserverNightTimeAcceleration = 4;\nserverTimeAcceleration = 6;\n");
}

void TestDayNightCycle::writesValues() {
    QFETCH(QByteArray, before);
    QFETCH(QByteArray, after);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath("serverDZ.cfg");
    writeFile(path, before);

    const auto cycle = DayNightCycle::fromDurations("2h", "30min");
    QVERIFY(cycle.has_value());

    QVERIFY(cycle->writeTo(path).has_value());
    QCOMPARE(readFile(path), after);
}

void TestDayNightCycle::failsOnMissingFile() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const auto cycle = DayNightCycle::fromDurations("2h", "30min");
    QVERIFY(cycle.has_value());

    QVERIFY(!cycle->writeTo(dir.filePath("serverDZ.cfg")).has_value());
}

void TestDayNightCycle::writeFile(const QString &path, const QByteArray &content) {
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

QByteArray TestDayNightCycle::readFile(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

QTEST_APPLESS_MAIN(TestDayNightCycle)
#include "test_day_night_cycle.moc"
