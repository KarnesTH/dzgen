#include "core/server_directory.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {
class TestServerDirectory : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void opensValidServer() const;
    void findsModIds() const;
    void ignoresCommentedTemplate() const;
    void failsWithoutConfig() const;
    void failsWithoutTemplate() const;
    void failsWithoutMissionFolder() const;

private:
    void writeConfig(const QByteArray &content) const;
    void createFolder(const QString &relativePath) const;

    std::unique_ptr<QTemporaryDir> m_dir;
};
}

void TestServerDirectory::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
}

void TestServerDirectory::cleanup() {
    m_dir.reset();
}

void TestServerDirectory::opensValidServer() const {
    writeConfig("class Missions\n{\n\tclass DayZ\n\t{\n\t\ttemplate = \"dayzOffline.chernarusplus\"; // Mission\n\t};\n};\n");
    createFolder("mpmissions/dayzOffline.chernarusplus");

    const auto server = ServerDirectory::open(m_dir->path());

    QVERIFY2(server.has_value(), qPrintable(server ? QString() : server.error()));
    QCOMPARE(server->configPath(), m_dir->filePath("serverDZ.cfg"));
    QCOMPARE(server->whitelistPath(), m_dir->filePath("whitelist.txt"));
    QCOMPARE(server->missionPath(), m_dir->filePath("mpmissions/dayzOffline.chernarusplus"));
    QCOMPARE(server->profilesPath(), m_dir->filePath("profiles"));
}

void TestServerDirectory::findsModIds() const {
    writeConfig("template = \"dayzOffline.enoch\";\n");
    createFolder("mpmissions/dayzOffline.enoch");
    createFolder("1111111111");
    createFolder("2222222222");
    createFolder("@SomeMod");
    createFolder("keys");
    createFolder("12ab");

    const auto server = ServerDirectory::open(m_dir->path());

    QVERIFY(server.has_value());
    QCOMPARE(server->modIds(), QStringList({"1111111111", "2222222222"}));
}

void TestServerDirectory::ignoresCommentedTemplate() const {
    writeConfig("//template = \"dayzOffline.enoch\";\ntemplate = \"dayzOffline.chernarusplus\";\n");
    createFolder("mpmissions/dayzOffline.chernarusplus");

    const auto server = ServerDirectory::open(m_dir->path());

    QVERIFY(server.has_value());
    QCOMPARE(server->missionPath(), m_dir->filePath("mpmissions/dayzOffline.chernarusplus"));
}

void TestServerDirectory::failsWithoutConfig() const {
    QVERIFY(!ServerDirectory::open(m_dir->path()).has_value());
}

void TestServerDirectory::failsWithoutTemplate() const {
    writeConfig("hostname = \"Server\";\n");

    QVERIFY(!ServerDirectory::open(m_dir->path()).has_value());
}

void TestServerDirectory::failsWithoutMissionFolder() const {
    writeConfig("template = \"dayzOffline.chernarusplus\";\n");

    QVERIFY(!ServerDirectory::open(m_dir->path()).has_value());
}

void TestServerDirectory::writeConfig(const QByteArray &content) const {
    QFile file(m_dir->filePath("serverDZ.cfg"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

void TestServerDirectory::createFolder(const QString &relativePath) const {
    QVERIFY(QDir(m_dir->path()).mkpath(relativePath));
}

QTEST_APPLESS_MAIN(TestServerDirectory)
#include "test_server_directory.moc"