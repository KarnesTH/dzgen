#pragma once

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>
#include <expected>
#include <optional>

struct TypeEntry {
    QString name;
    QString category;
    std::optional<int> nominal;
    QStringList tiers;
    bool crafted = false;
};

class TypesFile {
    Q_DECLARE_TR_FUNCTIONS(TypesFile)

public:
    /// Reads every type element of a types.xml with its name attribute, the name of its category child, the value of
    /// its nominal child, the names of its value children and the crafted attribute of its flags child, each only if
    /// present.
    static std::expected<TypesFile, QString> load(const QString &path);

    QList<TypeEntry> entries() const;

private:
    explicit TypesFile(const QList<TypeEntry> &entries);

    QList<TypeEntry> m_entries;
};
