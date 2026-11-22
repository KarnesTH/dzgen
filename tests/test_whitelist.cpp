#include "core/whitelist.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {
    const QString FirstGuid = "WZp_byq7TJ985mzZG0hKuPk86Hve32JiIAxUJDAAmQE=";
    const QString SecondGuid = "aCmkbGGjbvoEOXGJd7ayb9tbbk1JaGudM2p8oG7rLwg=";

    class TestWhitelist : public QObject {
        Q_OBJECT

    private slots:
        void init();

        void cleanup();

        void findsEntryWithComment() const;

        void ignoresCommentedEntry() const;

        void addsEntry() const;

        void addsEntryWithComment() const;

        void skipsDuplicate() const;

        void rejectsInvalidGuid() const;

        void removesEntry() const;

        void keepsWindowsLineEndings() const;

        void failsOnMissingFile() const;

        void listsEntries() const;

    private:
        QString path() const;

        void writeFile(const QByteArray &content) const;

        QByteArray readFile() const;

        std::unique_ptr<QTemporaryDir> m_dir;
    };
}

void TestWhitelist::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
}

void TestWhitelist::cleanup() {
    m_dir.reset();
}

void TestWhitelist::listsEntries() const {
    writeFile(
        "// header\n" + FirstGuid.toUtf8() + "\t//Player\n//" + SecondGuid.toUtf8() + "\n" + SecondGuid.toUtf8() +
        "\n");

    const auto whitelist = Whitelist::load(path());

    QVERIFY(whitelist.has_value());
    const QList<WhitelistEntry> entries = whitelist->entries();
    QCOMPARE(entries.size(), 2);
    QCOMPARE(entries.at(0).guid, FirstGuid);
    QCOMPARE(entries.at(0).comment, QString("Player"));
    QCOMPARE(entries.at(1).guid, SecondGuid);
    QVERIFY(entries.at(1).comment.isEmpty());
}

void TestWhitelist::findsEntryWithComment() const {
    writeFile(FirstGuid.toUtf8() + "\t//Player\n");

    const auto whitelist = Whitelist::load(path());

    QVERIFY(whitelist.has_value());
    QVERIFY(whitelist->contains(FirstGuid));
}

void TestWhitelist::ignoresCommentedEntry() const {
    writeFile("//" + FirstGuid.toUtf8() + "\n");

    const auto whitelist = Whitelist::load(path());

    QVERIFY(whitelist.has_value());
    QVERIFY(!whitelist->contains(FirstGuid));
}

void TestWhitelist::addsEntry() const {
    writeFile("// header\n");

    auto whitelist = Whitelist::load(path());
    QVERIFY(whitelist.has_value());

    QVERIFY(whitelist->add(FirstGuid).has_value());
    QCOMPARE(readFile(), "// header\n" + FirstGuid.toUtf8() + "\n");
}

void TestWhitelist::addsEntryWithComment() const {
    writeFile("// header");

    auto whitelist = Whitelist::load(path());
    QVERIFY(whitelist.has_value());

    QVERIFY(whitelist->add(FirstGuid, "Player").has_value());
    QCOMPARE(readFile(), "// header\n" + FirstGuid.toUtf8() + "\t//Player\n");
}

void TestWhitelist::skipsDuplicate() const {
    const QByteArray content = FirstGuid.toUtf8() + "\t//Player\n";
    writeFile(content);

    auto whitelist = Whitelist::load(path());
    QVERIFY(whitelist.has_value());

    QVERIFY(whitelist->add(FirstGuid).has_value());
    QCOMPARE(readFile(), content);
}

void TestWhitelist::rejectsInvalidGuid() const {
    writeFile("");

    auto whitelist = Whitelist::load(path());
    QVERIFY(whitelist.has_value());

    QVERIFY(!whitelist->add("76561190000000001").has_value());
    QCOMPARE(readFile(), QByteArray());
}

void TestWhitelist::removesEntry() const {
    writeFile(
        "// header\n//" + FirstGuid.toUtf8() + "\n" + FirstGuid.toUtf8() + "\t//Player\n" + SecondGuid.toUtf8() + "\n");

    auto whitelist = Whitelist::load(path());
    QVERIFY(whitelist.has_value());

    QVERIFY(whitelist->remove(FirstGuid).has_value());
    QCOMPARE(readFile(), "// header\n//" + FirstGuid.toUtf8() + "\n" + SecondGuid.toUtf8() + "\n");
}

void TestWhitelist::keepsWindowsLineEndings() const {
    writeFile("// header\r\n" + SecondGuid.toUtf8() + "\r\n");

    auto whitelist = Whitelist::load(path());
    QVERIFY(whitelist.has_value());

    QVERIFY(whitelist->add(FirstGuid).has_value());
    QCOMPARE(readFile(), "// header\r\n" + SecondGuid.toUtf8() + "\r\n" + FirstGuid.toUtf8() + "\r\n");
}

void TestWhitelist::failsOnMissingFile() const {
    QVERIFY(!Whitelist::load(path()).has_value());
}

QString TestWhitelist::path() const {
    return m_dir->filePath("whitelist.txt");
}

void TestWhitelist::writeFile(const QByteArray &content) const {
    QFile file(path());
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

QByteArray TestWhitelist::readFile() const {
    QFile file(path());
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

QTEST_APPLESS_MAIN(TestWhitelist)
#include "test_whitelist.moc"
