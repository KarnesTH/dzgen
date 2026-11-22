#include "launch_parameters.h"

#include <QDir>
#include <QFileInfo>

#include <algorithm>
#include <array>

namespace {

constexpr std::array<std::array<const char *, 2>, 3> Frameworks{{
    {"communityframework", "cf"},
    {"dabsframework", "dabsframework"},
    {"dayzexpansioncore", "dayzexpansioncore"},
}};

QString normalized(const QString &name) {
    QString out;
    for (const QChar c : name.toLower()) {
        if (c.isLetterOrNumber()) {
            out.append(c);
        }
    }
    return out;
}

int firstMatch(const InstalledMod &mod, const QStringList &patterns) {
    for (qsizetype i = 0; i < patterns.size(); ++i) {
        if (mod.matches(patterns.at(i))) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

}

Platform LaunchParameters::currentPlatform() {
#ifdef Q_OS_WIN
    return Platform::Windows;
#else
    return Platform::Linux;
#endif
}

QList<InstalledMod> LaunchParameters::filter(const QList<InstalledMod> &mods, const QStringList &exclude, const QStringList &include) {
    QList<InstalledMod> kept;
    for (const InstalledMod &mod : mods) {
        if (firstMatch(mod, include) >= 0 || firstMatch(mod, exclude) < 0) {
            kept.append(mod);
        }
    }
    return kept;
}

QList<InstalledMod> LaunchParameters::order(const QList<InstalledMod> &mods, const QStringList &first) {
    QList<InstalledMod> sorted = mods;
    const auto key = [&first](const InstalledMod &mod) {
        const int framework = frameworkRank(mod);
        if (framework >= 0) {
            return std::pair{0, framework};
        }
        const int pattern = firstMatch(mod, first);
        return pattern >= 0 ? std::pair{1, pattern} : std::pair{2, 0};
    };
    std::ranges::stable_sort(sorted, [&key](const InstalledMod &left, const InstalledMod &right) {
        const auto leftKey = key(left);
        const auto rightKey = key(right);
        if (leftKey != rightKey) {
            return leftKey < rightKey;
        }
        return left.name().compare(right.name(), Qt::CaseInsensitive) < 0;
    });
    return sorted;
}

bool LaunchParameters::isServerMod(const InstalledMod &mod, const LaunchOptions &options) {
    if (firstMatch(mod, options.serverMods) >= 0) {
        return true;
    }
    if (firstMatch(mod, options.clientMods) >= 0) {
        return false;
    }
    return mod.serverMod();
}

QStringList LaunchParameters::arguments(const ServerDirectory &server, const QList<InstalledMod> &mods, const LaunchOptions &options) {
    QStringList clientFolders;
    QStringList serverFolders;
    for (const InstalledMod &mod : mods) {
        (isServerMod(mod, options) ? serverFolders : clientFolders).append(mod.folder());
    }

    QStringList arguments{
        "-config=" + QFileInfo(server.configPath()).fileName(),
        "-port=" + QString::number(options.port),
        "-profiles=profiles",
    };
    if (QDir(server.rootPath()).exists("battleye")) {
        arguments.append("-BEpath=battleye");
    }
    if (!clientFolders.isEmpty()) {
        arguments.append("-mod=" + clientFolders.join(';'));
    }
    if (!serverFolders.isEmpty()) {
        arguments.append("-serverMod=" + serverFolders.join(';'));
    }
    if (options.cpuCount) {
        arguments.append("-cpuCount=" + QString::number(*options.cpuCount));
    }
    if (options.limitFps) {
        arguments.append("-limitFPS=" + QString::number(*options.limitFps));
    }
    arguments << "-dologs" << "-adminlog" << "-netlog" << "-freezecheck";
    return arguments;
}

QString LaunchParameters::commandLine(const QStringList &arguments, Platform platform) {
    QStringList parts{platform == Platform::Windows ? "DayZServer_x64.exe" : "./DayZServer"};
    for (const QString &argument : arguments) {
        parts.append(argument.contains(' ') || argument.contains(';') ? '"' + argument + '"' : argument);
    }
    return parts.join(' ');
}

int LaunchParameters::frameworkRank(const InstalledMod &mod) {
    const QString name = normalized(mod.name());
    const QString workshopName = normalized(mod.workshopName());
    for (std::size_t rank = 0; rank < Frameworks.size(); ++rank) {
        for (const char *known : Frameworks[rank]) {
            if (name == known || workshopName == known) {
                return static_cast<int>(rank);
            }
        }
    }
    return -1;
}