#pragma once

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>
#include <expected>

struct WhitelistEntry {
    QString guid;
    QString comment;
};

class Whitelist {
    Q_DECLARE_TR_FUNCTIONS(Whitelist)

public:
    /// Reads the whitelist file line by line and keeps all lines unchanged in memory, including comments.
    static std::expected<Whitelist, QString> load(const QString &path);

    /// Compares the guid with the part before "//" of every line.
    bool contains(const QString &guid) const;

    /// Returns every uncommented line with a guid, with the text after "//" as comment.
    QList<WhitelistEntry> entries() const;

    /// Appends the guid with an optional "//" comment and saves the file. Does nothing if the guid is already listed.
    std::expected<void, QString> add(const QString &guid, const QString &comment = {});

    /// Removes every uncommented line with this guid and saves the file.
    std::expected<void, QString> remove(const QString &guid);

private:
    Whitelist(const QString &path, const QStringList &lines, const QString &newline, bool trailingNewline);

    /// Returns the trimmed part of the line before "//".
    static QString entryOf(const QString &line);

    /// Joins all lines with the original line ending and writes them atomically.
    std::expected<void, QString> save() const;

    QString m_path;
    QStringList m_lines;
    QString m_newline;
    bool m_trailingNewline;
};
