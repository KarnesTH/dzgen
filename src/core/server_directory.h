#pragma once

#include <QCoreApplication>
#include <QDir>
#include <QString>
#include <QStringList>
#include <expected>

class ServerDirectory {
    Q_DECLARE_TR_FUNCTIONS(ServerDirectory)

public:
    /// Checks that serverDZ.cfg exists in the root path, reads the mission template from it and checks that the mission folder exists under mpmissions.
    static std::expected<ServerDirectory, QString> open(const QString &rootPath);

    QString rootPath() const;

    QString configPath() const;

    QString whitelistPath() const;

    QString missionPath() const;

    QString profilesPath() const;

    /// Takes the world name after the last dot of the mission folder and returns its display name from a table of
    /// official and community maps, or the world name with an uppercase first letter for unknown maps.
    QString mapName() const;

    /// Returns true if DayZServer_x64.exe exists in the root path.
    bool windowsServer() const;

    /// Lists all folders in the root path whose names consist only of ASCII digits.
    QStringList modIds() const;

private:
    ServerDirectory(const QDir &root, const QString &missionPath);

    /// Returns the value of the first uncommented template = "..."; line in the config file.
    static std::expected<QString, QString> readMissionTemplate(const QString &configPath);

    QDir m_root;
    QString m_missionPath;
};
