#pragma once

#include <QSet>
#include <QString>
#include <expected>

class MarketCatalog {
public:
    /// Reads every .json file in the market folder and collects the lowercase ClassName and Variants of all items.
    static std::expected<MarketCatalog, QString> load(const QString &marketPath);

    /// Compares the class name case-insensitively with all collected names.
    bool contains(const QString &className) const;

    qsizetype size() const;

private:
    explicit MarketCatalog(const QSet<QString> &classNames);

    QSet<QString> m_classNames;
};