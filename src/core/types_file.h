#pragma once

#include <QList>
#include <QString>
#include <expected>

struct TypeEntry {
    QString name;
    QString category;
};

class TypesFile {
public:
    /// Reads every type element of a types.xml with its name attribute and the name of its category child, if present.
    static std::expected<TypesFile, QString> load(const QString &path);

    QList<TypeEntry> entries() const;

private:
    explicit TypesFile(const QList<TypeEntry> &entries);

    QList<TypeEntry> m_entries;
};