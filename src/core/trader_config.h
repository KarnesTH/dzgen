#pragma once

#include "core/categorizer.h"
#include "core/market_catalog.h"
#include "core/price_calculator.h"

#include <QCoreApplication>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include <expected>
#include <optional>

struct TraderModCategory {
    QString name;
    qsizetype file = 0;
    qsizetype headerLine = 0;
    qsizetype lastLine = 0;
    QStringList classNames;
    QList<int> buyPrices;
};

struct TraderModTrader {
    QString name;
    qsizetype file = 0;
    qsizetype headerLine = 0;
    QList<TraderModCategory> categories;
};

struct TraderModInsertion {
    qsizetype trader = 0;
    QString category;
    QStringList itemLines;
};

class TraderConfig {
    Q_DECLARE_TR_FUNCTIONS(TraderConfig)

public:
    static constexpr auto FileName = "TraderConfig.txt";

    /// Reads TraderConfig.txt in the folder and every file linked with <OpenFile>, in reading order. Comments after
    /// `//` are ignored, reading of a file stops at <FileEnd>. Item lines are `Class, Quantity, Buy, Sell` below a
    /// <Category> of a <Trader>.
    static std::expected<TraderConfig, QString> load(const QString &folderPath);

    QList<TraderModTrader> traders() const;

    /// Returns the path of TraderConfig.txt followed by the paths of all linked files.
    QStringList filePaths() const;

    /// Builds a catalog of all class names and the buy prices above 0 of every category, skipping categories whose
    /// name starts with the ignored prefix and a space. The prices of a category are stored under its own name and
    /// under every template category whose default Trader mod names match it.
    MarketCatalog catalog(const QString &ignoredPrefix) const;

    /// Returns the index of the first trader with a category matching the template category, trying its default Trader
    /// mod names in order.
    std::optional<qsizetype> traderFor(const QString &templateCategory) const;

    /// Returns true when any trader has a category with this name (case-insensitive).
    bool hasCategory(const QString &name) const;

    /// Inserts every category as `<Category> name` with its item lines behind the last category of its trader, in the
    /// file of that category, keeping all other lines and the line endings of the file. With `overwrite` existing
    /// categories of the same name are removed first together with one empty line above them, otherwise they are
    /// refused. With `backup` every changed file is copied to <file>.bak before it is written. Returns the paths of the
    /// changed files.
    std::expected<QStringList, QString> write(const QList<TraderModInsertion> &insertions, bool overwrite,
                                              bool backup = true) const;

    /// Returns W for Weapons, M for Magazines, 1 for Ammo (priced per round), VNK for Cars and * otherwise.
    static QString quantityOf(const QString &category);

    /// Returns one `Class, Quantity, Buy, Sell` line per base and variant of every group, with the max price as buy
    /// and the min price as sell value.
    static QStringList itemLines(const ItemCategory &category, const QList<PricedGroup> &groups);

    /// Returns the template category followed by the category names the default Trader mod config uses for it.
    static QStringList templateNames(const QString &templateCategory);

private:
    struct File {
        QString path;
        QStringList lines;
        QString newline;
        bool bom = false;
        bool trailingNewline = false;
    };

    TraderConfig() = default;

    /// Reads one file into m_files and parses its lines, following <OpenFile> links that were not read yet.
    std::expected<void, QString> read(const QString &folderPath, const QString &fileName, QStringList &visited);

    /// Returns true when the normalized category name equals the normalized template category or one of its names.
    static bool matches(const QString &categoryName, const QString &templateCategory);

    QList<File> m_files;
    QList<TraderModTrader> m_traders;
};
