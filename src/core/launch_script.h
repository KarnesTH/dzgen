#pragma once

#include "core/launch_parameters.h"
#include "core/server_directory.h"

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>

#include <expected>

enum class LaunchFormat { Service, Shell, Batch, PowerShell };

class LaunchScript {
    Q_DECLARE_TR_FUNCTIONS(LaunchScript)

public:
    static constexpr auto DefaultUnitName = "dayz-server";
    static constexpr int RestartDelay = 10;

    LaunchScript(const ServerDirectory &server, QStringList arguments);

    /// Returns the formats of the platform: Service and Shell for Linux, Batch and PowerShell for Windows.
    static QList<LaunchFormat> formats(Platform platform);

    /// Returns the file name of the format: `<unitName>.service`, start_server.sh, start_server.bat or start_server.ps1.
    static QString fileName(LaunchFormat format, const QString &unitName = DefaultUnitName);

    /// Returns the absolute path of the server executable for the format: DayZServer_x64.exe for Batch and PowerShell,
    /// DayZServer otherwise.
    QString executablePath(LaunchFormat format) const;

    /// Returns the file content. Service builds a systemd unit running as `user` in the server folder with absolute
    /// ExecStart path, `%` and `$` escaped. The scripts change into their own folder and start the server again
    /// RestartDelay seconds after it exits. Batch and PowerShell use CRLF line endings, the others LF.
    QString content(LaunchFormat format, const QString &user = {}) const;

    /// Writes Shell, Batch or PowerShell into the server folder, the shell script with mode 755. Fails for Service and
    /// for an existing file without `overwrite`. Returns the written path.
    std::expected<QString, QString> write(LaunchFormat format, bool overwrite) const;

private:
    QString service(const QString &user) const;

    QString shell() const;

    QString batch() const;

    QString powerShell() const;

    /// Wraps an argument in double quotes when it contains a space or `;`.
    static QString quoted(const QString &argument);

    QString m_rootPath;
    QStringList m_arguments;
};
