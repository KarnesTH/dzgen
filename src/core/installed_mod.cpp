#include "installed_mod.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>

#include <algorithm>

std::expected<QList<InstalledMod>, QString> InstalledMod::scan(const QString &rootPath) {
    static const QRegularExpression modFolder(R"(^([0-9]+|@.+)$)");

    const QDir root(rootPath);
    if (!root.exists()) {
        return std::unexpected(tr("Server folder not found: %1").arg(rootPath));
    }

    QList<InstalledMod> mods;
    for (const QString &folder: root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        if (!modFolder.match(folder).hasMatch()) {
            continue;
        }
        const QDir modRoot(root.filePath(folder));
        const QStringList children = modRoot.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        const bool hasAddons = std::ranges::any_of(children, [](const QString &child) {
            return child.compare("addons", Qt::CaseInsensitive) == 0;
        });
        if (hasAddons) {
            mods.append(read(modRoot.path()));
        }
    }
    return mods;
}

InstalledMod InstalledMod::read(const QString &folderPath) {
    static const QRegularExpression digitsOnly("^[0-9]+$");

    const auto load = [&folderPath](const QString &file) {
        QFile source(QDir(folderPath).filePath(file));
        if (!source.open(QIODevice::ReadOnly)) {
            return QString();
        }
        QByteArray bytes = source.readAll();
        if (bytes.startsWith("\xEF\xBB\xBF")) {
            bytes.remove(0, 3);
        }
        return QString::fromUtf8(bytes);
    };

    const QString modCpp = load("mod.cpp");
    const QString metaCpp = load("meta.cpp");

    InstalledMod mod;
    mod.m_folder = QDir(folderPath).dirName();
    mod.m_workshopName = value(metaCpp, "name");
    mod.m_name = value(modCpp, "name");
    if (mod.m_name.isEmpty()) {
        mod.m_name = mod.m_workshopName.isEmpty() ? mod.m_folder : mod.m_workshopName;
    }
    mod.m_workshopId = value(metaCpp, "publishedid");
    if ((mod.m_workshopId.isEmpty() || mod.m_workshopId == "0") && digitsOnly.match(mod.m_folder).hasMatch()) {
        mod.m_workshopId = mod.m_folder;
    }
    mod.m_serverMod = value(modCpp, "type").compare("servermod", Qt::CaseInsensitive) == 0;
    return mod;
}

QString InstalledMod::folder() const {
    return m_folder;
}

QString InstalledMod::name() const {
    return m_name;
}

QString InstalledMod::workshopName() const {
    return m_workshopName;
}

QString InstalledMod::workshopId() const {
    return m_workshopId;
}

bool InstalledMod::serverMod() const {
    return m_serverMod;
}

bool InstalledMod::matches(const QString &pattern) const {
    const QRegularExpression wildcard(QRegularExpression::anchoredPattern(
                                          QRegularExpression::wildcardToRegularExpression(
                                              pattern, QRegularExpression::UnanchoredWildcardConversion)),
                                      QRegularExpression::CaseInsensitiveOption);
    return std::ranges::any_of(QStringList{m_folder, m_name, m_workshopName, m_workshopId},
                               [&wildcard](const QString &field) {
                                   return !field.isEmpty() && wildcard.match(field).hasMatch();
                               });
}

QString InstalledMod::value(const QString &content, const QString &key) {
    const QRegularExpression line(QString(R"re(^[ \t]*%1[ \t]*=[ \t]*("([^"\r\n]*)"|([^;\r\n]*?))[ \t]*;)re")
                                  .arg(QRegularExpression::escape(key)),
                                  QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = line.match(content);
    if (!match.hasMatch()) {
        return {};
    }
    return match.capturedLength(2) > 0 || match.captured(1).startsWith('"')
               ? match.captured(2)
               : match.captured(3).trimmed();
}
