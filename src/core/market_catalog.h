#pragma once

#include <QCoreApplication>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <expected>
#include <optional>

class MarketCatalog {
    Q_DECLARE_TR_FUNCTIONS(MarketCatalog)

public:
    /// Reads every .json file in the market folder, collects the lowercase ClassName and Variants of all items and
    /// stores the median MaxPriceThreshold of every file under the file name without extension. Files whose name
    /// starts with the ignored prefix and an underscore (case-insensitive) are skipped.
    static std::expected<MarketCatalog, QString> load(const QString &marketPath, const QString &ignoredPrefix = {});

    /// Creates a catalog from lowercase class names and the prices of every category, stored as median per category.
    static MarketCatalog create(const QSet<QString> &classNames, const QHash<QString, QList<int> > &pricesByCategory);

    /// Compares the class name case-insensitively with all collected names.
    bool contains(const QString &className) const;

    qsizetype size() const;

    /// Returns the median price of the category whose normalized name matches, if it exists and has items.
    std::optional<int> medianMaxPrice(const QString &category) const;

    /// Returns the median of all per-file medians, or no value if no file has items.
    std::optional<int> defaultMaxPrice() const;

    /// Sorts a copy of the values and returns the middle value, or the mean of the two middle values for an even
    /// count, rounded down. Returns no value for an empty list.
    static std::optional<int> median(QList<int> values);

private:
    MarketCatalog(const QSet<QString> &classNames, const QHash<QString, int> &medianPrices);

    QSet<QString> m_classNames;
    QHash<QString, int> m_medianPrices;
};
