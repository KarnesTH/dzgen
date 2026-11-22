#include "trader_plus_config.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>

#include <algorithm>

namespace {
    QJsonArray removed(const QJsonArray &names, const QSet<QString> &lowerNames) {
        QJsonArray kept;
        for (const QJsonValue &name: names) {
            if (!lowerNames.contains(name.toString().toLower())) {
                kept.append(name);
            }
        }
        return kept;
    }
}

std::expected<TraderPlusConfig, QString> TraderPlusConfig::load(const QString &folderPath) {
    const auto general = readObject(QDir(folderPath).filePath(GeneralFileName));
    if (!general) {
        return std::unexpected(general.error());
    }

    TraderPlusConfig config;
    config.m_folderPath = folderPath;
    for (const QJsonValue &value: general->value("Traders").toArray()) {
        const QJsonObject trader = value.toObject();
        config.m_traders.append({
            trader.value("Id").toInt(), trader.value("GivenName").toString(), trader.value("Role").toString()
        });
    }
    std::ranges::sort(config.m_traders, {}, &TraderPlusTrader::id);

    for (const auto &[name, target]: {
             std::pair{PriceFileName, &config.m_price}, std::pair{IdsFileName, &config.m_ids}
         }) {
        const QString path = QDir(folderPath).filePath(name);
        if (!QFile::exists(path)) {
            continue;
        }
        const auto object = readObject(path);
        if (!object) {
            return std::unexpected(object.error());
        }
        *target = *object;
    }
    return config;
}

QList<TraderPlusTrader> TraderPlusConfig::traders() const {
    return m_traders;
}

MarketCatalog TraderPlusConfig::catalog(const QString &ignoredPrefix) const {
    QSet<QString> classNames;
    QHash<QString, QList<int> > prices;
    for (const QJsonValue &value: m_price.value("TraderCategories").toArray()) {
        const QJsonObject category = value.toObject();
        const QString name = category.value("CategoryName").toString();
        if (!ignoredPrefix.isEmpty() && name.startsWith(ignoredPrefix + " ", Qt::CaseInsensitive)) {
            continue;
        }
        for (const QJsonValue &product: category.value("Products").toArray()) {
            const QStringList fields = product.toString().split(',');
            classNames.insert(fields.at(0).trimmed().toLower());
            if (fields.size() > 4) {
                if (const int buy = fields.at(4).trimmed().toInt(); buy > 0) {
                    prices[name].append(buy);
                }
            }
        }
    }
    return MarketCatalog::create(classNames, prices);
}

std::optional<int> TraderPlusConfig::traderFor(const QString &templateCategory) const {
    if (templateCategory.isEmpty()) {
        return std::nullopt;
    }
    const QJsonArray ids = m_ids.value("IDs").toArray();
    for (qsizetype index = 0; index < ids.size(); ++index) {
        const QJsonObject entry = ids.at(index).toObject();
        for (const QJsonValue &category: entry.value("Categories").toArray()) {
            if (Categorizer::normalized(category.toString()) == Categorizer::normalized(templateCategory)) {
                return entry.contains("Id") ? entry.value("Id").toInt() : static_cast<int>(index);
            }
        }
    }
    return std::nullopt;
}

qsizetype TraderPlusConfig::categoryCount() const {
    return m_price.value("TraderCategories").toArray().size();
}

