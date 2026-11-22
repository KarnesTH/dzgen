#include <QDir>
#include <QFile>
#include <QSet>
#include <QTest>
#include <QXmlStreamReader>

namespace {
    class TestTranslations : public QObject {
        Q_OBJECT

    private slots:
        void isComplete_data() const;

        void isComplete() const;

        void languagesMatch() const;

    private:
        /// Reads every message of the file as `context|source`, fails for unfinished, vanished or empty translations.
        static QSet<QString> messages(const QString &language);
    };

    void TestTranslations::isComplete_data() const {
        QTest::addColumn<QString>("language");
        QTest::newRow("de") << "de";
        QTest::newRow("en") << "en";
    }

    void TestTranslations::isComplete() const {
        QFETCH(const QString, language);

        QVERIFY(!messages(language).isEmpty());
    }

    void TestTranslations::languagesMatch() const {
        const QSet<QString> german = messages("de");
        const QSet<QString> english = messages("en");

        QVERIFY2(german - english == QSet<QString>(),
                 qPrintable("Only in dzgen_de.ts: " + QStringList((german - english).values()).join(", ")));
        QVERIFY2(english - german == QSet<QString>(),
                 qPrintable("Only in dzgen_en.ts: " + QStringList((english - german).values()).join(", ")));
    }

    QSet<QString> TestTranslations::messages(const QString &language) {
        QSet<QString> found;
        QFile file(QDir(DZGEN_TRANSLATIONS_DIR).filePath("dzgen_" + language + ".ts"));
        if (!file.open(QIODevice::ReadOnly)) {
            QTest::qFail(qPrintable("Cannot read " + file.fileName()), __FILE__, __LINE__);
            return found;
        }

        QXmlStreamReader xml(&file);
        QString context;
        QString source;
        while (!xml.atEnd()) {
            if (xml.readNext() != QXmlStreamReader::StartElement) {
                continue;
            }
            if (xml.name() == u"name") {
                context = xml.readElementText();
            } else if (xml.name() == u"source") {
                source = xml.readElementText();
            } else if (xml.name() == u"translation") {
                const QString type = xml.attributes().value("type").toString();
                const QString translation = xml.readElementText();
                const QString message = QString("%1: \"%2\"").arg(context, source);
                if (!type.isEmpty() || translation.isEmpty()) {
                    QTest::qFail(
                        qPrintable(
                            QString("%1 in dzgen_%2.ts is %3").arg(message, language, type.isEmpty() ? "empty" : type)),
                        __FILE__, __LINE__);
                    return {};
                }
                found.insert(context + '|' + source);
            }
        }
        if (xml.hasError()) {
            QTest::qFail(qPrintable(xml.errorString()), __FILE__, __LINE__);
            return {};
        }
        return found;
    }
}

QTEST_APPLESS_MAIN(TestTranslations)

#include "test_translations.moc"
