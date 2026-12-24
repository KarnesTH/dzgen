#pragma once

#include "core/economy_scaler.h"
#include "core/expansion_market_writer.h"
#include "core/launch_parameters.h"
#include "core/launch_script.h"
#include "core/server_directory.h"
#include "core/trader_plan.h"

#include <QCommandLineOption>
#include <QCoreApplication>
#include <QCommandLineParser>
#include <QList>
#include <QStringList>
#include <QTranslator>

#include <expected>
#include <optional>
#include <utility>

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

    /// Picks the trade system (--format, the only detected one or a selection on a terminal), builds the trader plan for
    /// one types source and prints it as a preview; without --dry-run writes it into the trade system of the server in
    /// the current folder. Without a source the sources are offered as a selection on a terminal and listed otherwise.
    int runTrader(const QStringList &arguments);

    /// Scales the loot of the server in the current folder and its trader prices by the factor, for all types sources or
    /// the ones selected by the exclude and include patterns. Without a factor it is selected on a terminal and the
    /// current one is printed otherwise. The preview is confirmed on a terminal.
    int runEconomy(const QStringList &arguments);

    /// Prints a table with the factor and the changed entries of every types source and the first changed items and prices.
    static void printEconomy(const EconomyScaler &scaler);

    /// Prints the plan and writes the Expansion market files, then adds the categories to the matching traders.
    static int writeExpansion(const ServerDirectory &server, const TraderPlan &plan, bool dryRun, bool overwrite,
                              bool verbose);

    /// Prints the plan and inserts the categories into TraderConfig.txt at the trader holding the template category, the
    /// --trader trader or the trader chosen on a terminal.
    static int writeTraderMod(const ServerDirectory &server, const TraderPlan &plan, const QString &traderValue,
                              bool dryRun,
                              bool overwrite, bool verbose);

    /// Prints the plan and writes the categories into the TraderPlus price and IDs config for the trader Id holding the
    /// template category, the --trader Id or the trader chosen on a terminal.
    static int writeTraderPlus(const ServerDirectory &server, const TraderPlan &plan, const QString &traderValue,
                               bool dryRun,
                               bool overwrite, bool verbose);

    /// Asks once on a terminal which trader takes all categories without an assigned trader, with "Choose per category"
    /// as last choice. Returns the chosen index, or no value for per category, no open category or no terminal.
    static std::expected<std::optional<qsizetype>, QString> pickFallbackTrader(
        const QList<std::optional<qsizetype> > &assigned,
        const QStringList &labels);

    /// Offers the traders as selection on a terminal and returns the chosen index; fails without a terminal.
    static std::expected<qsizetype, QString> pickTrader(const QString &category, const QStringList &labels);

    /// Returns the display name of the trade system.
    static QString targetName(TradeTarget target);

    /// Prints every category as section titled with its heading (name, trader) and a table of its priced groups,
    /// followed by the excluded entries grouped by reason and a summary line.
    static void printPlan(const TraderPlan &plan, const QList<std::pair<QString, QString> > &headings, bool verbose);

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
