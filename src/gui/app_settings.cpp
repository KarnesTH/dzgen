#include "app_settings.h"

QStringList AppSettings::recentServers() const {
    return m_settings.value("recentServers").toStringList();
}

void AppSettings::addRecentServer(const QString &path) {
    QStringList servers = recentServers();
    servers.removeAll(path);
    servers.prepend(path);
    m_settings.setValue("recentServers", servers.mid(0, MaxRecentServers));
}

QString AppSettings::language() const {
    return m_settings.value("language", "system").toString();
}

void AppSettings::setLanguage(const QString &language) {
    m_settings.setValue("language", language);
}

QString AppSettings::defaultServer() const {
    return m_settings.value("defaultServer").toString();
}

void AppSettings::setDefaultServer(const QString &path) {
    m_settings.setValue("defaultServer", path);
}

QString AppSettings::platform() const {
    return m_settings.value("platform", "auto").toString();
}

void AppSettings::setPlatform(const QString &platform) {
    m_settings.setValue("platform", platform);
}

bool AppSettings::overwriteByDefault() const {
    return m_settings.value("overwriteByDefault", false).toBool();
}

void AppSettings::setOverwriteByDefault(bool overwrite) {
    m_settings.setValue("overwriteByDefault", overwrite);
}

bool AppSettings::sidebarCollapsed() const {
    return m_settings.value("sidebarCollapsed", false).toBool();
}

void AppSettings::setSidebarCollapsed(bool collapsed) {
    m_settings.setValue("sidebarCollapsed", collapsed);
}
