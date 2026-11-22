#include "whitelist.h"

#include <QFile>
#include <QRegularExpression>
#include <QSaveFile>

std::expected<Whitelist, QString> Whitelist::load(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(tr("Cannot read %1: %2").arg(path, file.errorString()));
    }

    const QString content = QString::fromUtf8(file.readAll());
    const QString newline = content.contains("\r\n") ? "\r\n" : "\n";

    QStringList lines = content.split(newline);
    const bool trailingNewline = !lines.isEmpty() && lines.last().isEmpty();
    if (trailingNewline) {
        lines.removeLast();
    }

    return Whitelist(path, lines, newline, trailingNewline);
}

bool Whitelist::contains(const QString &guid) const {
    for (const QString &line: m_lines) {
        if (entryOf(line) == guid) {
            return true;
        }
    }
    return false;
}

QList<WhitelistEntry> Whitelist::entries() const {
    QList<WhitelistEntry> found;
    for (const QString &line: m_lines) {
        if (const QString guid = entryOf(line); !guid.isEmpty()) {
            found.append({guid, line.section("//", 1).trimmed()});
        }
    }
    return found;
}

std::expected<void, QString> Whitelist::add(const QString &guid, const QString &comment) {
    static const QRegularExpression guidFormat("^[A-Za-z0-9_-]{43}=$");
    if (!guidFormat.match(guid).hasMatch()) {
        return std::unexpected(tr("%1 is not a valid GUID").arg(guid));
    }

    if (contains(guid)) {
        return {};
    }

    m_lines.append(comment.isEmpty() ? guid : QString("%1\t//%2").arg(guid, comment));
    m_trailingNewline = true;
    return save();
}

std::expected<void, QString> Whitelist::remove(const QString &guid) {
    m_lines.removeIf([&guid](const QString &line) { return entryOf(line) == guid; });
    return save();
}

Whitelist::Whitelist(const QString &path, const QStringList &lines, const QString &newline, bool trailingNewline)
    : m_path(path), m_lines(lines), m_newline(newline), m_trailingNewline(trailingNewline) {
}

QString Whitelist::entryOf(const QString &line) {
    return line.section("//", 0, 0).trimmed();
}

std::expected<void, QString> Whitelist::save() const {
    QString content = m_lines.join(m_newline);
    if (m_trailingNewline) {
        content += m_newline;
    }

    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly)) {
        return std::unexpected(tr("Cannot write %1: %2").arg(m_path, file.errorString()));
    }
    file.write(content.toUtf8());
    if (!file.commit()) {
        return std::unexpected(tr("Cannot save %1: %2").arg(m_path, file.errorString()));
    }

    return {};
}
