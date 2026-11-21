#include "command_line.h"

#include "cli/kd/help_formatter.h"
#include "cli/kd/logo.h"
#include "cli/kd/output.h"
#include "cli/kd/select.h"
#include "cli/kd/spinner.h"
#include "cli/kd/style.h"
#include "cli/kd/table.h"
#include "cli/kd/terminal.h"
#include "core/day_night_cycle.h"
#include "core/guid.h"
#include "core/server_directory.h"
#include "core/whitelist.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>

#include <algorithm>
#include <utility>
#include <vector>

using namespace kd::cli;

namespace {

constexpr auto Name = "dzgen";
constexpr int ExampleCount = 3;

std::string text(const QString &value) {
    return value.toStdString();
}

QString items(qsizetype count) {
    return QString::number(count) + (count == 1 ? " item" : " items");
}

std::string version() {
    return "v" + text(QCoreApplication::applicationVersion());
}

}

int CommandLine::run(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption helpOption({"h", "help"}, "Shows this help");
    const QCommandLineOption versionOption({"v", "version"}, "Shows the version");
    const QCommandLineOption colorOption("color", "Colors: auto, always or never", "mode", "auto");
    parser.addOptions({helpOption, versionOption, colorOption});
    parser.parse(arguments);
    if (parser.isSet(colorOption) && !Terminal::setColorMode(text(parser.value(colorOption)))) {
        return fail(QString("Unknown color mode \"%1\", use auto, always or never").arg(parser.value(colorOption)));
    }

    const QStringList positional = parser.positionalArguments();
    if (positional.isEmpty()) {
        if (parser.isSet(versionOption)) {
            Terminal::write(std::string(Name) + " " + version() + "\n");
            return 0;
        }
        HelpFormatter help(Name, version(), "Generator for DayZ server files");
        help.usage("<command> [options]")
            .command("guid", "Generates the GUID of a SteamID64, adds it to or removes it from whitelist.txt")
            .command("dnc", "Calculates the time accelerations for a day and night duration")
            .command("trader", "Generates Expansion market categories from the types of one source");
        addOptions(help, {helpOption, versionOption, colorOption});
        Output::banner(Logo::lines, "DayZ server generator");
        help.print();
        return parser.isSet(helpOption) ? 0 : 1;
    }

    const QString command = positional.first();
    if (command == "guid") {
        return runGuid(arguments);
    }
    if (command == "dnc") {
        return runDayNightCycle(arguments);
    }
    if (command == "trader") {
        return runTrader(arguments);
    }
    return fail(QString("Unknown command \"%1\", use --help").arg(command));
}

int CommandLine::runGuid(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption addOption("add", "Adds the GUID to whitelist.txt of the server in the current folder");
    const QCommandLineOption removeOption("remove", "Removes the GUID from whitelist.txt of the server in the current folder");
    const QCommandLineOption commentOption("comment", "Comment written behind the GUID when adding", "text");
    HelpFormatter help(std::string(Name) + " guid", version(), "Generates the GUID of a SteamID64");
    help.usage("<steamid> [options]");
    if (const auto stop = parse(parser, {addOption, removeOption, commentOption}, help, arguments)) {
        return *stop;
    }

    const QStringList positional = parser.positionalArguments();
    if (positional.size() != 2) {
        help.print();
        return 1;
    }

    const bool add = parser.isSet(addOption);
    const bool remove = parser.isSet(removeOption);
    if (add && remove) {
        return fail("--add and --remove cannot be used together");
    }

    const auto guid = Guid::generate(positional.at(1));
    if (!guid) {
        return fail(guid.error());
    }
    Terminal::write(text(*guid) + "\n");

    const auto server = ServerDirectory::open(QDir::currentPath());
    if (!server) {
        return add || remove ? fail(server.error()) : 0;
    }

    auto whitelist = Whitelist::load(server->whitelistPath());
    if (!whitelist) {
        return fail(whitelist.error());
    }

    if (add || remove) {
        const auto result = add ? whitelist->add(*guid, parser.value(commentOption)) : whitelist->remove(*guid);
        if (!result) {
            return fail(result.error());
        }
        Output::success(add ? "Added to whitelist.txt" : "Removed from whitelist.txt");
    }

    if (whitelist->contains(*guid)) {
        Output::info("Whitelisted");
    } else {
        Output::muted("Not whitelisted");
    }
    return 0;
}

