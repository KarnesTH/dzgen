#include "core/service_installer.h"

#include <QTest>

namespace {
    class TestServiceInstaller : public QObject {
        Q_OBJECT

    private slots:
        void validatesUnitNames_data() const;

        void validatesUnitNames() const;

        void buildsUnitPath() const;
    };

    void TestServiceInstaller::validatesUnitNames_data() const {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("valid");
        QTest::newRow("plain") << "dayz-server" << true;
        QTest::newRow("dots and at") << "dayz.server@2" << true;
        QTest::newRow("underscore") << "dayz_server" << true;
        QTest::newRow("empty") << "" << false;
        QTest::newRow("space") << "dayz server" << false;
        QTest::newRow("slash") << "../dayz" << false;
        QTest::newRow("quote") << "dayz\"x" << false;
    }

    void TestServiceInstaller::validatesUnitNames() const {
        QFETCH(QString, name);
        QFETCH(bool, valid);
        QCOMPARE(ServiceInstaller::validUnitName(name), valid);
    }

    void TestServiceInstaller::buildsUnitPath() const {
        QCOMPARE(ServiceInstaller("dayz-server").unitPath(), QString("/etc/systemd/system/dayz-server.service"));
    }
}

QTEST_APPLESS_MAIN(TestServiceInstaller)

#include "test_service_installer.moc"
