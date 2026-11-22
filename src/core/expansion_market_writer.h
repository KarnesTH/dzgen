#pragma once

#include "core/categorizer.h"
#include "core/price_calculator.h"

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>
#include <expected>

struct TraderAssignment {
    QString trader;
    QStringList categories;
};

class ExpansionMarketWriter {
    Q_DECLARE_TR_FUNCTIONS(ExpansionMarketWriter)

public:
    /// Uses profiles/ExpansionMod/Market and profiles/ExpansionMod/Traders below the given profiles folder.
    ExpansionMarketWriter(const QString &profilesPath, const QString &prefix);

    /// Returns the market file name of a category: prefix, underscore and category name.
    QString marketName(const ItemCategory &category) const;

    /// Writes the category as <prefix>_<category>.json into the market folder in Expansion's own layout and key order.
    /// Refuses to replace an existing file unless overwrite is true. Returns the path of the written file.
    std::expected<QString, QString> writeCategory(const ItemCategory &category, const QList<PricedGroup> &groups,
                                                  bool overwrite) const;

    /// Adds every category to each trader file that lists its template category, with the same trader mode suffix.
    /// Categories with an empty template or an existing entry are skipped. Returns the changed traders.
    std::expected<QList<TraderAssignment>, QString> assignToTraders(const QList<ItemCategory> &categories) const;

    /// Renders a market category file with 4-space indentation, LF line endings and no trailing newline.
    static QString render(const QString &displayName, const QList<PricedGroup> &groups);

    /// Inserts the names as new entries at the end of the "Categories" array and keeps the rest of the text as it is.
    /// Returns no value if the text has no "Categories" array.
    static std::optional<QString> appendCategories(const QString &content, const QStringList &names);

private:
    /// Quotes a string as a JSON string literal.
    static QString quoted(const QString &text);

    QString m_marketPath;
    QString m_tradersPath;
    QString m_prefix;
};
