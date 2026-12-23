#include "trader_config.h"

#include <QDir>
#include <QFile>
#include <QMap>
#include <QSet>

#include <algorithm>

namespace {
    const QHash<QString, QStringList> &defaultNames() {
        static const QHash<QString, QStringList> names{
            {"Ammo", {"Ammunition"}},
            {"Ammo_Boxes", {"Ammunition"}},
            {"Muzzles", {"Supressors", "Suppressors", "Compensators"}},
            {"Lights", {"Flashlights", "Fire & Lights"}},
            {"Eyewear", {"Glasses"}},
            {"Hats_And_Hoods", {"Hats & Caps"}},
            {"Shirts_And_TShirts", {"Shirts"}},
            {"Sweaters_And_Hoodies", {"Hoodies & Sweater"}},
            {"Coats_And_Jackets", {"Jackets & Coats"}},
            {"Pants_And_Shorts", {"Pants"}},
            {"Boots_And_Shoes", {"Shoes & Boots"}},
            {"Ghillies", {"Ghillie"}},
            {"Holsters_And_Pouches", {"Holster & Pouches"}},
            {"Belts", {"Belt"}},
            {"Backpacks", {"Bags"}},
            {"Knifes", {"Melee"}},
            {"Melee_Weapons", {"Melee"}},
            {"Cars", {"Vehicles"}},
            {"Food", {"Packaged Food"}},
            {"Tools", {"Tools (small)"}},
            {"Gardening", {"Seeds & Lime"}},
            {"Supplies", {"Hardware Supplies"}},
            {"Containers", {"Hardware Supplies"}},
            {"Furnishings", {"Hardware Supplies"}},
            {"Locks", {"Hardware Supplies"}},
            {"Kits", {"Hardware Supplies"}},
            {"Tents", {"Hardware Supplies"}},
        };
        return names;
    }
}

std::expected<TraderConfig, QString> TraderConfig::load(const QString &folderPath) {
    TraderConfig config;
    QStringList visited;
    if (const auto read = config.read(folderPath, FileName, visited); !read) {
        return std::unexpected(read.error());
    }
    return config;
}

QList<TraderModTrader> TraderConfig::traders() const {
    return m_traders;
}

QStringList TraderConfig::filePaths() const {
    QStringList paths;
    for (const File &file: m_files) {
        paths.append(file.path);
    }
    return paths;
}

MarketCatalog TraderConfig::catalog(const QString &ignoredPrefix) const {
    QSet<QString> classNames;
    QHash<QString, QList<int> > prices;
    for (const TraderModTrader &trader: m_traders) {
        for (const TraderModCategory &category: trader.categories) {
            if (!ignoredPrefix.isEmpty() && category.name.startsWith(ignoredPrefix + " ", Qt::CaseInsensitive)) {
                continue;
            }
            for (const QString &name: category.classNames) {
                classNames.insert(name.toLower());
            }
            prices[category.name].append(category.buyPrices);
            for (const QString &templateCategory: defaultNames().keys()) {
                if (matches(category.name, templateCategory)) {
                    prices[templateCategory].append(category.buyPrices);
                }
            }
        }
    }
    return MarketCatalog::create(classNames, prices);
}

std::optional<qsizetype> TraderConfig::traderFor(const QString &templateCategory) const {
    if (templateCategory.isEmpty()) {
        return std::nullopt;
    }
    for (const QString &name: templateNames(templateCategory)) {
        for (qsizetype index = 0; index < m_traders.size(); ++index) {
            for (const TraderModCategory &category: m_traders.at(index).categories) {
                if (Categorizer::normalized(category.name) == Categorizer::normalized(name)) {
                    return index;
                }
            }
        }
    }
    return std::nullopt;
}

bool TraderConfig::hasCategory(const QString &name) const {
    for (const TraderModTrader &trader: m_traders) {
        for (const TraderModCategory &category: trader.categories) {
            if (category.name.compare(name, Qt::CaseInsensitive) == 0) {
                return true;
            }
        }
    }
    return false;
}

std::expected<QStringList, QString> TraderConfig::write(const QList<TraderModInsertion> &insertions,
                                                        bool overwrite, bool backup) const {
    QHash<qsizetype, QSet<qsizetype> > deleted;
    QSet<QString> removedNames;
    for (const TraderModInsertion &insertion: insertions) {
        for (const TraderModTrader &trader: m_traders) {
            for (const TraderModCategory &category: trader.categories) {
                if (category.name.compare(insertion.category, Qt::CaseInsensitive) != 0) {
                    continue;
                }
                if (!overwrite) {
                    return std::unexpected(tr("Category %1 already exists").arg(category.name));
                }
                const QStringList &lines = m_files.at(category.file).lines;
                qsizetype first = category.headerLine;
                if (first > 0 && lines.at(first - 1).trimmed().isEmpty()) {
                    --first;
                }
                for (qsizetype line = first; line <= category.lastLine; ++line) {
                    deleted[category.file].insert(line);
                }
                removedNames.insert(category.name.toLower());
            }
        }
    }

    QHash<qsizetype, QMap<qsizetype, QStringList> > inserted;
    for (const TraderModInsertion &insertion: insertions) {
        const TraderModTrader &trader = m_traders.at(insertion.trader);
        qsizetype file = trader.file;
        qsizetype anchor = trader.headerLine;
        for (const TraderModCategory &category: trader.categories) {
            if (!removedNames.contains(category.name.toLower())) {
                file = category.file;
                anchor = category.lastLine;
            }
        }
        QStringList &block = inserted[file][anchor];
        block << QString() << "\t<Category> " + insertion.category;
        for (const QString &line: insertion.itemLines) {
            block << "\t\t" + line;
        }
    }

    QList<qsizetype> changed = deleted.keys() + inserted.keys();
    std::ranges::sort(changed);
    changed.erase(std::unique(changed.begin(), changed.end()), changed.end());

    QStringList paths;
    for (const qsizetype index: changed) {
        const File &file = m_files.at(index);
        QStringList lines;
        for (qsizetype line = 0; line < file.lines.size(); ++line) {
            if (!deleted.value(index).contains(line)) {
                lines.append(file.lines.at(line));
            }
            lines.append(inserted.value(index).value(line));
        }

        QString content = lines.join(file.newline);
        if (file.trailingNewline) {
            content += file.newline;
        }
        QByteArray bytes = content.toUtf8();
        if (file.bom) {
            bytes.prepend("\xEF\xBB\xBF");
        }

        if (backup) {
            const QString backupPath = file.path + ".bak";
            QFile::remove(backupPath);
            if (!QFile::copy(file.path, backupPath)) {
                return std::unexpected(tr("Cannot create the backup %1").arg(backupPath));
            }
        }
        QFile output(file.path);
        if (!output.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            return std::unexpected(tr("Cannot write %1: %2").arg(file.path, output.errorString()));
        }
        output.write(bytes);
        paths.append(file.path);
    }
    return paths;
}

