#include "core/installed_mod.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {

class TestInstalledMod : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void findsWorkshopAndAtFolders() const;
    void skipsFoldersWithoutAddons() const;
    void readsNameFromModCpp() const;
    void fallsBackToMetaCppAndFolder() const;
    void readsWorkshopId() const;
    void detectsServerMod() const;
    void ignoresCommentedLines() const;
    void matchesEveryField() const;
    void failsOnMissingRoot() const;

private:
    void createMod(const QString &folder, const QByteArray &modCpp, const QByteArray &metaCpp, bool addons = true) const;

    std::unique_ptr<QTemporaryDir> m_dir;
};

void TestInstalledMod::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
}

void TestInstalledMod::cleanup() {
    m_dir.reset();
}

void TestInstalledMod::findsWorkshopAndAtFolders() const {
    createMod("1559212036", "name = \"Community Framework\";\n", "");
    createMod("@ServerTools", "name = \"Server Tools\";\n", "");
    QDir(m_dir->path()).mkdir("mpmissions");

    const auto mods = InstalledMod::scan(m_dir->path());

    QVERIFY(mods.has_value());
    QCOMPARE(mods->size(), 2);
    QCOMPARE(mods->at(0).folder(), QString("1559212036"));
    QCOMPARE(mods->at(1).folder(), QString("@ServerTools"));
}

void TestInstalledMod::skipsFoldersWithoutAddons() const {
    createMod("1559212036", "name = \"Community Framework\";\n", "", false);

    const auto mods = InstalledMod::scan(m_dir->path());

    QVERIFY(mods.has_value());
    QVERIFY(mods->isEmpty());
}

void TestInstalledMod::readsNameFromModCpp() const {
    createMod("1559212036", "name\t= \"Community Framework\";\npicture = \"\";\n", "protocol = 1;\nname = \"CF\";\n");

    const InstalledMod mod = InstalledMod::read(QDir(m_dir->path()).filePath("1559212036"));

    QCOMPARE(mod.name(), QString("Community Framework"));
    QCOMPARE(mod.workshopName(), QString("CF"));
}

void TestInstalledMod::fallsBackToMetaCppAndFolder() const {
    createMod("1559212036", "", "name = \"CF\";\n");
    createMod("@Plain", "", "");

    QCOMPARE(InstalledMod::read(QDir(m_dir->path()).filePath("1559212036")).name(), QString("CF"));
    QCOMPARE(InstalledMod::read(QDir(m_dir->path()).filePath("@Plain")).name(), QString("@Plain"));
}

void TestInstalledMod::readsWorkshopId() const {
    createMod("@Tools", "", "publishedid = 2545327648;\n");
    createMod("1559212036", "", "publishedid = 0;\n");

    QCOMPARE(InstalledMod::read(QDir(m_dir->path()).filePath("@Tools")).workshopId(), QString("2545327648"));
    QCOMPARE(InstalledMod::read(QDir(m_dir->path()).filePath("1559212036")).workshopId(), QString("1559212036"));
}

void TestInstalledMod::detectsServerMod() const {
    createMod("@ServerTools", "name = \"Server Tools\";\ntype = \"servermod\";\n", "");
    createMod("@ClientMod", "name = \"Client Mod\";\ntype = \"mod\";\n", "");

    QVERIFY(InstalledMod::read(QDir(m_dir->path()).filePath("@ServerTools")).serverMod());
    QVERIFY(!InstalledMod::read(QDir(m_dir->path()).filePath("@ClientMod")).serverMod());
}

void TestInstalledMod::ignoresCommentedLines() const {
    createMod("@Tools", "// name = \"Old\";\nname = \"Server Tools\";\n", "");

    QCOMPARE(InstalledMod::read(QDir(m_dir->path()).filePath("@Tools")).name(), QString("Server Tools"));
}

void TestInstalledMod::matchesEveryField() const {
    createMod("1559212036", "name = \"Community Framework\";\n", "name = \"CF\";\n");
    const InstalledMod mod = InstalledMod::read(QDir(m_dir->path()).filePath("1559212036"));

    QVERIFY(mod.matches("1559212036"));
    QVERIFY(mod.matches("community*"));
    QVERIFY(mod.matches("cf"));
    QVERIFY(!mod.matches("dabs*"));
}

void TestInstalledMod::failsOnMissingRoot() const {
    QVERIFY(!InstalledMod::scan(QDir(m_dir->path()).filePath("missing")).has_value());
}

void TestInstalledMod::createMod(const QString &folder, const QByteArray &modCpp, const QByteArray &metaCpp, bool addons) const {
    QDir root(m_dir->path());
    QVERIFY(root.mkpath(addons ? folder + "/Addons" : folder));
    const auto write = [&](const QString &file, const QByteArray &content) {
        if (content.isEmpty()) {
            return;
        }
        QFile output(root.filePath(folder + "/" + file));
        QVERIFY(output.open(QIODevice::WriteOnly));
        output.write(content);
    };
    write("mod.cpp", modCpp);
    write("meta.cpp", metaCpp);
}

}

QTEST_APPLESS_MAIN(TestInstalledMod)
#include "test_installed_mod.moc"