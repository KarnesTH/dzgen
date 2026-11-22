#pragma once

#include <QCoreApplication>
#include <QString>
#include <QStringList>

#include <expected>

class ServiceInstaller {
    Q_DECLARE_TR_FUNCTIONS(ServiceInstaller)

public:
    explicit ServiceInstaller(QString unitName);

    /// Returns /etc/systemd/system/<unitName>.service.
    QString unitPath() const;

    bool exists() const;

    /// Returns the user the service runs as: the current user, or SUDO_USER when dzgen runs as root. Fails when that
    /// user is root.
    static std::expected<QString, QString> serviceUser();

    /// Returns true when dzgen does not run as root and the commands get sudo in front.
    static bool usesSudo();

    /// Writes the content to a temporary file and runs `sudo install -m 0644` to the unit path followed by
    /// `sudo systemctl daemon-reload`. sudo asks for the password itself on the terminal.
    std::expected<void, QString> install(const QString &content) const;

    /// Runs `sudo systemctl enable --now <unitName>.service`.
    std::expected<void, QString> enable() const;

    /// Writes the content to a temporary file and runs one pkexec call that installs it with mode 0644 to the unit
    /// path, reloads systemd and, with `start`, enables and starts the service. The desktop asks for the password.
    std::expected<void, QString> installGraphically(const QString &content, bool start) const;

    /// Returns true for a non-empty name of letters, digits, `_`, `.`, `@` and `-`.
    static bool validUnitName(const QString &name);

private:
    /// Runs the command with sudo in front unless dzgen runs as root, with stdin, stdout and stderr forwarded to the
    /// terminal, and waits until it exits.
    static std::expected<void, QString> run(QStringList command);

    QString m_unitName;
};
