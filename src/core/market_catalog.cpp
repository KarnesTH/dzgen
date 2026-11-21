#include "market_catalog.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

std::expected<MarketCatalog, QString> MarketCatalog::load(const QString &marketPath) {
    const QDir market(marketPath);
    if (!market.exists()) {
        return std::unexpected(QString("Market folder %1 does not exist").arg(marketPath));
    }

    QSet<QString> classNames;
    for (const QString &fileName : market.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        const QString path = market.filePath(fileName);
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            return std::unexpected(QString("Cannot read %1: %2").arg(path, file.errorString()));
        }

        QByteArray content = file.readAll();
        if (content.startsWith("\xEF\xBB\xBF")) {
            content.remove(0, 3);
        }

        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(content, &error);
        if (error.error != QJsonParseError::NoError) {
            return std::unexpected(QString("%1, offset %2: %3").arg(path).arg(error.offset).arg(error.errorString()));
        }

        for (const QJsonValue &item : document.object().value("Items").toArray()) {
            const QJsonObject object = item.toObject();
            classNames.insert(object.value("ClassName").toString().toLower());
            for (const QJsonValue &variant : object.value("Variants").toArray()) {
                classNames.insert(variant.toString().toLower());
            }
        }
    }
    classNames.remove(QString());

    return MarketCatalog(classNames);
}

bool MarketCatalog::contains(const QString &className) const {
    return m_classNames.contains(className.toLower());
}

qsizetype MarketCatalog::size() const {
    return m_classNames.size();
}

MarketCatalog::MarketCatalog(const QSet<QString> &classNames)
    : m_classNames(classNames) {
}