#include "core/guid.h"

#include <QTest>

namespace {
    class TestGuid : public QObject {
        Q_OBJECT

    private slots:
        static void generatesKnownGuid_data();
        static void generatesKnownGuid();
        static void rejectsInvalidSteamId_data();
        static void rejectsInvalidSteamId();
    };
}

void TestGuid::generatesKnownGuid_data() {
    QTest::addColumn<QString>("steamId");
    QTest::addColumn<QString>("expected");

    QTest::newRow("url-safe characters")
        << QString("76561190000000001")
        << QString("WZp_byq7TJ985mzZG0hKuPk86Hve32JiIAxUJDAAmQE=");
    QTest::newRow("plain characters")
        << QString("76561190000000002")
        << QString("aCmkbGGjbvoEOXGJd7ayb9tbbk1JaGudM2p8oG7rLwg=");
}

void TestGuid::generatesKnownGuid() {
    QFETCH(QString, steamId);
    QFETCH(QString, expected);

    const auto guid = Guid::generate(steamId);

    QVERIFY(guid.has_value());
    QCOMPARE(*guid, expected);
    QCOMPARE(guid->length(), 44);
}

void TestGuid::rejectsInvalidSteamId_data() {
    QTest::addColumn<QString>("steamId");

    QTest::newRow("empty") << QString("");
    QTest::newRow("too short") << QString("7656119000000001");
    QTest::newRow("too long") << QString("765611900000000011");
    QTest::newRow("wrong prefix") << QString("12345678901234567");
    QTest::newRow("letter") << QString("7656119000000000a");
    QTest::newRow("non-ascii digit") << QString("7656119000000000٣");
}

void TestGuid::rejectsInvalidSteamId() {
    QFETCH(QString, steamId);

    QVERIFY(!Guid::generate(steamId).has_value());
}

QTEST_APPLESS_MAIN(TestGuid)
#include "test_guid.moc"