int CommandLine::runDayNightCycle(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption writeOption("write", "Writes the values to serverDZ.cfg of the server in the current folder");
    HelpFormatter help(std::string(Name) + " dnc", version(), "Calculates the time accelerations for a day and night duration");
    help.usage("<day> <night> [options]   e.g. 2h 30min");
    if (const auto stop = parse(parser, {writeOption}, help, arguments)) {
        return *stop;
    }

    const QStringList positional = parser.positionalArguments();
    if (positional.size() != 3) {
        help.print();
        return 1;
    }

    const auto cycle = DayNightCycle::fromDurations(positional.at(1), positional.at(2));
    if (!cycle) {
        return fail(cycle.error());
    }

    Terminal::write("serverTimeAcceleration = " + text(QString::number(cycle->timeAcceleration())) + ";\n");
    Terminal::write("serverNightTimeAcceleration = " + text(QString::number(cycle->nightTimeAcceleration())) + ";\n");

    if (!parser.isSet(writeOption)) {
        return 0;
    }

    const auto server = ServerDirectory::open(QDir::currentPath());
    if (!server) {
        return fail(server.error());
    }
    if (const auto written = cycle->writeTo(server->configPath()); !written) {
        return fail(written.error());
    }

    Output::success("Saved to serverDZ.cfg", text(server->configPath()));
    return 0;
}

