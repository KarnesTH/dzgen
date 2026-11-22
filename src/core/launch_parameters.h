#pragma once

#include "core/installed_mod.h"
#include "core/server_directory.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <optional>

enum class Platform { Windows, Linux };

struct LaunchOptions {
    Platform platform = Platform::Linux;
    int port = 2302;
    std::optional<int> cpuCount;
    std::optional<int> limitFps;
    QStringList first;
    QStringList serverMods;
    QStringList clientMods;
};

class LaunchParameters {
public:
    static constexpr int DefaultPort = 2302;

    /// Platform the program runs on.
    static Platform currentPlatform();

    /// Keeps the mods that match an include pattern or no exclude pattern (wildcards, see InstalledMod::matches).
    static QList<InstalledMod> filter(const QList<InstalledMod> &mods, const QStringList &exclude, const QStringList &include);

    /// Sorts the mods: known frameworks in their dependency order (Community Framework, Dabs Framework, DayZ
    /// Expansion Core), then mods matching a `first` pattern in pattern order, then the rest by name.
    static QList<InstalledMod> order(const QList<InstalledMod> &mods, const QStringList &first);

    /// True when the mod goes to -serverMod: matching a server mod pattern, otherwise not matching a client mod
    /// pattern and declared as server mod in mod.cpp.
    static bool isServerMod(const InstalledMod &mod, const LaunchOptions &options);

    /// Builds the arguments: -config with the file name of serverDZ.cfg, -port, -profiles=profiles, -BEpath=battleye
    /// when that folder exists, -mod and -serverMod with the folders joined by `;` (left out when empty), -cpuCount
    /// and -limitFPS when set, then -dologs -adminlog -netlog -freezecheck.
    static QStringList arguments(const ServerDirectory &server, const QList<InstalledMod> &mods, const LaunchOptions &options);

    /// Joins the executable of the platform (DayZServer_x64.exe or ./DayZServer) and the arguments; arguments with a
    /// space or `;` are wrapped in double quotes.
    static QString commandLine(const QStringList &arguments, Platform platform);

private:
    /// Index of the framework the mod is, or -1. Compares the name and workshop name without case and non-alphanumerics.
    static int frameworkRank(const InstalledMod &mod);
};