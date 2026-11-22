#include "command_line.h"

#include "cli/kd/confirm.h"
#include "cli/kd/help_formatter.h"
#include "cli/kd/logo.h"
#include "cli/kd/multi_select.h"
#include "cli/kd/output.h"
#include "cli/kd/select.h"
#include "cli/kd/spinner.h"
#include "cli/kd/style.h"
#include "cli/kd/table.h"
#include "cli/kd/terminal.h"
#include "core/day_night_cycle.h"
#include "core/guid.h"
#include "core/installed_mod.h"
#include "core/server_directory.h"
#include "core/service_installer.h"
#include "core/whitelist.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>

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
            .command("trader", "Generates Expansion market categories from the types of one source")
            .command("launch", "Builds the DayZ server launch line from the installed mods");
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
    if (command == "launch") {
        return runLaunch(arguments);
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

int CommandLine::runLaunch(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption portOption("port", "Game port, default 2302", "port");
    const QCommandLineOption cpuCountOption("cpu-count", "Adds -cpuCount with the number of cores", "count");
    const QCommandLineOption limitFpsOption("limit-fps", "Adds -limitFPS with the server frame limit (max 200)", "fps");
    const QCommandLineOption platformOption("platform", "Executable for windows or linux instead of the current system",
                                            "system");
    const QCommandLineOption firstOption("first", "Loads mods matching the pattern right after the frameworks, repeatable",
                                         "pattern");
    const QCommandLineOption serverModOption("server-mod", "Loads mods matching the pattern with -serverMod, repeatable",
                                             "pattern");
    const QCommandLineOption clientModOption("client-mod", "Loads mods matching the pattern with -mod, repeatable", "pattern");
    const QCommandLineOption excludeOption("exclude", "Leaves out mods matching the pattern (* and ?), repeatable", "pattern");
    const QCommandLineOption includeOption("include", "Keeps mods matching the pattern even if excluded, repeatable",
                                           "pattern");
    const QCommandLineOption saveOption("save", "Saves the line as service or sh (Linux), bat or ps1 (Windows)", "format");
    const QCommandLineOption nameOption("name", "Name of the systemd service, default dayz-server", "unit");
    const QCommandLineOption overwriteOption("overwrite", "Replaces an existing service or start script");
    const QCommandLineOption enableOption("enable", "Enables and starts the service without asking");
    HelpFormatter help(std::string(Name) + " launch", version(), "Builds the DayZ server launch line from the installed mods");
    help.usage("[options]   patterns match folder, mod name or workshop ID");
    if (const auto stop = parse(parser, {portOption, cpuCountOption, limitFpsOption, platformOption, firstOption, serverModOption,
                                         clientModOption, excludeOption, includeOption, saveOption, nameOption, overwriteOption,
                                         enableOption},
                                help, arguments)) {
        return *stop;
    }
    if (parser.positionalArguments().size() > 1) {
        help.print();
        return 1;
    }

    LaunchOptions options;
    options.platform = LaunchParameters::currentPlatform();
    if (parser.isSet(platformOption)) {
        const QString platform = parser.value(platformOption).toLower();
        if (platform != "windows" && platform != "linux") {
            return fail(QString("Unknown platform \"%1\", use windows or linux").arg(parser.value(platformOption)));
        }
        options.platform = platform == "windows" ? Platform::Windows : Platform::Linux;
    }
    std::optional<int> port;
    if (!number(parser, portOption, 65535, port) || !number(parser, cpuCountOption, 512, options.cpuCount) ||
        !number(parser, limitFpsOption, 200, options.limitFps)) {
        return 1;
    }
    options.port = port.value_or(LaunchParameters::DefaultPort);
    const QList<LaunchFormat> formats = LaunchScript::formats(options.platform);
    std::optional<LaunchFormat> save;
    if (parser.isSet(saveOption)) {
        const QMap<QString, LaunchFormat> names{{"service", LaunchFormat::Service}, {"sh", LaunchFormat::Shell},
                                                {"bat", LaunchFormat::Batch}, {"ps1", LaunchFormat::PowerShell}};
        const QString value = parser.value(saveOption).toLower();
        if (!names.contains(value) || !formats.contains(names.value(value))) {
            return fail(QString("Unknown format \"%1\" for this platform, use %2")
                            .arg(parser.value(saveOption), options.platform == Platform::Windows ? "bat or ps1" : "service or sh"));
        }
        save = names.value(value);
    }
    const QString unitName = parser.isSet(nameOption) ? parser.value(nameOption) : QString(LaunchScript::DefaultUnitName);
    static const QRegularExpression unitPattern("^[A-Za-z0-9_.@-]+$");
    if (!unitPattern.match(unitName).hasMatch()) {
        return fail(QString("Invalid service name \"%1\", use letters, digits and _ . @ -").arg(unitName));
    }
    options.first = parser.values(firstOption);
    options.serverMods = parser.values(serverModOption);
    options.clientMods = parser.values(clientModOption);

    const auto server = ServerDirectory::open(QDir::currentPath());
    if (!server) {
        return fail(server.error());
    }
    const auto installed = InstalledMod::scan(server->rootPath());
    if (!installed) {
        return fail(installed.error());
    }
    QList<InstalledMod> mods = LaunchParameters::order(
        LaunchParameters::filter(*installed, parser.values(excludeOption), parser.values(includeOption)), options.first);

    if (Terminal::interactive() && !mods.isEmpty()) {
        std::vector<Choice> choices;
        std::vector<std::size_t> all;
        for (const InstalledMod &mod : mods) {
            all.push_back(choices.size());
            choices.push_back({text(mod.name()), text(mod.folder())});
        }
        const auto chosen = MultiSelect("Choose the mods to load", std::move(choices)).selected(all).run();
        if (!chosen) {
            return 1;
        }
        QList<InstalledMod> kept;
        for (const std::size_t index : *chosen) {
            kept.append(mods.at(static_cast<qsizetype>(index)));
        }
        mods = kept;
    }

    const QStringList launchArguments = LaunchParameters::arguments(*server, mods, options);
    const QString line = LaunchParameters::commandLine(launchArguments, options.platform);
    const LaunchScript script(*server, launchArguments);
    const auto saveAs = [&](LaunchFormat format) {
        return format == LaunchFormat::Service ? installService(script, unitName, parser.isSet(overwriteOption), parser.isSet(enableOption))
                                               : writeScript(script, format, parser.isSet(overwriteOption));
    };
    if (!Terminal::interactive()) {
        Terminal::write(text(line) + "\n");
        return save ? saveAs(*save) : 0;
    }

    Output::section("Mods", text(QString::number(mods.size())));
    if (mods.isEmpty()) {
        Output::muted("No mods, the server starts vanilla");
    } else {
        Table table({"Pos", "Name", "Folder", "Type"}, {Align::Right});
        int position = 0;
        for (const InstalledMod &mod : mods) {
            table.addRow({std::to_string(++position), text(mod.name()), text(mod.folder()),
                          LaunchParameters::isServerMod(mod, options) ? "serverMod" : "mod"});
        }
        table.print();
    }
    Output::section("Launch line", options.platform == Platform::Windows ? "Windows" : "Linux");
    Terminal::write(text(line) + "\n");

    if (!save) {
        std::vector<Choice> choices;
        for (const LaunchFormat format : formats) {
            const QString target = format == LaunchFormat::Service ? ServiceInstaller(unitName).unitPath() : "in the server folder";
            choices.push_back({format == LaunchFormat::Service ? "systemd service" : text(LaunchScript::fileName(format)), text(target)});
        }
        choices.push_back({"Only show the line", {}});
        Terminal::write("\n");
        const auto chosen = Select("Save the launch line as", std::move(choices)).run();
        if (!chosen) {
            return 1;
        }
        if (*chosen >= static_cast<std::size_t>(formats.size())) {
            return 0;
        }
        save = formats.at(static_cast<qsizetype>(*chosen));
    }
    return saveAs(*save);
}

int CommandLine::installService(const LaunchScript &script, const QString &name, bool overwrite, bool enable) {
    const auto user = ServiceInstaller::serviceUser();
    if (!user) {
        return fail(user.error());
    }
    const QString executable = script.executablePath(LaunchFormat::Service);
    if (!QFile::exists(executable)) {
        Output::warn("DayZServer not found", text(executable));
    }

    const ServiceInstaller installer(name);
    if (installer.exists() && !overwrite) {
        if (!Terminal::interactive()) {
            return fail("Already existing, nothing installed (use --overwrite): " + installer.unitPath());
        }
        const auto replace = Confirm(text("Replace " + installer.unitPath() + "?")).ask();
        if (!replace || !*replace) {
            Output::note("Nothing installed");
            return replace ? 0 : 1;
        }
    }

    if (ServiceInstaller::usesSudo()) {
        Output::info("sudo asks for your password to install the service");
    }
    if (const auto installed = installer.install(script.content(LaunchFormat::Service, *user)); !installed) {
        return fail(installed.error());
    }
    Output::success(text("Installed " + installer.unitPath()), text("runs as " + *user));

    bool start = enable;
    if (!start && Terminal::interactive()) {
        const auto confirmed = Confirm("Enable and start the service now?", true).ask();
        if (!confirmed) {
            return 1;
        }
        start = *confirmed;
    }
    if (start) {
        if (const auto enabled = installer.enable(); !enabled) {
            return fail(enabled.error());
        }
        Output::success(text("Enabled and started " + name + ".service"));
    } else {
        Output::note(text("Start it with: sudo systemctl enable --now " + name));
    }
    Output::muted(text("Status: systemctl status " + name + "   Logs: journalctl -u " + name + " -f"));
    return 0;
}

int CommandLine::writeScript(const LaunchScript &script, LaunchFormat format, bool overwrite) {
    const QString name = LaunchScript::fileName(format);
    bool replace = overwrite;
    if (!replace && QFile::exists(QDir::current().filePath(name))) {
        if (!Terminal::interactive()) {
            return fail("Already existing, nothing written (use --overwrite): " + name);
        }
        const auto confirmed = Confirm(text("Replace " + name + "?")).ask();
        if (!confirmed || !*confirmed) {
            Output::note("Nothing written");
            return confirmed ? 0 : 1;
        }
        replace = true;
    }
    const auto written = script.write(format, replace);
    if (!written) {
        return fail(written.error());
    }
    Output::success(text("Wrote " + name));
    switch (format) {
    case LaunchFormat::Shell:
        Output::note("Start it with: ./start_server.sh");
        break;
    case LaunchFormat::Batch:
        Output::note("Start it with a double click on start_server.bat");
        break;
    case LaunchFormat::PowerShell:
        Output::note("Start it with: powershell -ExecutionPolicy Bypass -File start_server.ps1");
        break;
    case LaunchFormat::Service:
        break;
    }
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

bool CommandLine::number(const QCommandLineParser &parser, const QCommandLineOption &option, int maximum,
                         std::optional<int> &target) {
    if (!parser.isSet(option)) {
        return true;
    }
    bool valid = false;
    const int value = parser.value(option).toInt(&valid);
    if (!valid || value < 1 || value > maximum) {
        fail(QString("Invalid value \"%1\" for --%2, use 1 to %3").arg(parser.value(option), option.names().first()).arg(maximum));
        return false;
    }
    target = value;
    return true;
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