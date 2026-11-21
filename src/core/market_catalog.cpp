#include "market_catalog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>

std::expected<MarketCatalog, QString> MarketCatalog::load(const QString &marketPath, const QString &ignoredPrefix) {
    const QDir market(marketPath);
    if (!market.exists()) {
        return std::unexpected(QString("Market folder %1 does not exist").arg(marketPath));
    }

    QSet<QString> classNames;
    QHash<QString, int> medianPrices;
    for (const QString &fileName : market.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        if (!ignoredPrefix.isEmpty() && fileName.startsWith(ignoredPrefix + "_", Qt::CaseInsensitive)) {
            continue;
        }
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

        QList<int> prices;
        for (const QJsonValue &item : document.object().value("Items").toArray()) {
            const QJsonObject object = item.toObject();
            classNames.insert(object.value("ClassName").toString().toLower());
            for (const QJsonValue &variant : object.value("Variants").toArray()) {
                classNames.insert(variant.toString().toLower());
            }
            if (object.contains("MaxPriceThreshold")) {
                prices.append(object.value("MaxPriceThreshold").toInt());
            }
        }

        if (const auto price = median(prices)) {
            medianPrices.insert(QFileInfo(fileName).completeBaseName(), *price);
        }
    }
    classNames.remove(QString());

    return MarketCatalog(classNames, medianPrices);
}

bool MarketCatalog::contains(const QString &className) const {
    return m_classNames.contains(className.toLower());
}

qsizetype MarketCatalog::size() const {
    return m_classNames.size();
}

std::optional<int> MarketCatalog::medianMaxPrice(const QString &category) const {
    if (const auto it = m_medianPrices.constFind(category); it != m_medianPrices.cend()) {
        return *it;
    }
    return std::nullopt;
}

std::optional<int> MarketCatalog::defaultMaxPrice() const {
    return median(m_medianPrices.values());
}

std::optional<int> MarketCatalog::median(QList<int> values) {
    if (values.isEmpty()) {
        return std::nullopt;
    }
    std::sort(values.begin(), values.end());
    const qsizetype middle = values.size() / 2;
    if (values.size() % 2 == 1) {
        return values.at(middle);
    }
    return (values.at(middle - 1) + values.at(middle)) / 2;
}

MarketCatalog::MarketCatalog(const QSet<QString> &classNames, const QHash<QString, int> &medianPrices)
    : m_classNames(classNames), m_medianPrices(medianPrices) {
}