int CommandLine::runTrader(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption dryRunOption("dry-run", "Shows the preview without writing anything");
    const QCommandLineOption verboseOption("verbose", "Lists every excluded entry instead of a summary");
    const QCommandLineOption overwriteOption("overwrite", "Replaces existing market files of the same name");
    const QCommandLineOption prefixOption("prefix", "Prefix for the market file names instead of the detected one", "name");
    const QCommandLineOption excludeOption("exclude", "Excludes entries matching the pattern (* and ?), repeatable", "pattern");
    const QCommandLineOption includeOption("include", "Keeps entries matching the pattern even if excluded, repeatable",
                                           "pattern");
    HelpFormatter help(std::string(Name) + " trader", version(),
                       "Generates Expansion market categories from the types of one source");
    help.usage("[source] [options]   without source: choose or list the sources");
    if (const auto stop = parse(parser, {dryRunOption, verboseOption, overwriteOption, prefixOption, excludeOption, includeOption},
                                help, arguments)) {
        return *stop;
    }

    const QStringList positional = parser.positionalArguments();
    if (positional.size() > 2) {
        help.print();
        return 1;
    }

    const auto server = ServerDirectory::open(QDir::currentPath());
    if (!server) {
        return fail(server.error());
    }
    if (!QDir(TraderPlan::marketPath(*server)).exists()) {
        return fail("Expansion market not found in " + TraderPlan::marketPath(*server));
    }

    QString source = positional.value(1);
    if (source.isEmpty()) {
        const auto sources = TraderPlan::sources(*server);
        if (!sources) {
            return fail(sources.error());
        }
        if (!Terminal::interactive()) {
            Output::section("Available sources", text(QString::number(sources->size())));
            for (const QString &name : *sources) {
                Terminal::write("  " + text(name) + "\n");
            }
            Output::muted("Run: dzgen trader <source> --dry-run");
            return 0;
        }
        std::vector<Choice> choices;
        for (const QString &name : *sources) {
            choices.push_back({text(name), {}});
        }
        const auto chosen = Select("Choose a source", std::move(choices)).run();
        if (!chosen) {
            return 1;
        }
        source = sources->at(static_cast<qsizetype>(*chosen));
    }

    const std::optional<QString> prefix =
        parser.isSet(prefixOption) ? std::optional<QString>(parser.value(prefixOption)) : std::nullopt;
    std::optional<Spinner> spinner(std::in_place, "Reading types and market of " + text(source));
    const auto plan = TraderPlan::create(*server, source, parser.values(excludeOption), parser.values(includeOption), prefix);
    if (!plan) {
        spinner.reset();
        return fail(plan.error());
    }
    spinner->succeed("Read " + text(source));
    spinner.reset();

    const ExpansionMarketWriter writer(server->profilesPath(), plan->prefix());
    printPlan(*plan, writer, parser.isSet(verboseOption));

    if (plan->categories().isEmpty()) {
        Output::warn("Nothing to generate, every entry is excluded");
        return 0;
    }
    if (parser.isSet(dryRunOption)) {
        Output::note("Dry run, nothing written");
        return 0;
    }

    if (!parser.isSet(overwriteOption)) {
        QStringList existing;
        for (const PlannedCategory &planned : plan->categories()) {
            const QString file = writer.marketName(planned.category) + ".json";
            if (QFile::exists(QDir(TraderPlan::marketPath(*server)).filePath(file))) {
                existing.append(file);
            }
        }
        if (!existing.isEmpty()) {
            return fail("Already existing, nothing written (use --overwrite): " + existing.join(", "));
        }
    }

    Output::section("Writing", text(QString::number(plan->categories().size()) + " files"));
    QList<ItemCategory> categories;
    for (const PlannedCategory &planned : plan->categories()) {
        const auto written = writer.writeCategory(planned.category, planned.groups, true);
        if (!written) {
            return fail(written.error());
        }
        Output::success(text(QFileInfo(*written).fileName()), text("(" + items(planned.groups.size()) + ")"));
        categories.append(planned.category);
    }

    const auto assignments = writer.assignToTraders(categories);
    if (!assignments) {
        return fail(assignments.error());
    }
    for (const TraderAssignment &assignment : *assignments) {
        Output::success(text("Trader " + assignment.trader), text(assignment.categories.join(", ")));
    }
    Output::note("Restart the server to load the new market files");
    return 0;
}

