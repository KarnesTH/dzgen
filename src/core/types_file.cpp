#include "types_file.h"

#include <QFile>
#include <QXmlStreamReader>

std::expected<TypesFile, QString> TypesFile::load(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(QString("Cannot read %1: %2").arg(path, file.errorString()));
    }

    QList<TypeEntry> entries;
    QXmlStreamReader xml(&file);

    if (!xml.readNextStartElement() || xml.name() != u"types") {
        return std::unexpected(QString("%1 has no types root element").arg(path));
    }

    while (xml.readNextStartElement()) {
        if (xml.name() != u"type") {
            xml.skipCurrentElement();
            continue;
        }

        TypeEntry entry{xml.attributes().value("name").toString(), {}, {}, {}};
        while (xml.readNextStartElement()) {
            if (xml.name() == u"category") {
                entry.category = xml.attributes().value("name").toString();
                xml.skipCurrentElement();
            } else if (xml.name() == u"value") {
                const QString tier = xml.attributes().value("name").toString();
                if (!tier.isEmpty()) {
                    entry.tiers.append(tier);
                }
                xml.skipCurrentElement();
            } else if (xml.name() == u"flags") {
                entry.crafted = xml.attributes().value("crafted") == u"1";
                xml.skipCurrentElement();
            } else if (xml.name() == u"nominal") {
                bool ok = false;
                const int nominal = xml.readElementText().trimmed().toInt(&ok);
                if (ok) {
                    entry.nominal = nominal;
                }
            } else {
                xml.skipCurrentElement();
            }
        }

        if (!entry.name.isEmpty()) {
            entries.append(entry);
        }
    }

    if (xml.hasError()) {
        return std::unexpected(QString("%1, line %2: %3").arg(path).arg(xml.lineNumber()).arg(xml.errorString()));
    }

    return TypesFile(entries);
}

QList<TypeEntry> TypesFile::entries() const {
    return m_entries;
}

TypesFile::TypesFile(const QList<TypeEntry> &entries)
    : m_entries(entries) {
}