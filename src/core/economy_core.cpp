#include "economy_core.h"

#include <QDir>
#include <QFile>
#include <QXmlStreamReader>

std::expected<EconomyCore, QString> EconomyCore::load(const QString &missionPath) {
    const QDir mission(missionPath);
    const QString path = mission.filePath("cfgeconomycore.xml");

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(QString("Cannot read %1: %2").arg(path, file.errorString()));
    }

    QList<TypesSource> sources{{"db", mission.filePath("db/types.xml")}};
    QXmlStreamReader xml(&file);

    if (!xml.readNextStartElement() || xml.name() != u"economycore") {
        return std::unexpected(QString("%1 has no economycore root element").arg(path));
    }

    while (xml.readNextStartElement()) {
        if (xml.name() != u"ce") {
            xml.skipCurrentElement();
            continue;
        }

        const QString folder = xml.attributes().value("folder").toString();
        while (xml.readNextStartElement()) {
            const auto attributes = xml.attributes();
            if (xml.name() == u"file" && attributes.value("type") == u"types") {
                const QString name = attributes.value("name").toString();
                sources.append({folder, mission.filePath(folder + "/" + name)});
            }
            xml.skipCurrentElement();
        }
    }

    if (xml.hasError()) {
        return std::unexpected(QString("%1, line %2: %3").arg(path).arg(xml.lineNumber()).arg(xml.errorString()));
    }

    return EconomyCore(sources);
}

QList<TypesSource> EconomyCore::typesSources() const {
    return m_typesSources;
}

EconomyCore::EconomyCore(const QList<TypesSource> &typesSources)
    : m_typesSources(typesSources) {
}