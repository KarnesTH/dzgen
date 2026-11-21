#include "core/economy_core.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {
class TestEconomyCore : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void collectsTypesFiles() const;
    void failsOnMissingFile() const;
    void failsOnInvalidXml() const;

private:
    void writeFile(const QByteArray &content) const;

    std::unique_ptr<QTemporaryDir> m_dir;
};
}

void TestEconomyCore::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
}

void TestEconomyCore::cleanup() {
    m_dir.reset();
}

void TestEconomyCore::collectsTypesFiles() const {
    writeFile(R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<economycore>
    <classes>
        <rootclass name="DefaultWeapon" />
    </classes>
    <defaults>
        <default name="dyn_radius" value="30" />
    </defaults>
    <!-- Example Mod -->
    <ce folder="ce_example">
        <file name="example_types.xml" type="types" />
        <file name="example_spawnabletypes.xml" type="spawnabletypes" />
    </ce>
    <ce folder="mods/other">
        <file name="types.xml" type="types" />
    </ce>
</economycore>
)");

    const auto core = EconomyCore::load(m_dir->path());

    QVERIFY2(core.has_value(), qPrintable(core ? QString() : core.error()));
    const QList<TypesSource> sources = core->typesSources();
    QCOMPARE(sources.size(), 3);
    QCOMPARE(sources.at(0).folder, QString("db"));
    QCOMPARE(sources.at(0).path, m_dir->filePath("db/types.xml"));
    QCOMPARE(sources.at(1).folder, QString("ce_example"));
    QCOMPARE(sources.at(1).path, m_dir->filePath("ce_example/example_types.xml"));
    QCOMPARE(sources.at(2).folder, QString("mods/other"));
    QCOMPARE(sources.at(2).path, m_dir->filePath("mods/other/types.xml"));
}

void TestEconomyCore::failsOnMissingFile() const {
    QVERIFY(!EconomyCore::load(m_dir->path()).has_value());
}

void TestEconomyCore::failsOnInvalidXml() const {
    writeFile("<economycore><ce folder=\"a\"><file name=\"t.xml\" type=\"types\"></ce></economycore>");

    QVERIFY(!EconomyCore::load(m_dir->path()).has_value());
}

void TestEconomyCore::writeFile(const QByteArray &content) const {
    QFile file(m_dir->filePath("cfgeconomycore.xml"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

QTEST_APPLESS_MAIN(TestEconomyCore)
#include "test_economy_core.moc"