#pragma once

#include "core/expansion_market_writer.h"
#include "core/trader_plan.h"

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

    /// Builds the trader plan for one types source and prints it as a preview; without --dry-run writes the Expansion
    /// market files and adds the categories to the matching traders of the server in the current folder.
    int runTrader(const QStringList &arguments);

    /// Prints every category with its file name, template and priced groups, followed by the excluded entries grouped
    /// by reason.
    void printPlan(const TraderPlan &plan, const ExpansionMarketWriter &writer, bool verbose);

    /// Returns the English description of an exclusion reason.
    static QString reasonText(ExclusionReason reason);

    QTextStream m_out;
    QTextStream m_err;
};