bool TraderPlusConfig::hasCategory(const QString &name) const {
    for (const QJsonValue &value: m_price.value("TraderCategories").toArray()) {
        if (value.toObject().value("CategoryName").toString().compare(name, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}

std::expected<QStringList, QString> TraderPlusConfig::write(const QList<TraderPlusInsertion> &insertions,
                                                            bool overwrite, bool backup) const {
    QSet<QString> names;
    for (const TraderPlusInsertion &insertion: insertions) {
        if (hasCategory(insertion.category) && !overwrite) {
            return std::unexpected(tr("Category %1 already exists").arg(insertion.category));
        }
        names.insert(insertion.category.toLower());
    }

    QJsonObject price = m_price;
    for (const auto &[key, value]: {
             std::pair{"Version", QJsonValue("")}, std::pair{"EnableAutoCalculation", QJsonValue(0)},
             std::pair{"EnableAutoDestockAtRestart", QJsonValue(0)},
             std::pair{"EnableDefaultTraderStock", QJsonValue(0)}
         }) {
        if (!price.contains(key)) {
            price.insert(key, value);
        }
    }
    QJsonArray categories;
    for (const QJsonValue &value: price.value("TraderCategories").toArray()) {
        if (!names.contains(value.toObject().value("CategoryName").toString().toLower())) {
            categories.append(value);
        }
    }
    for (const TraderPlusInsertion &insertion: insertions) {
        categories.append(QJsonObject{
            {"CategoryName", insertion.category},
            {"Products", QJsonArray::fromStringList(insertion.products)}
        });
    }
    price.insert("TraderCategories", categories);

    QJsonObject ids = m_ids;
    if (!ids.contains("Version")) {
        ids.insert("Version", "");
    }
    QJsonArray entries = ids.value("IDs").toArray();
    const int highest = m_traders.isEmpty() ? -1 : m_traders.last().id;
    for (int id = static_cast<int>(entries.size()); id <= highest; ++id) {
        entries.append(QJsonObject{
            {"Id", id}, {"Categories", QJsonArray()}, {"LicencesRequired", QJsonArray()},
            {"CurrenciesAccepted", QJsonArray()}
        });
    }
    for (qsizetype index = 0; index < entries.size(); ++index) {
        QJsonObject entry = entries.at(index).toObject();
        const int id = entry.contains("Id") ? entry.value("Id").toInt() : static_cast<int>(index);
        QJsonArray assigned = removed(entry.value("Categories").toArray(), names);
        for (const TraderPlusInsertion &insertion: insertions) {
            if (insertion.trader == id) {
                assigned.append(insertion.category);
            }
        }
        entry.insert("Categories", assigned);
        entries[index] = entry;
    }
    ids.insert("IDs", entries);

    QDir().mkpath(m_folderPath);
    const QString pricePath = QDir(m_folderPath).filePath(PriceFileName);
    const QString idsPath = QDir(m_folderPath).filePath(IdsFileName);
    if (const auto saved = save(pricePath, render(price) + "\n", backup); !saved) {
        return std::unexpected(saved.error());
    }
    if (const auto saved = save(idsPath, render(ids) + "\n", backup); !saved) {
        return std::unexpected(saved.error());
    }
    return QStringList{pricePath, idsPath};
}

int TraderPlusConfig::tradeQuantityOf(const QString &category) {
    if (category == u"Ammo") {
        return -1;
    }
    if (category == u"Magazines") {
        return 0;
    }
    return 1;
}

QStringList TraderPlusConfig::products(const ItemCategory &category, const QList<PricedGroup> &groups) {
    const QString quantity = QString::number(tradeQuantityOf(category.name));
    QStringList lines;
    for (const PricedGroup &priced: groups) {
        QList<TypeEntry> entries{priced.group.base};
        entries.append(priced.group.variants);
        for (const TypeEntry &entry: entries) {
            lines.append(QString("%1,1,-1,%2,%3,%4").arg(entry.name, quantity, QString::number(priced.maxPrice),
                                                         QString::number(priced.minPrice)));
        }
    }
    return lines;
}

QString TraderPlusConfig::render(const QJsonValue &value, int depth) {
    static const QStringList order{
        "Version", "EnableAutoCalculation", "EnableAutoDestockAtRestart",
        "EnableDefaultTraderStock", "TraderCategories", "CategoryName", "Products", "IDs",
        "Id", "Categories", "LicencesRequired", "CurrenciesAccepted"
    };
    const QString indent(4 * (depth + 1), ' ');
    const QString closing(4 * depth, ' ');

    if (value.isObject()) {
        const QJsonObject object = value.toObject();
        QStringList keys = object.keys();
        std::ranges::stable_sort(keys, [](const QString &left, const QString &right) {
            const qsizetype leftIndex = order.indexOf(left);
            const qsizetype rightIndex = order.indexOf(right);
            if (leftIndex != rightIndex) {
                return (leftIndex < 0 ? order.size() : leftIndex) < (rightIndex < 0 ? order.size() : rightIndex);
            }
            return left < right;
        });
        if (keys.isEmpty()) {
            return "{}";
        }
        QStringList members;
        for (const QString &key: keys) {
            members.append(indent + render(key) + ": " + render(object.value(key), depth + 1));
        }
        return "{\n" + members.join(",\n") + "\n" + closing + "}";
    }
    if (value.isArray()) {
        const QJsonArray array = value.toArray();
        if (array.isEmpty()) {
            return "[]";
        }
        QStringList items;
        for (const QJsonValue &item: array) {
            items.append(indent + render(item, depth + 1));
        }
        return "[\n" + items.join(",\n") + "\n" + closing + "]";
    }
    const QByteArray compact = QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
    return QString::fromUtf8(compact.mid(1, compact.size() - 2));
}

std::expected<QJsonObject, QString> TraderPlusConfig::readObject(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(tr("Cannot read %1: %2").arg(path, file.errorString()));
    }
    QByteArray content = file.readAll();
    if (content.startsWith("\xEF\xBB\xBF")) {
        content.remove(0, 3);
    }
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(content, &error);
    if (error.error != QJsonParseError::NoError) {
        return std::unexpected(tr("%1, offset %2: %3").arg(path).arg(error.offset).arg(error.errorString()));
    }
    return document.object();
}

std::expected<void, QString> TraderPlusConfig::save(const QString &path, const QString &content, bool backup) {
    if (backup && QFile::exists(path)) {
        const QString backup = path + ".bak";
        QFile::remove(backup);
        if (!QFile::copy(path, backup)) {
            return std::unexpected(tr("Cannot create the backup %1").arg(backup));
        }
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return std::unexpected(tr("Cannot write %1: %2").arg(path, file.errorString()));
    }
    file.write(content.toUtf8());
    return {};
}
