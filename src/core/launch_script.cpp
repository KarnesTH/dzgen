#include "launch_script.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>

#include <utility>

LaunchScript::LaunchScript(const ServerDirectory &server, QStringList arguments)
    : m_rootPath(QDir(server.rootPath()).absolutePath()), m_arguments(std::move(arguments)) {}

QList<LaunchFormat> LaunchScript::formats(Platform platform) {
    if (platform == Platform::Windows) {
        return {LaunchFormat::Batch, LaunchFormat::PowerShell};
    }
    return {LaunchFormat::Service, LaunchFormat::Shell};
}

QString LaunchScript::fileName(LaunchFormat format, const QString &unitName) {
    switch (format) {
    case LaunchFormat::Service:
        return unitName + ".service";
    case LaunchFormat::Shell:
        return "start_server.sh";
    case LaunchFormat::Batch:
        return "start_server.bat";
    case LaunchFormat::PowerShell:
        return "start_server.ps1";
    }
    return {};
}

QString LaunchScript::executablePath(LaunchFormat format) const {
    const bool windows = format == LaunchFormat::Batch || format == LaunchFormat::PowerShell;
    return QDir(m_rootPath).filePath(windows ? "DayZServer_x64.exe" : "DayZServer");
}

QString LaunchScript::content(LaunchFormat format, const QString &user) const {
    switch (format) {
    case LaunchFormat::Service:
        return service(user);
    case LaunchFormat::Shell:
        return shell();
    case LaunchFormat::Batch:
        return batch().replace("\n", "\r\n");
    case LaunchFormat::PowerShell:
        return powerShell().replace("\n", "\r\n");
    }
    return {};
}

std::expected<QString, QString> LaunchScript::write(LaunchFormat format, bool overwrite) const {
    if (format == LaunchFormat::Service) {
        return std::unexpected(QString("The service is installed with ServiceInstaller"));
    }
    const QString path = QDir(m_rootPath).filePath(fileName(format));
    if (QFile::exists(path) && !overwrite) {
        return std::unexpected(QString("Already existing: ") + path);
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return std::unexpected(QString("Cannot write %1: %2").arg(path, file.errorString()));
    }
    file.write(content(format).toUtf8());
    file.close();
    if (format == LaunchFormat::Shell) {
        file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner | QFileDevice::ReadGroup |
                            QFileDevice::ExeGroup | QFileDevice::ReadOther | QFileDevice::ExeOther);
    }
    return path;
}

QString LaunchScript::service(const QString &user) const {
    QStringList command{quoted(executablePath(LaunchFormat::Service))};
    for (const QString &argument : m_arguments) {
        command.append(quoted(argument));
    }
    QString execStart = command.join(' ');
    execStart.replace('%', "%%").replace('$', "$$");
    QString workingDirectory = m_rootPath;
    workingDirectory.replace('%', "%%");

    return QString("[Unit]\n"
                   "Description=DayZ Dedicated Server\n"
                   "Wants=network-online.target\n"
                   "After=network-online.target\n"
                   "\n"
                   "[Service]\n"
                   "Type=simple\n"
                   "User=%1\n"
                   "WorkingDirectory=%2\n"
                   "ExecStart=%3\n"
                   "Restart=on-failure\n"
                   "RestartSec=%4\n"
                   "LimitNOFILE=100000\n"
                   "\n"
                   "[Install]\n"
                   "WantedBy=multi-user.target\n")
        .arg(user, workingDirectory, execStart, QString::number(RestartDelay));
}

QString LaunchScript::shell() const {
    static const QRegularExpression plain("^[A-Za-z0-9=_./:,@+-]+$");
    QStringList command{"./DayZServer"};
    for (const QString &argument : m_arguments) {
        command.append(plain.match(argument).hasMatch() ? argument : "'" + QString(argument).replace("'", R"('\'')") + "'");
    }
    return QString("#!/usr/bin/env bash\n"
                   "cd \"$(dirname \"$0\")\" || exit 1\n"
                   "trap 'exit 0' INT TERM\n"
                   "while true; do\n"
                   "    echo \"($(date +%T)) DayZ server started\"\n"
                   "    %1\n"
                   "    echo \"($(date +%T)) DayZ server stopped, restarting in %2 seconds (Ctrl+C to quit)\"\n"
                   "    sleep %2\n"
                   "done\n")
        .arg(command.join(' '), QString::number(RestartDelay));
}

QString LaunchScript::batch() const {
    QStringList command{"start \"DayZ Server\" /wait DayZServer_x64.exe"};
    for (const QString &argument : m_arguments) {
        command.append(quoted(QString(argument).replace('%', "%%")));
    }
    return QString("@echo off\n"
                   "cd /d \"%~dp0\"\n"
                   ":start\n"
                   "echo (%time%) DayZ server started\n"
                   "%1\n"
                   "echo (%time%) DayZ server stopped, restarting in %2 seconds\n"
                   "timeout /t %2 /nobreak >nul\n"
                   "goto start\n")
        .arg(command.join(' '), QString::number(RestartDelay));
}

QString LaunchScript::powerShell() const {
    QStringList lines;
    for (const QString &argument : m_arguments) {
        lines.append("    '" + quoted(argument).replace("'", "''") + "'");
    }
    return QString("Set-Location -Path $PSScriptRoot\n"
                   "$executable = Join-Path $PSScriptRoot 'DayZServer_x64.exe'\n"
                   "$arguments = @(\n"
                   "%1\n"
                   ")\n"
                   "while ($true) {\n"
                   "    Write-Host \"($(Get-Date -Format T)) DayZ server started\"\n"
                   "    Start-Process -FilePath $executable -ArgumentList $arguments -WorkingDirectory $PSScriptRoot -Wait\n"
                   "    Write-Host \"($(Get-Date -Format T)) DayZ server stopped, restarting in %2 seconds\"\n"
                   "    Start-Sleep -Seconds %2\n"
                   "}\n")
        .arg(lines.join('\n'), QString::number(RestartDelay));
}

QString LaunchScript::quoted(const QString &argument) {
    return argument.contains(' ') || argument.contains(';') ? '"' + argument + '"' : argument;
}