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
    void readsEntries() const;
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

void TestTypesFile::readsEntries() const {
    const QString path = writeFile(R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<types>
    <!-- Weapons -->
    <type name="ExampleRifle">
        <nominal>5</nominal>
        <lifetime>14400</lifetime>
        <flags count_in_cargo="0" count_in_hoarder="0" count_in_map="1" count_in_player="0" crafted="0" deloot="0"/>
        <category name="weapons"/>
        <usage name="Military"/>
        <value name="Tier3"/>
    </type>
    <type name="ExampleWheel">
        <nominal>0</nominal>
    </type>
</types>
)");

    const auto types = TypesFile::load(path);

    QVERIFY2(types.has_value(), qPrintable(types ? QString() : types.error()));
    const QList<TypeEntry> entries = types->entries();
    QCOMPARE(entries.size(), 2);
    QCOMPARE(entries.at(0).name, QString("ExampleRifle"));
    QCOMPARE(entries.at(0).category, QString("weapons"));
    QCOMPARE(entries.at(1).name, QString("ExampleWheel"));
    QCOMPARE(entries.at(1).category, QString());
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