QString TraderConfig::quantityOf(const QString &category) {
    if (category == u"Weapons") {
        return "W";
    }
    if (category == u"Magazines") {
        return "M";
    }
    if (category == u"Ammo") {
        return "1";
    }
    if (category == u"Cars") {
        return "VNK";
    }
    return "*";
}

QStringList TraderConfig::itemLines(const ItemCategory &category, const QList<PricedGroup> &groups) {
    const QString quantity = quantityOf(category.name);
    QStringList lines;
    for (const PricedGroup &priced: groups) {
        QList<TypeEntry> entries{priced.group.base};
        entries.append(priced.group.variants);
        for (const TypeEntry &entry: entries) {
            lines.append(QString("%1,\t\t%2,\t\t%3,\t\t%4").arg(entry.name, quantity, QString::number(priced.maxPrice),
                                                                QString::number(priced.minPrice)));
        }
    }
    return lines;
}

QStringList TraderConfig::templateNames(const QString &templateCategory) {
    return QStringList{templateCategory} + defaultNames().value(templateCategory);
}

std::expected<void, QString> TraderConfig::read(const QString &folderPath, const QString &fileName,
                                                QStringList &visited) {
    const QString path = QDir(folderPath).filePath(fileName);
    if (visited.contains(path)) {
        return {};
    }
    visited.append(path);

    QFile input(path);
    if (!input.open(QIODevice::ReadOnly)) {
        return std::unexpected(tr("Cannot read %1: %2").arg(path, input.errorString()));
    }
    QByteArray bytes = input.readAll();
    File file;
    file.path = path;
    file.bom = bytes.startsWith("\xEF\xBB\xBF");
    if (file.bom) {
        bytes.remove(0, 3);
    }
    QString content = QString::fromUtf8(bytes);
    file.newline = content.contains("\r\n") ? "\r\n" : "\n";
    file.trailingNewline = content.endsWith('\n');
    if (file.trailingNewline) {
        content.chop(1);
    }
    file.lines = content.split('\n');
    for (QString &line: file.lines) {
        if (line.endsWith('\r')) {
            line.chop(1);
        }
    }
    const qsizetype index = m_files.size();
    m_files.append(file);

    for (qsizetype number = 0; number < file.lines.size(); ++number) {
        QString line = file.lines.at(number);
        if (const qsizetype comment = line.indexOf("//"); comment >= 0) {
            line.truncate(comment);
        }
        line = line.trimmed();
        if (line.isEmpty()) {
            continue;
        }
        if (line.startsWith("<FileEnd>", Qt::CaseInsensitive)) {
            break;
        }
        if (line.startsWith("<OpenFile>", Qt::CaseInsensitive)) {
            if (const auto linked = read(folderPath, line.mid(10).trimmed(), visited); !linked) {
                return linked;
            }
            continue;
        }
        if (line.startsWith("<Trader>", Qt::CaseInsensitive)) {
            m_traders.append({line.mid(8).trimmed(), index, number, {}});
            continue;
        }
        if (line.startsWith("<Category>", Qt::CaseInsensitive)) {
            if (!m_traders.isEmpty()) {
                m_traders.last().categories.append({line.mid(10).trimmed(), index, number, number, {}, {}});
            }
            continue;
        }
        if (line.startsWith('<') || m_traders.isEmpty() || m_traders.last().categories.isEmpty()) {
            continue;
        }
        TraderModCategory &category = m_traders.last().categories.last();
        if (category.file != index) {
            continue;
        }
        const QStringList fields = line.split(',');
        if (fields.size() < 4) {
            continue;
        }
        category.classNames.append(fields.at(0).trimmed());
        if (const int buy = fields.at(2).trimmed().toInt(); buy > 0) {
            category.buyPrices.append(buy);
        }
        category.lastLine = number;
    }
    return {};
}

bool TraderConfig::matches(const QString &categoryName, const QString &templateCategory) {
    const QString normalized = Categorizer::normalized(categoryName);
    for (const QString &name: templateNames(templateCategory)) {
        if (Categorizer::normalized(name) == normalized) {
            return true;
        }
    }
    return false;
}
