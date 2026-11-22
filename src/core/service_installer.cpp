#include "service_installer.h"

#include <QFile>
#include <QProcess>
#include <QTemporaryFile>

#include <utility>

#ifdef Q_OS_UNIX
#include <pwd.h>
#include <unistd.h>
#endif

namespace {
    bool runningAsRoot() {
#ifdef Q_OS_UNIX
        return geteuid() == 0;
#else
        return false;
#endif
    }

    QString currentUser() {
#ifdef Q_OS_UNIX
        if (const passwd *entry = getpwuid(geteuid())) {
            return QString::fromLocal8Bit(entry->pw_name);
        }
#endif
        return qEnvironmentVariable("USER");
    }
}

ServiceInstaller::ServiceInstaller(QString unitName) : m_unitName(std::move(unitName)) {
}

QString ServiceInstaller::unitPath() const {
    return "/etc/systemd/system/" + m_unitName + ".service";
}

bool ServiceInstaller::exists() const {
    return QFile::exists(unitPath());
}

std::expected<QString, QString> ServiceInstaller::serviceUser() {
    const QString user = runningAsRoot() ? qEnvironmentVariable("SUDO_USER") : currentUser();
    if (user.isEmpty() || user == "root") {
        return std::unexpected(tr("The server must not run as root, start dzgen as the user that owns the server"));
    }
    return user;
}

bool ServiceInstaller::usesSudo() {
    return !runningAsRoot();
}

std::expected<void, QString> ServiceInstaller::install(const QString &content) const {
    QTemporaryFile file;
    if (!file.open()) {
        return std::unexpected(tr("Cannot create a temporary file: %1").arg(file.errorString()));
    }
    file.write(content.toUtf8());
    file.flush();
    if (const auto installed = run({"install", "-m", "0644", file.fileName(), unitPath()}); !installed) {
        return installed;
    }
    return run({"systemctl", "daemon-reload"});
}

std::expected<void, QString> ServiceInstaller::enable() const {
    return run({"systemctl", "enable", "--now", m_unitName + ".service"});
}

std::expected<void, QString> ServiceInstaller::run(QStringList command) {
    if (usesSudo()) {
        command.prepend("sudo");
    }
    QProcess process;
    process.setProcessChannelMode(QProcess::ForwardedChannels);
    process.setInputChannelMode(QProcess::ForwardedInputChannel);
    const QString program = command.takeFirst();
    process.start(program, command);
    if (!process.waitForStarted()) {
        return std::unexpected(tr("Cannot start %1: %2").arg(program, process.errorString()));
    }
    process.waitForFinished(-1);
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        return std::unexpected(tr("Failed: %1 %2").arg(program, command.join(' ')));
    }
    return {};
}
