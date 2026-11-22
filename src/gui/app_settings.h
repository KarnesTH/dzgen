#pragma once

#include <QSettings>
#include <QString>
#include <QStringList>

class AppSettings {
public:
    static constexpr int MaxRecentServers = 5;

    /// Returns the recently opened server folders, newest first.
    QStringList recentServers() const;

    /// Moves the folder to the front of the recent servers and keeps at most MaxRecentServers.
    void addRecentServer(const QString &path);

    /// Returns "system", "de" or "en".
    QString language() const;

    void setLanguage(const QString &language);

    QString defaultServer() const;

    void setDefaultServer(const QString &path);

    /// Returns "auto", "linux" or "windows".
    QString platform() const;

    void setPlatform(const QString &platform);

    bool overwriteByDefault() const;

    void setOverwriteByDefault(bool overwrite);

    /// Returns true unless backups were turned off.
    bool backups() const;

    void setBackups(bool backups);

    /// Copies an existing file to <path>.bak, replacing an older backup, when backups are on.
    void backup(const QString &path) const;

    bool sidebarCollapsed() const;

    void setSidebarCollapsed(bool collapsed);

private:
    QSettings m_settings{"KarnesDevelopment", "dzgen"};
};
