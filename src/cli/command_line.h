#pragma once

#include "core/expansion_market_writer.h"
#include "core/launch_parameters.h"
#include "core/launch_script.h"
#include "core/trader_plan.h"

#include <QCommandLineOption>
#include <QCoreApplication>
#include <QCommandLineParser>
#include <QList>
#include <QStringList>
#include <QTranslator>

#include <optional>

namespace kd::cli {
    class HelpFormatter;
}

class CommandLine {
    Q_DECLARE_TR_FUNCTIONS(CommandLine)

public:
    /// Applies --lang to the kd texts and loads the German translation when they are German, the English one
    /// otherwise, then reads the command from the first positional argument and passes all arguments to the matching
    /// subcommand. Returns the process exit code.
    int run(const QStringList &arguments);

private:
    /// Prints the GUID of a SteamID and its whitelist state, or adds or removes it in whitelist.txt of the server in the current folder.
    int runGuid(const QStringList &arguments);

    /// Prints the time accelerations for the given day and night durations, or writes them to serverDZ.cfg of the server in the current folder.
    int runDayNightCycle(const QStringList &arguments);

    /// Scans the mods of the server in the current folder, filters and orders them and prints the DayZ server launch
    /// line. On a terminal the mods are offered as a multi selection with all of them selected, followed by a table of
    /// the chosen mods, the line and a selection of the formats to save it as; otherwise only the line is printed and
    /// --save picks the format.
    int runLaunch(const QStringList &arguments);

    /// Installs the script as systemd unit `name` for the service user and enables the unit. Existing units and enabling are confirmed on a terminal, otherwise they
    /// need `overwrite` and `enable`.
    static int installService(const LaunchScript &script, const QString &name, bool overwrite, bool enable);

    /// Writes the start script into the server folder. An existing file is confirmed on a terminal, otherwise it
    /// needs `overwrite`.
    static int writeScript(const LaunchScript &script, LaunchFormat format, bool overwrite);

    /// Builds the trader plan for one types source and prints it as a preview; without --dry-run writes the Expansion
    /// market files and adds the categories to the matching traders of the server in the current folder. Without a
    /// source the sources are offered as a selection on a terminal and listed otherwise.
    int runTrader(const QStringList &arguments);

    /// Prints every category as section with a table of its priced groups, followed by the excluded entries grouped
    /// by reason and a summary line.
    static void printPlan(const TraderPlan &plan, const ExpansionMarketWriter &writer, bool verbose);

    /// Reads a positive number from the option into `target`. Returns false and prints an error for invalid values.
    static bool number(const QCommandLineParser &parser, const QCommandLineOption &option, int maximum,
                       std::optional<int> &target);

    /// Adds `options` plus --help, --color and --lang to the parser and parses the arguments. Applies --color, prints the help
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

    QTranslator m_translator;
};
