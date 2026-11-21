#include "server_directory.h"

#include <QFile>
#include <QRegularExpression>

namespace {
const QString ConfigFileName = "serverDZ.cfg";
const QString WhitelistFileName = "whitelist.txt";
const QString MissionsFolderName = "mpmissions";
const QString ProfilesFolderName = "profiles";
}

std::expected<ServerDirectory, QString> ServerDirectory::open(const QString &rootPath) {
    const QDir root(rootPath);
    if (!root.exists()) {
        return std::unexpected(QString("Folder %1 does not exist").arg(rootPath));
    }

    const QString configPath = root.filePath(ConfigFileName);
    if (!QFile::exists(configPath)) {
        return std::unexpected(QString("%1 is not a DayZ server folder, %2 is missing").arg(rootPath, ConfigFileName));
    }

    const auto missionTemplate = readMissionTemplate(configPath);
    if (!missionTemplate) {
        return std::unexpected(missionTemplate.error());
    }

    const QString missionPath = root.filePath(MissionsFolderName + "/" + *missionTemplate);
    if (!QDir(missionPath).exists()) {
        return std::unexpected(QString("Mission folder %1 from %2 does not exist").arg(missionPath, ConfigFileName));
    }

    return ServerDirectory(root, missionPath);
}

QString ServerDirectory::rootPath() const {
    return m_root.absolutePath();
}

QString ServerDirectory::configPath() const {
    return m_root.filePath(ConfigFileName);
}

QString ServerDirectory::whitelistPath() const {
    return m_root.filePath(WhitelistFileName);
}

QString ServerDirectory::missionPath() const {
    return m_missionPath;
}

QString ServerDirectory::profilesPath() const {
    return m_root.filePath(ProfilesFolderName);
}

QStringList ServerDirectory::modIds() const {
    static const QRegularExpression digitsOnly("^[0-9]+$");

    QStringList ids;
    for (const QString &name : m_root.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (digitsOnly.match(name).hasMatch()) {
            ids.append(name);
        }
    }
    return ids;
}

ServerDirectory::ServerDirectory(const QDir &root, const QString &missionPath)
    : m_root(root), m_missionPath(missionPath) {
}

std::expected<QString, QString> ServerDirectory::readMissionTemplate(const QString &configPath) {
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(QString("Cannot read %1: %2").arg(configPath, file.errorString()));
    }

    static const QRegularExpression templateLine(
        R"re(^[ \t]*template[ \t]*=[ \t]*"([^"\r\n]+)"[ \t]*;)re",
        QRegularExpression::MultilineOption);

    const QRegularExpressionMatch match = templateLine.match(QString::fromUtf8(file.readAll()));
    if (!match.hasMatch()) {
        return std::unexpected(QString("No mission template found in %1").arg(configPath));
    }

    return match.captured(1);
}