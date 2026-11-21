#include "expansion_market_writer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>

namespace {
std::expected<QString, QString> readText(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(QString("Cannot read %1: %2").arg(path, file.errorString()));
    }
    QByteArray content = file.readAll();
    if (content.startsWith("\xEF\xBB\xBF")) {
        content.remove(0, 3);
    }
    return QString::fromUtf8(content);
}

std::expected<void, QString> writeText(const QString &path, const QString &content) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return std::unexpected(QString("Cannot write %1: %2").arg(path, file.errorString()));
    }
    file.write(content.toUtf8());
    if (!file.commit()) {
        return std::unexpected(QString("Cannot save %1: %2").arg(path, file.errorString()));
    }
    return {};
}
}

ExpansionMarketWriter::ExpansionMarketWriter(const QString &profilesPath, const QString &prefix)
    : m_marketPath(QDir(profilesPath).filePath("ExpansionMod/Market")),
      m_tradersPath(QDir(profilesPath).filePath("ExpansionMod/Traders")),
      m_prefix(prefix) {
}

QString ExpansionMarketWriter::marketName(const ItemCategory &category) const {
    return m_prefix + "_" + category.name;
}

std::expected<QString, QString> ExpansionMarketWriter::writeCategory(const ItemCategory &category,
                                                                     const QList<PricedGroup> &groups,
                                                                     bool overwrite) const {
    const QString path = QDir(m_marketPath).filePath(marketName(category) + ".json");
    if (!overwrite && QFile::exists(path)) {
        return std::unexpected(QString("%1 already exists").arg(path));
    }

    const QString displayName = m_prefix + " " + QString(category.name).replace('_', ' ');
    if (const auto written = writeText(path, render(displayName, groups)); !written) {
        return std::unexpected(written.error());
    }
    return path;
}

std::expected<QList<TraderAssignment>, QString> ExpansionMarketWriter::assignToTraders(
    const QList<ItemCategory> &categories) const {
    const QDir traders(m_tradersPath);
    if (!traders.exists()) {
        return std::unexpected(QString("Trader folder %1 does not exist").arg(m_tradersPath));
    }

    QList<TraderAssignment> assignments;
    for (const QString &fileName : traders.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        const QString path = traders.filePath(fileName);
        const auto content = readText(path);
        if (!content) {
            return std::unexpected(content.error());
        }

        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(content->toUtf8(), &error);
        if (error.error != QJsonParseError::NoError) {
            return std::unexpected(QString("%1, offset %2: %3").arg(path).arg(error.offset).arg(error.errorString()));
        }

        QHash<QString, QString> modes;
        for (const QJsonValue &value : document.object().value("Categories").toArray()) {
            const QString entry = value.toString();
            modes.insert(entry.section(':', 0, 0), entry.contains(':') ? ":" + entry.section(':', 1) : QString());
        }

        QStringList added;
        for (const ItemCategory &category : categories) {
            const QString name = marketName(category);
            if (category.templateCategory.isEmpty() || !modes.contains(category.templateCategory) ||
                modes.contains(name)) {
                continue;
            }
            added.append(name + modes.value(category.templateCategory));
        }
        if (added.isEmpty()) {
            continue;
        }

        const auto updated = appendCategories(*content, added);
        if (!updated) {
            return std::unexpected(QString("%1 has no Categories array").arg(path));
        }
        if (const auto written = writeText(path, *updated); !written) {
            return std::unexpected(written.error());
        }
        assignments.append({QFileInfo(fileName).completeBaseName(), added});
    }
    return assignments;
}

QString ExpansionMarketWriter::render(const QString &displayName, const QList<PricedGroup> &groups) {
    QStringList items;
    for (const PricedGroup &priced : groups) {
        QStringList variants;
        for (const TypeEntry &variant : priced.group.variants) {
            variants.append(quoted(variant.name.toLower()));
        }
        const QString variantList = variants.isEmpty()
                                        ? "[]"
                                        : "[\n                " + variants.join(",\n                ") + "\n            ]";

        items.append(QString("        {\n"
                             "            \"ClassName\": %1,\n"
                             "            \"MaxPriceThreshold\": %2,\n"
                             "            \"MinPriceThreshold\": %3,\n"
                             "            \"SellPricePercent\": -1.0,\n"
                             "            \"MaxStockThreshold\": 100,\n"
                             "            \"MinStockThreshold\": 1,\n"
                             "            \"QuantityPercent\": -1,\n"
                             "            \"SpawnAttachments\": [],\n"
                             "            \"Variants\": %4\n"
                             "        }")
                         .arg(quoted(priced.group.base.name.toLower()))
                         .arg(priced.maxPrice)
                         .arg(priced.minPrice)
                         .arg(variantList));
    }

    return QString("{\n"
                   "    \"m_Version\": 12,\n"
                   "    \"DisplayName\": %1,\n"
                   "    \"Icon\": \"Deliver\",\n"
                   "    \"Color\": \"FBFCFEFF\",\n"
                   "    \"IsExchange\": 0,\n"
                   "    \"InitStockPercent\": 75.0,\n"
                   "    \"Items\": %2\n"
                   "}")
        .arg(quoted(displayName))
        .arg(items.isEmpty() ? "[]" : "[\n" + items.join(",\n") + "\n    ]");
}

std::optional<QString> ExpansionMarketWriter::appendCategories(const QString &content, const QStringList &names) {
    static const QRegularExpression start(R"re("Categories"\s*:\s*\[)re");
    const QRegularExpressionMatch match = start.match(content);
    if (!match.hasMatch()) {
        return std::nullopt;
    }

    const qsizetype open = match.capturedEnd();
    const qsizetype close = content.indexOf(']', open);
    if (close < 0) {
        return std::nullopt;
    }

    const QString newline = content.contains("\r\n") ? "\r\n" : "\n";
    const qsizetype lineStart = content.lastIndexOf('\n', match.capturedStart()) + 1;
    QString outerIndent;
    while (lineStart + outerIndent.size() < content.size() && content.at(lineStart + outerIndent.size()) == ' ') {
        outerIndent += ' ';
    }
    const QString indent = outerIndent + "    ";

    QStringList entries;
    for (const QString &name : names) {
        entries.append(indent + quoted(name));
    }

    QString result = content;
    const QString inner = content.mid(open, close - open);
    if (inner.trimmed().isEmpty()) {
        result.replace(open, close - open, newline + entries.join("," + newline) + newline + outerIndent);
        return result;
    }

    qsizetype last = close - 1;
    while (last > open && content.at(last).isSpace()) {
        --last;
    }
    result.insert(last + 1, "," + newline + entries.join("," + newline));
    return result;
}

QString ExpansionMarketWriter::quoted(const QString &text) {
    QString escaped = text;
    escaped.replace('\\', "\\\\").replace('"', "\\\"");
    return "\"" + escaped + "\"";
}