void CommandLine::printPlan(const TraderPlan &plan, const ExpansionMarketWriter &writer, bool verbose) {
    int groups = 0;
    int estimated = 0;
    for (const PlannedCategory &planned : plan.categories()) {
        const QString trader = planned.category.templateCategory.isEmpty() ? "no trader" : "traders like " + planned.category.templateCategory;
        Output::section(text(writer.marketName(planned.category) + ".json"),
                        text(items(planned.groups.size()) + " · " + trader));
        const bool anyVariants = std::ranges::any_of(planned.groups, [](const PricedGroup &priced) { return !priced.group.variants.isEmpty(); });
        const bool anyEstimated = std::ranges::any_of(planned.groups, [](const PricedGroup &priced) { return priced.estimated; });
        std::vector<std::string> headers{"Item", "Max", "Min"};
        std::vector<Align> align{Align::Left, Align::Right, Align::Right};
        if (anyVariants) {
            headers.emplace_back("Variants");
            align.push_back(Align::Right);
        }
        if (anyEstimated) {
            headers.emplace_back("Price");
            align.push_back(Align::Left);
        }
        Table table(headers, align);
        for (const PricedGroup &priced : planned.groups) {
            std::vector<std::string> row{text(priced.group.base.name), text(QString::number(priced.maxPrice)),
                                         text(QString::number(priced.minPrice))};
            if (anyVariants) {
                row.push_back(priced.group.variants.isEmpty() ? std::string() : "+" + text(QString::number(priced.group.variants.size())));
            }
            if (anyEstimated) {
                row.push_back(priced.estimated ? Style::paint("●", Theme::accent) + " estimated" : std::string());
            }
            table.addRow(std::move(row));
            estimated += priced.estimated ? 1 : 0;
        }
        table.print();
        groups += static_cast<int>(planned.groups.size());
    }

    QMap<int, QStringList> excluded;
    for (const ExcludedEntry &entry : plan.excluded()) {
        excluded[static_cast<int>(entry.reason)].append(entry.entry.name);
    }

    Output::section("Excluded", text(QString::number(plan.excluded().size())));
    if (excluded.isEmpty()) {
        Output::muted("none");
    }
    std::vector<std::pair<std::string, std::string>> rows;
    for (auto it = excluded.cbegin(); it != excluded.cend(); ++it) {
        QString value = QString::number(it.value().size());
        if (!verbose) {
            value += " (" + it.value().mid(0, ExampleCount).join(", ") + (it.value().size() > ExampleCount ? ", ..." : "") + ")";
        }
        rows.emplace_back(text(reasonText(static_cast<ExclusionReason>(it.key()))), text(value));
    }
    Output::keyValue(rows);
    if (verbose) {
        for (auto it = excluded.cbegin(); it != excluded.cend(); ++it) {
            Output::muted(text(reasonText(static_cast<ExclusionReason>(it.key())) + ": " + it.value().join(", ")));
        }
    }

    Terminal::write("\n");
    Output::info(text("Prefix " + plan.prefix()),
                 text(QString("%1 files · %2 items · %3 estimated prices · %4 excluded")
                          .arg(plan.categories().size())
                          .arg(groups)
                          .arg(estimated)
                          .arg(plan.excluded().size())));
}

std::optional<int> CommandLine::parse(QCommandLineParser &parser, const QList<QCommandLineOption> &options, HelpFormatter &help,
                                      const QStringList &arguments) {
    const QCommandLineOption helpOption({"h", "help"}, "Shows this help");
    const QCommandLineOption colorOption("color", "Colors: auto, always or never", "mode", "auto");
    parser.addOptions(options);
    parser.addOptions({helpOption, colorOption});

    QList<QCommandLineOption> all = options;
    all << helpOption << colorOption;
    addOptions(help, all);

    const bool parsed = parser.parse(arguments);
    if (parser.isSet(colorOption) && !Terminal::setColorMode(text(parser.value(colorOption)))) {
        return fail(QString("Unknown color mode \"%1\", use auto, always or never").arg(parser.value(colorOption)));
    }
    if (parser.isSet(helpOption)) {
        help.print();
        return 0;
    }
    if (!parsed) {
        return fail(parser.errorText());
    }
    return std::nullopt;
}

void CommandLine::addOptions(HelpFormatter &help, const QList<QCommandLineOption> &options) {
    for (const QCommandLineOption &option : options) {
        QStringList flags;
        for (const QString &name : option.names()) {
            flags.append((name.size() == 1 ? "-" : "--") + name);
        }
        const QString indent = option.names().first().size() == 1 ? QString() : QString(4, ' ');
        help.option(text(indent + flags.join(", ")), text(option.description()), text(option.valueName()));
    }
}

int CommandLine::fail(const QString &message) {
    Output::error(text(message));
    return 1;
}

QString CommandLine::reasonText(ExclusionReason reason) {
    switch (reason) {
    case ExclusionReason::InMarket:
        return "already in market";
    case ExclusionReason::AdminItem:
        return "admin item";
    case ExclusionReason::Template:
        return "template entry";
    case ExclusionReason::WorldObject:
        return "world object";
    case ExclusionReason::EventItem:
        return "event or quest item";
    case ExclusionReason::ItemState:
        return "item state";
    case ExclusionReason::Crafted:
        return "crafted";
    case ExclusionReason::ExcludePattern:
        return "--exclude";
    }
    return {};
}