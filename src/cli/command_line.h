#pragma once

#include <QStringList>
#include <QTextStream>

class CommandLine {
public:
    CommandLine();

    /// Reads the command from the first positional argument and passes all arguments to the matching subcommand. Returns the process exit code.
    int run(const QStringList &arguments);

private:
    /// Prints the GUID of a SteamID and its whitelist state, or adds or removes it in whitelist.txt of the server in the current folder.
    int runGuid(const QStringList &arguments);

    /// Prints the time accelerations for the given day and night durations, or writes them to serverDZ.cfg of the server in the current folder.
    int runDayNightCycle(const QStringList &arguments);

    QTextStream m_out;
    QTextStream m_err;
};