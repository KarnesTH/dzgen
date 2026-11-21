#pragma once

#include "core/expansion_market_writer.h"
#include "core/trader_plan.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QList>
#include <QStringList>

#include <optional>

namespace kd::cli {
class HelpFormatter;
}

class CommandLine {
public:
    /// Reads the command from the first positional argument and passes all arguments to the matching subcommand. Returns the process exit code.
    int run(const QStringList &arguments);

private:
    /// Prints the GUID of a SteamID and its whitelist state, or adds or removes it in whitelist.txt of the server in the current folder.
    int runGuid(const QStringList &arguments);

    /// Prints the time accelerations for the given day and night durations, or writes them to serverDZ.cfg of the server in the current folder.
    int runDayNightCycle(const QStringList &arguments);

    /// Builds the trader plan for one types source and prints it as a preview; without --dry-run writes the Expansion
    /// market files and adds the categories to the matching traders of the server in the current folder. Without a
    /// source the sources are offered as a selection on a terminal and listed otherwise.
    int runTrader(const QStringList &arguments);

    /// Prints every category as section with a table of its priced groups, followed by the excluded entries grouped
    /// by reason and a summary line.
    static void printPlan(const TraderPlan &plan, const ExpansionMarketWriter &writer, bool verbose);

    /// Adds `options` plus --help and --color to the parser and parses the arguments. Applies --color, prints the help
    /// for --help and the error for invalid arguments. Returns the exit code to stop with, or std::nullopt to go on.
    static std::optional<int> parse(QCommandLineParser &parser, const QList<QCommandLineOption> &options,
                                    kd::cli::HelpFormatter &help, const QStringList &arguments);

    /// Adds every option to the help as `-s, --long <value>` with its description, long-only options indented by four
    /// spaces so the long names line up.
    static void addOptions(kd::cli::HelpFormatter &help, const QList<QCommandLineOption> &options);

    /// Prints the error with Output::error and returns 1.
    static int fail(const QString &message);

    /// Returns the English description of an exclusion reason.
    static QString reasonText(ExclusionReason reason);
};