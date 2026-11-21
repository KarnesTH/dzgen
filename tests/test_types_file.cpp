#include "core/types_file.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {
class TestTypesFile : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void readsCompleteEntry() const;
    void readsEntryWithoutNominalAndCategory() const;
    void keepsZeroNominal() const;
    void ignoresInvalidNominal() const;
    void readsCraftedFlag() const;
    void failsOnWrongRoot() const;
    void failsOnInvalidXml() const;

private:
    QString writeFile(const QByteArray &content) const;

    std::unique_ptr<QTemporaryDir> m_dir;
};
}

void TestTypesFile::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
}

void TestTypesFile::cleanup() {
    m_dir.reset();
}

void TestTypesFile::readsCompleteEntry() const {
    const QString path = writeFile(R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<types>
    <type name="TTC_KAC">
        <nominal>6</nominal>
        <lifetime>10800</lifetime>
        <restock>1800</restock>
        <min>4</min>
        <quantmin>-1</quantmin>
        <quantmax>-1</quantmax>
        <cost>100</cost>
        <flags count_in_cargo="0" count_in_hoarder="0" count_in_map="1" count_in_player="0" crafted="0" deloot="0" />
        <category name="weapons" />
        <usage name="Military" />
        <value name="Tier3" />
        <value name="Tier4" />
    </type>
</types>
)");

    const auto types = TypesFile::load(path);

    QVERIFY2(types.has_value(), qPrintable(types ? QString() : types.error()));
    QCOMPARE(types->entries().size(), 1);
    const TypeEntry entry = types->entries().first();
    QCOMPARE(entry.name, QString("TTC_KAC"));
    QCOMPARE(entry.category, QString("weapons"));
    QCOMPARE(entry.nominal, std::optional<int>(6));
    QCOMPARE(entry.tiers, QStringList({"Tier3", "Tier4"}));
    QVERIFY(!entry.crafted);
}

void TestTypesFile::readsEntryWithoutNominalAndCategory() const {
    const QString path = writeFile(R"(<types>
    <type name="TTC_AKMod">
        <lifetime>10800</lifetime>
        <flags count_in_cargo="0" count_in_hoarder="0" count_in_map="0" count_in_player="0" crafted="0" deloot="0" />
    </type>
</types>
)");

    const auto types = TypesFile::load(path);

    QVERIFY(types.has_value());
    QCOMPARE(types->entries().size(), 1);
    const TypeEntry entry = types->entries().first();
    QCOMPARE(entry.name, QString("TTC_AKMod"));
    QCOMPARE(entry.category, QString());
    QVERIFY(!entry.nominal.has_value());
    QVERIFY(entry.tiers.isEmpty());
}

void TestTypesFile::keepsZeroNominal() const {
    const QString path = writeFile(R"(<types>
    <type name="MMG_tt_vest_admin">
        <nominal>0</nominal>
        <category name="clothes" />
    </type>
</types>
)");

    const auto types = TypesFile::load(path);

    QVERIFY(types.has_value());
    QCOMPARE(types->entries().size(), 1);
    QCOMPARE(types->entries().first().nominal, std::optional<int>(0));
}

void TestTypesFile::ignoresInvalidNominal() const {
    const QString path = writeFile("<types><type name=\"A\"><nominal>abc</nominal></type></types>");

    const auto types = TypesFile::load(path);

    QVERIFY(types.has_value());
    QCOMPARE(types->entries().size(), 1);
    QVERIFY(!types->entries().first().nominal.has_value());
}

void TestTypesFile::readsCraftedFlag() const {
    const QString path = writeFile(R"(<types>
    <type name="ImprovisedBag">
        <nominal>0</nominal>
        <flags count_in_cargo="0" count_in_hoarder="0" count_in_map="1" count_in_player="0" crafted="1" deloot="0" />
        <category name="containers" />
    </type>
</types>
)");

    const auto types = TypesFile::load(path);

    QVERIFY(types.has_value());
    QCOMPARE(types->entries().size(), 1);
    QVERIFY(types->entries().first().crafted);
    QCOMPARE(types->entries().first().category, QString("containers"));
}

void TestTypesFile::failsOnWrongRoot() const {
    const QString path = writeFile("<economycore></economycore>");

    QVERIFY(!TypesFile::load(path).has_value());
}

void TestTypesFile::failsOnInvalidXml() const {
    const QString path = writeFile("<types><type name=\"A\"></types>");

    QVERIFY(!TypesFile::load(path).has_value());
}

QString TestTypesFile::writeFile(const QByteArray &content) const {
    const QString path = m_dir->filePath("types.xml");
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(content);
    }
    return path;
}

QTEST_APPLESS_MAIN(TestTypesFile)
#include "test_types_file.moc"