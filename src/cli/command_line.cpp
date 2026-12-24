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
#include "cli/kd/texts.h"
#include "core/day_night_cycle.h"
#include "core/guid.h"
#include "core/installed_mod.h"
#include "core/server_directory.h"
#include "core/service_installer.h"
#include "core/trader_config.h"
#include "core/trader_plus_config.h"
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

    QString files(qsizetype count) {
        return count == 1 ? CommandLine::tr("1 file") : CommandLine::tr("%1 files").arg(count);
    }

    QString categoryCount(qsizetype count) {
        return count == 1 ? CommandLine::tr("1 category") : CommandLine::tr("%1 categories").arg(count);
    }

    QString items(qsizetype count) {
        return count == 1 ? CommandLine::tr("1 item") : CommandLine::tr("%1 items").arg(count);
    }

    std::string version() {
        return "v" + text(QCoreApplication::applicationVersion());
    }
}

int CommandLine::run(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption languageOption("lang", {}, "language");
    QCommandLineParser languageParser;
    languageParser.addOption(languageOption);
    languageParser.parse(arguments);
    if (languageParser.isSet(languageOption)) {
        const QString language = languageParser.value(languageOption).toLower();
        if (language != "en" && language != "de") {
            return fail(QString("Unknown language \"%1\", use en or de").arg(languageParser.value(languageOption)));
        }
        Texts::setGerman(language == "de");
    }
    if (m_translator.load(Texts::get().german ? "dzgen_de" : "dzgen_en", ":/i18n")) {
        QCoreApplication::installTranslator(&m_translator);
    }

    const QCommandLineOption helpOption({"h", "help"}, tr("Shows this help"));
    const QCommandLineOption versionOption({"v", "version"}, tr("Shows the version"));
    const QCommandLineOption colorOption("color", tr("Colors: auto, always or never"), tr("mode"), "auto");
    const QCommandLineOption languageHelpOption("lang", tr("Language: en or de, default from LANG"), tr("language"));
    parser.addOptions({helpOption, versionOption, colorOption, languageHelpOption});
    parser.parse(arguments);
    if (parser.isSet(colorOption) && !Terminal::setColorMode(text(parser.value(colorOption)))) {
        return fail(tr("Unknown color mode \"%1\", use auto, always or never").arg(parser.value(colorOption)));
    }

    const QStringList positional = parser.positionalArguments();
    if (positional.isEmpty()) {
        if (parser.isSet(versionOption)) {
            Terminal::write(std::string(Name) + " " + version() + "\n");
            return 0;
        }
        HelpFormatter help(Name, version(), text(tr("Generator for DayZ server files")));
        help.usage(text(tr("<command> [options]")))
                .command("guid", text(
                             tr("Generates the GUID of a SteamID64, adds it to or removes it from whitelist.txt")))
                .command("dnc", text(tr("Calculates the time accelerations for a day and night duration")))
                .command("trader", text(tr("Generates trader categories from the types of one source")))
                .command("eco", text(tr("Multiplies the loot of the whole server and adjusts the trader prices")))
                .command("launch", text(tr("Builds the DayZ server launch line from the installed mods")));
        addOptions(help, {helpOption, versionOption, colorOption, languageHelpOption});
        Output::banner(Logo::lines, text(tr("DayZ server generator")));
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
    if (command == "eco") {
        return runEconomy(arguments);
    }
    if (command == "launch") {
        return runLaunch(arguments);
    }
    return fail(tr("Unknown command \"%1\", use --help").arg(command));
}

int CommandLine::runGuid(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption addOption("add", tr("Adds the GUID to whitelist.txt of the server in the current folder"));
    const QCommandLineOption removeOption(
        "remove", tr("Removes the GUID from whitelist.txt of the server in the current folder"));
    const QCommandLineOption commentOption("comment", tr("Comment written behind the GUID when adding"), tr("text"));
    HelpFormatter help(std::string(Name) + " guid", version(), text(tr("Generates the GUID of a SteamID64")));
    help.usage(text(tr("<steamid> [options]")));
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
        return fail(tr("--add and --remove cannot be used together"));
    }

    const auto guid = Guid::generate(positional.at(1));
    if (!guid) {
        return fail(guid.error());
    }
    if (Terminal::interactive()) {
        Output::section("GUID");
        Output::value(text(*guid));
    } else {
        Terminal::write(text(*guid) + "\n");
    }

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
        Output::success(text(add ? tr("Added to whitelist.txt") : tr("Removed from whitelist.txt")));
    }

    if (whitelist->contains(*guid)) {
        Output::info(text(tr("Whitelisted")));
    } else {
        Output::muted(text(tr("Not whitelisted")));
    }
    return 0;
}

int CommandLine::runDayNightCycle(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption writeOption(
        "write", tr("Writes the values to serverDZ.cfg of the server in the current folder"));
    HelpFormatter help(std::string(Name) + " dnc", version(),
                       text(tr("Calculates the time accelerations for a day and night duration")));
    help.usage(text(tr("<day> <night> [options]   e.g. 2h 30min")));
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

    Output::success(text(tr("Saved to serverDZ.cfg")), text(server->configPath()));
    return 0;
}

int CommandLine::runLaunch(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption portOption("port", tr("Game port, default 2302"), tr("port"));
    const QCommandLineOption cpuCountOption("cpu-count", tr("Adds -cpuCount with the number of cores"), tr("count"));
    const QCommandLineOption limitFpsOption("limit-fps", tr("Adds -limitFPS with the server frame limit (max 200)"),
                                            tr("fps"));
    const QCommandLineOption platformOption(
        "platform", tr("Executable for windows or linux instead of the current system"),
        tr("system"));
    const QCommandLineOption firstOption(
        "first", tr("Loads mods matching the pattern right after the frameworks, repeatable"),
        tr("pattern"));
    const QCommandLineOption serverModOption("server-mod",
                                             tr("Loads mods matching the pattern with -serverMod, repeatable"),
                                             tr("pattern"));
    const QCommandLineOption clientModOption("client-mod", tr("Loads mods matching the pattern with -mod, repeatable"),
                                             tr("pattern"));
    const QCommandLineOption excludeOption("exclude", tr("Leaves out mods matching the pattern (* and ?), repeatable"),
                                           tr("pattern"));
    const QCommandLineOption includeOption(
        "include", tr("Keeps mods matching the pattern even if excluded, repeatable"),
        tr("pattern"));
    const QCommandLineOption saveOption("save", tr("Saves the line as service or sh (Linux), bat or ps1 (Windows)"),
                                        tr("format"));
    const QCommandLineOption nameOption("name", tr("Name of the systemd service, default dayz-server"), tr("unit"));
    const QCommandLineOption overwriteOption("overwrite", tr("Replaces an existing service or start script"));
    const QCommandLineOption enableOption("enable", tr("Enables and starts the service without asking"));
    HelpFormatter help(std::string(Name) + " launch", version(),
                       text(tr("Builds the DayZ server launch line from the installed mods")));
    help.usage(text(tr("[options]   patterns match folder, mod name or workshop ID")));
    if (const auto stop = parse(parser, {
                                    portOption, cpuCountOption, limitFpsOption, platformOption, firstOption,
                                    serverModOption,
                                    clientModOption, excludeOption, includeOption, saveOption, nameOption,
                                    overwriteOption,
                                    enableOption
                                },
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
            return fail(tr("Unknown platform \"%1\", use windows or linux").arg(parser.value(platformOption)));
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
        const QMap<QString, LaunchFormat> names{
            {"service", LaunchFormat::Service}, {"sh", LaunchFormat::Shell},
            {"bat", LaunchFormat::Batch}, {"ps1", LaunchFormat::PowerShell}
        };
        const QString value = parser.value(saveOption).toLower();
        if (!names.contains(value) || !formats.contains(names.value(value))) {
            return fail(options.platform == Platform::Windows
                            ? tr("Unknown format \"%1\" for Windows, use bat or ps1").arg(parser.value(saveOption))
                            : tr("Unknown format \"%1\" for Linux, use service or sh").arg(parser.value(saveOption)));
        }
        save = names.value(value);
    }
    const QString unitName = parser.isSet(nameOption)
                                 ? parser.value(nameOption)
                                 : QString(LaunchScript::DefaultUnitName);
    static const QRegularExpression unitPattern("^[A-Za-z0-9_.@-]+$");
    if (!unitPattern.match(unitName).hasMatch()) {
        return fail(tr("Invalid service name \"%1\", use letters, digits and _ . @ -").arg(unitName));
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
        LaunchParameters::filter(*installed, parser.values(excludeOption), parser.values(includeOption)),
        options.first);

    if (Terminal::interactive() && !mods.isEmpty()) {
        std::vector<Choice> choices;
        std::vector<std::size_t> all;
        for (const InstalledMod &mod: mods) {
            all.push_back(choices.size());
            choices.push_back({text(mod.name()), text(mod.folder())});
        }
        const auto chosen = MultiSelect(text(tr("Choose the mods to load")), std::move(choices)).selected(all).run();
        if (!chosen) {
            return 1;
        }
        QList<InstalledMod> kept;
        for (const std::size_t index: *chosen) {
            kept.append(mods.at(static_cast<qsizetype>(index)));
        }
        mods = kept;
    }

    const QStringList launchArguments = LaunchParameters::arguments(*server, mods, options);
    const QString line = LaunchParameters::commandLine(launchArguments, options.platform);
    const LaunchScript script(*server, launchArguments);
    const auto saveAs = [&](LaunchFormat format) {
        return format == LaunchFormat::Service
                   ? installService(script, unitName, parser.isSet(overwriteOption), parser.isSet(enableOption))
                   : writeScript(script, format, parser.isSet(overwriteOption));
    };
    if (!Terminal::interactive()) {
        Terminal::write(text(line) + "\n");
        return save ? saveAs(*save) : 0;
    }

    Output::section(text(tr("Mods")), text(QString::number(mods.size())));
    if (mods.isEmpty()) {
        Output::muted(text(tr("No mods, the server starts vanilla")));
    } else {
        Table table({text(tr("Pos")), text(tr("Name")), text(tr("Folder")), text(tr("Type"))}, {Align::Right});
        int position = 0;
        for (const InstalledMod &mod: mods) {
            table.addRow({
                std::to_string(++position), text(mod.name()), text(mod.folder()),
                LaunchParameters::isServerMod(mod, options) ? "serverMod" : "mod"
            });
        }
        table.print();
    }
    Output::section(text(tr("Launch line")), options.platform == Platform::Windows ? "Windows" : "Linux");
    Output::value(text(line));

    if (!save) {
        std::vector<Choice> choices;
        for (const LaunchFormat format: formats) {
            const QString target = format == LaunchFormat::Service
                                       ? ServiceInstaller(unitName).unitPath()
                                       : tr("in the server folder");
            choices.push_back({
                format == LaunchFormat::Service ? "systemd service" : text(LaunchScript::fileName(format)), text(target)
            });
        }
        choices.push_back({text(tr("Only show the line")), {}});
        const auto chosen = Select(text(tr("Save the launch line as")), std::move(choices)).run();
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
        Output::warn(text(tr("DayZServer not found")), text(executable));
    }

    const ServiceInstaller installer(name);
    if (installer.exists() && !overwrite) {
        if (!Terminal::interactive()) {
            return fail(tr("Already existing, nothing installed (use --overwrite): %1").arg(installer.unitPath()));
        }
        const auto replace = Confirm(text(tr("Replace %1?").arg(installer.unitPath()))).ask();
        if (!replace || !*replace) {
            Output::note(text(tr("Nothing installed")));
            return replace ? 0 : 1;
        }
    }

    if (ServiceInstaller::usesSudo()) {
        Output::info(text(tr("sudo asks for your password to install the service")));
    }
    if (const auto installed = installer.install(script.content(LaunchFormat::Service, *user)); !installed) {
        return fail(installed.error());
    }
    Output::success(text(tr("Installed %1").arg(installer.unitPath())), text(tr("runs as %1").arg(*user)));

    bool start = enable;
    if (!start && Terminal::interactive()) {
        const auto confirmed = Confirm(text(tr("Enable and start the service now?")), true).ask();
        if (!confirmed) {
            return 1;
        }
        start = *confirmed;
    }
    if (start) {
        if (const auto enabled = installer.enable(); !enabled) {
            return fail(enabled.error());
        }
        Output::success(text(tr("Enabled and started %1.service").arg(name)));
    } else {
        Output::note(text(tr("Start it with: %1").arg("sudo systemctl enable --now " + name)));
    }
    Output::muted(text(tr("Status: %1   Logs: %2").arg("systemctl status " + name, "journalctl -u " + name + " -f")));
    return 0;
}

int CommandLine::writeScript(const LaunchScript &script, LaunchFormat format, bool overwrite) {
    const QString name = LaunchScript::fileName(format);
    bool replace = overwrite;
    if (!replace && QFile::exists(QDir::current().filePath(name))) {
        if (!Terminal::interactive()) {
            return fail(tr("Already existing, nothing written (use --overwrite): %1").arg(name));
        }
        const auto confirmed = Confirm(text(tr("Replace %1?").arg(name))).ask();
        if (!confirmed || !*confirmed) {
            Output::note(text(tr("Nothing written")));
            return confirmed ? 0 : 1;
        }
        replace = true;
    }
    const auto written = script.write(format, replace);
    if (!written) {
        return fail(written.error());
    }
    Output::success(text(tr("Wrote %1").arg(name)));
    switch (format) {
        case LaunchFormat::Shell:
            Output::note(text(tr("Start it with: %1").arg("./start_server.sh")));
            break;
        case LaunchFormat::Batch:
            Output::note(text(tr("Start it with a double click on %1").arg("start_server.bat")));
            break;
        case LaunchFormat::PowerShell:
            Output::note(
                text(tr("Start it with: %1").arg("powershell -ExecutionPolicy Bypass -File start_server.ps1")));
            break;
        case LaunchFormat::Service:
            break;
    }
    return 0;
}

int CommandLine::runTrader(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption formatOption(
        "format", tr("Trade system: expansion, trader or traderplus, default detected"),
        tr("system"));
    const QCommandLineOption traderOption("trader", tr("Trader for categories without a matching trader (name or Id)"),
                                          tr("trader"));
    const QCommandLineOption dryRunOption("dry-run", tr("Shows the preview without writing anything"));
    const QCommandLineOption verboseOption("verbose", tr("Lists every excluded entry instead of a summary"));
    const QCommandLineOption overwriteOption("overwrite", tr("Replaces existing categories of the same name"));
    const QCommandLineOption prefixOption("prefix", tr("Prefix for the category names instead of the detected one"),
                                          tr("name"));
    const QCommandLineOption excludeOption("exclude", tr("Excludes entries matching the pattern (* and ?), repeatable"),
                                           tr("pattern"));
    const QCommandLineOption includeOption(
        "include", tr("Keeps entries matching the pattern even if excluded, repeatable"),
        tr("pattern"));
    HelpFormatter help(std::string(Name) + " trader", version(),
                       text(tr("Generates trader categories from the types of one source")));
    help.usage(text(tr("[source] [options]   without source: choose or list the sources")));
    if (const auto stop = parse(parser, {
                                    formatOption, traderOption, dryRunOption, verboseOption, overwriteOption,
                                    prefixOption,
                                    excludeOption, includeOption
                                },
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

    const QList<TradeTarget> targets = TraderPlan::targets(*server);
    if (targets.isEmpty()) {
        return fail(
            tr("No trade system found in %1 (Expansion market, Trader or TraderPlus)").arg(server->profilesPath()));
    }
    const QList<std::pair<QString, TradeTarget> > formats{
        {"expansion", TradeTarget::Expansion}, {"trader", TradeTarget::Trader}, {"traderplus", TradeTarget::TraderPlus}
    };
    TradeTarget target = targets.first();
    if (parser.isSet(formatOption)) {
        const QString value = parser.value(formatOption).toLower();
        const auto format = std::ranges::find(formats, value, &std::pair<QString, TradeTarget>::first);
        if (format == formats.end()) {
            return fail(
                tr("Unknown trade system \"%1\", use expansion, trader or traderplus").arg(parser.value(formatOption)));
        }
        if (!targets.contains(format->second)) {
            return fail(tr("%1 not found in %2").arg(targetName(format->second), server->profilesPath()));
        }
        target = format->second;
    } else if (targets.size() > 1) {
        if (!Terminal::interactive()) {
            return fail(tr("Several trade systems found, choose one with --format"));
        }
        std::vector<Choice> choices;
        for (const TradeTarget found: targets) {
            choices.push_back({text(targetName(found)), {}});
        }
        const auto chosen = Select(text(tr("Choose the trade system")), std::move(choices)).run();
        if (!chosen) {
            return 1;
        }
        target = targets.at(static_cast<qsizetype>(*chosen));
    }

    QString source = positional.value(1);
    if (source.isEmpty()) {
        const auto sources = TraderPlan::sources(*server);
        if (!sources) {
            return fail(sources.error());
        }
        if (!Terminal::interactive()) {
            Output::section(text(tr("Available sources")), text(QString::number(sources->size())));
            for (const QString &name: *sources) {
                Terminal::write("  " + text(name) + "\n");
            }
            Output::muted(text(tr("Run: %1").arg(tr("dzgen trader <source> --dry-run"))));
            return 0;
        }
        std::vector<Choice> choices;
        for (const QString &name: *sources) {
            choices.push_back({text(name), {}});
        }
        const auto chosen = Select(text(tr("Choose a source")), std::move(choices)).run();
        if (!chosen) {
            return 1;
        }
        source = sources->at(static_cast<qsizetype>(*chosen));
    }

    const std::optional<QString> prefix =
            parser.isSet(prefixOption) ? std::optional<QString>(parser.value(prefixOption)) : std::nullopt;
    std::optional<Spinner> spinner(std::in_place,
                                   text(tr("Reading types and %1 of %2").arg(targetName(target), source)));
    const auto plan =
            TraderPlan::create(*server, target, source, parser.values(excludeOption), parser.values(includeOption),
                               prefix);
    if (!plan) {
        spinner.reset();
        return fail(plan.error());
    }
    spinner->succeed(text(tr("Read %1").arg(source)));
    spinner.reset();

    const QString traderValue = parser.value(traderOption);
    const bool dryRun = parser.isSet(dryRunOption);
    const bool overwrite = parser.isSet(overwriteOption);
    const bool verbose = parser.isSet(verboseOption);
    switch (target) {
        case TradeTarget::Expansion:
            return writeExpansion(*server, *plan, dryRun, overwrite, verbose);
        case TradeTarget::Trader:
            return writeTraderMod(*server, *plan, traderValue, dryRun, overwrite, verbose);
        case TradeTarget::TraderPlus:
            return writeTraderPlus(*server, *plan, traderValue, dryRun, overwrite, verbose);
    }
    return 1;
}

int CommandLine::runEconomy(const QStringList &arguments) {
    QCommandLineParser parser;
    const QCommandLineOption dryRunOption("dry-run", tr("Shows the preview without writing anything"));
    const QCommandLineOption excludeOption(
        "exclude", tr("Leaves out types sources matching the pattern (* and ?), repeatable"), tr("pattern"));
    const QCommandLineOption includeOption(
        "include", tr("Only these types sources, or keeps them even if excluded, repeatable"), tr("pattern"));
    HelpFormatter help(std::string(Name) + " eco", version(),
                       text(tr("Multiplies the loot of the whole server and adjusts the trader prices")));
    help.usage(text(tr("[factor] [options]   e.g. 5x or 0.5x, 1x restores the original values")));
    if (const auto stop = parse(parser, {excludeOption, includeOption, dryRunOption}, help, arguments)) {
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
    const auto sources = EconomyScaler::selectSources(*server, parser.values(excludeOption),
                                                      parser.values(includeOption));
    if (!sources) {
        return fail(sources.error());
    }
    const auto current = EconomyScaler::currentFactors(*server);
    if (!current) {
        return fail(current.error());
    }
    const QString currentText = EconomyScaler::rangeText(*current);

    QString input = positional.value(1);
    if (input.isEmpty()) {
        if (!Terminal::interactive()) {
            Terminal::write(text(currentText) + "\n");
            return 0;
        }
        const QStringList factors{"0.5x", "1x", "2x", "3x", "5x", "10x"};
        std::vector<Choice> choices;
        for (const QString &factor: factors) {
            choices.push_back({
                text(factor),
                factor == currentText ? text(tr("current")) : factor == "1x" ? text(tr("original")) : ""
            });
        }
        const auto chosen = Select(text(tr("Choose the loot factor")), std::move(choices)).run();
        if (!chosen) {
            return 1;
        }
        input = factors.at(static_cast<qsizetype>(*chosen));
    }
    const auto factor = EconomyScaler::parseFactor(input);
    if (!factor) {
        return fail(factor.error());
    }

    const QString factorText = EconomyScaler::factorText(*factor);
    QHash<QString, double> factors;
    for (const QString &source: *sources) {
        factors.insert(source, *factor);
    }
    const auto scaler = EconomyScaler::create(*server, factors);
    if (!scaler) {
        return fail(scaler.error());
    }
    if (!scaler->hasChanges() && scaler->factors() == scaler->previousFactors()) {
        Output::info(text(tr("Already at %1").arg(factorText)));
        return 0;
    }

    printEconomy(*scaler);
    if (parser.isSet(dryRunOption)) {
        Output::note(text(tr("Dry run, nothing written")));
        return 0;
    }
    if (Terminal::interactive()) {
        const auto confirmed = Confirm(text(tr("Write %1 now?").arg(factorText))).ask();
        if (!confirmed || !*confirmed) {
            Output::note(text(tr("Nothing written")));
            return confirmed ? 0 : 1;
        }
    }
    if (const auto written = scaler->write(); !written) {
        return fail(written.error());
    }
    Output::success(text(sources->size() == current->size()
                             ? tr("Economy set to %1").arg(factorText)
                             : tr("%1 set to %2").arg(sources->join(", "), factorText)));
    if (!QFile::exists(QDir(server->rootPath()).filePath(EconomyScaler::BackupFileName))) {
        Output::note(text(tr("Original values restored, %1 deleted").arg(EconomyScaler::BackupFileName)));
    } else {
        Output::note(text(tr("Original values are in %1, dzgen eco 1x restores them").arg(
            EconomyScaler::BackupFileName)));
    }
    Output::note(text(tr("Restart the server to load the new values")));
    return 0;
}

void CommandLine::printEconomy(const EconomyScaler &scaler) {
    QList<ScaledItem> loot;
    QList<ScaledItem> prices;
    qsizetype pricesTotal = 0;
    const QHash<QString, double> before = scaler.previousFactors();
    const QHash<QString, double> after = scaler.factors();
    const auto change = [](const QString &from, const QString &to) { return from == to ? to : from + " → " + to; };
    Output::section(text(tr("Economy")),
                    text(change(EconomyScaler::rangeText(before), EconomyScaler::rangeText(after))));
    Table sources({text(tr("Source")), text(tr("Factor")), text(tr("Types")), text(tr("Changed"))},
                  {Align::Left, Align::Right, Align::Right, Align::Right});
    for (const ScaledFile &file: scaler.files()) {
        (file.prices ? prices : loot).append(file.changes);
        if (file.prices) {
            pricesTotal += file.total;
            continue;
        }
        const QFileInfo info(file.path);
        sources.addRow({
            text(info.dir().dirName() + "/" + info.fileName()),
            text(change(EconomyScaler::factorText(before.value(file.source)),
                        EconomyScaler::factorText(after.value(file.source)))),
            text(QString::number(file.total)),
            text(QString::number(file.changes.size()))
        });
    }
    sources.addRow({
        text(tr("Trader prices")), {}, text(QString::number(pricesTotal)), text(QString::number(prices.size()))
    });
    sources.print();

    const auto printExamples = [](const QString &title, const QString &first, const QString &second,
                                  const QList<ScaledItem> &changes) {
        if (changes.isEmpty()) {
            return;
        }
        Output::section(text(title), text(tr("Examples")));
        Table table({text(tr("Item")), text(first), text(second)}, {Align::Left, Align::Right, Align::Right});
        for (const ScaledItem &item: changes.first(std::min<qsizetype>(ExampleCount, changes.size()))) {
            std::vector<std::string> row{text(item.name)};
            for (qsizetype index = 0; index < 2; ++index) {
                row.push_back(index < item.before.size()
                                  ? text(QString("%1 → %2").arg(item.before.at(index)).arg(item.after.at(index)))
                                  : std::string());
            }
            table.addRow(std::move(row));
        }
        table.print();
    };
    printExamples(tr("Loot"), "Nominal", "Min", loot);
    printExamples(tr("Prices"), tr("Buy"), tr("Sell"), prices);
    Terminal::write("\n");
}

int CommandLine::writeExpansion(const ServerDirectory &server, const TraderPlan &plan, bool dryRun, bool overwrite,
                                bool verbose) {
    const ExpansionMarketWriter writer(server.profilesPath(), plan.prefix());
    QList<std::pair<QString, QString> > headings;
    for (const PlannedCategory &planned: plan.categories()) {
        headings.append({
            writer.marketName(planned.category) + ".json",
            planned.category.templateCategory.isEmpty()
                ? tr("no trader")
                : tr("traders like %1").arg(planned.category.templateCategory)
        });
    }
    printPlan(plan, headings, verbose);
    if (plan.categories().isEmpty()) {
        Output::warn(text(tr("Nothing to generate, every entry is excluded")));
        return 0;
    }
    if (dryRun) {
        Output::note(text(tr("Dry run, nothing written")));
        return 0;
    }

    if (!overwrite) {
        QStringList existing;
        for (const PlannedCategory &planned: plan.categories()) {
            const QString file = writer.marketName(planned.category) + ".json";
            if (QFile::exists(QDir(TraderPlan::marketPath(server)).filePath(file))) {
                existing.append(file);
            }
        }
        if (!existing.isEmpty()) {
            return fail(tr("Already existing, nothing written (use --overwrite): %1").arg(existing.join(", ")));
        }
    }

    Output::section(text(tr("Writing")), text(files(plan.categories().size())));
    QList<ItemCategory> categories;
    for (const PlannedCategory &planned: plan.categories()) {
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
    for (const TraderAssignment &assignment: *assignments) {
        Output::success(text(tr("Trader %1").arg(assignment.trader)), text(assignment.categories.join(", ")));
    }
    Output::note(text(tr("Restart the server to load the new market files")));
    return 0;
}

int CommandLine::writeTraderMod(const ServerDirectory &server, const TraderPlan &plan, const QString &traderValue,
                                bool dryRun,
                                bool overwrite, bool verbose) {
    const auto config = TraderConfig::load(TraderPlan::traderPath(server));
    if (!config) {
        return fail(config.error());
    }
    QStringList labels;
    for (const TraderModTrader &trader: config->traders()) {
        labels.append(trader.name);
    }
    if (labels.isEmpty()) {
        return fail(tr("No <Trader> found in %1").arg(TraderConfig::FileName));
    }
    std::optional<qsizetype> fromOption;
    if (!traderValue.isEmpty()) {
        const auto match = std::ranges::find_if(labels, [&traderValue](const QString &label) {
            return label.compare(traderValue, Qt::CaseInsensitive) == 0;
        });
        if (match == labels.end()) {
            return fail(tr("Unknown trader \"%1\", available: %2").arg(traderValue, labels.join(", ")));
        }
        fromOption = std::distance(labels.begin(), match);
    }

    QList<std::optional<qsizetype> > assigned;
    QList<std::pair<QString, QString> > headings;
    for (const PlannedCategory &planned: plan.categories()) {
        const std::optional<qsizetype> trader = config->traderFor(planned.category.templateCategory);
        assigned.append(trader ? trader : fromOption);
        headings.append({
            Categorizer::displayName(plan.prefix(), planned.category),
            assigned.last() ? labels.at(*assigned.last()) : tr("no trader")
        });
    }
    printPlan(plan, headings, verbose);
    if (plan.categories().isEmpty()) {
        Output::warn(text(tr("Nothing to generate, every entry is excluded")));
        return 0;
    }
    if (dryRun) {
        Output::note(text(tr("Dry run, nothing written")));
        return 0;
    }

    const auto fallback = pickFallbackTrader(assigned, labels);
    if (!fallback) {
        return fail(fallback.error());
    }
    QList<TraderModInsertion> insertions;
    QStringList existing;
    const QList<PlannedCategory> categories = plan.categories();
    for (qsizetype index = 0; index < categories.size(); ++index) {
        const PlannedCategory &planned = categories.at(index);
        const QString name = Categorizer::displayName(plan.prefix(), planned.category);
        if (config->hasCategory(name) && !overwrite) {
            existing.append(name);
            continue;
        }
        const std::optional<qsizetype> known = assigned.at(index) ? assigned.at(index) : *fallback;
        const auto trader = known ? std::expected<qsizetype, QString>(*known) : pickTrader(name, labels);
        if (!trader) {
            return fail(trader.error());
        }
        insertions.append({*trader, name, TraderConfig::itemLines(planned.category, planned.groups)});
    }
    if (!existing.isEmpty()) {
        return fail(tr("Already existing, nothing written (use --overwrite): %1").arg(existing.join(", ")));
    }

    const auto written = config->write(insertions, overwrite);
    if (!written) {
        return fail(written.error());
    }
    Output::section(text(tr("Writing")), text(files(written->size())));
    for (const TraderModInsertion &insertion: insertions) {
        Output::success(text(insertion.category),
                        text("→ " + labels.at(insertion.trader) + " (" + items(insertion.itemLines.size()) + ")"));
    }
    for (const QString &path: *written) {
        Output::muted(text(tr("Backup: %1").arg(QFileInfo(path).fileName() + ".bak")));
    }
    Output::note(text(tr("Restart the server to load the new trader categories")));
    return 0;
}

int CommandLine::writeTraderPlus(const ServerDirectory &server, const TraderPlan &plan, const QString &traderValue,
                                 bool dryRun,
                                 bool overwrite, bool verbose) {
    const auto config = TraderPlusConfig::load(TraderPlan::traderPlusPath(server));
    if (!config) {
        return fail(config.error());
    }
    const QList<TraderPlusTrader> traders = config->traders();
    if (traders.isEmpty()) {
        return fail(tr("No traders found in %1").arg(TraderPlusConfig::GeneralFileName));
    }
    QStringList labels;
    for (const TraderPlusTrader &trader: traders) {
        labels.append(QString("%1 · %2 (%3)").arg(QString::number(trader.id), trader.role, trader.name));
    }
    const auto indexOfId = [&traders](int id) -> std::optional<qsizetype> {
        for (qsizetype index = 0; index < traders.size(); ++index) {
            if (traders.at(index).id == id) {
                return index;
            }
        }
        return std::nullopt;
    };
    std::optional<qsizetype> fromOption;
    if (!traderValue.isEmpty()) {
        bool valid = false;
        const int id = traderValue.toInt(&valid);
        fromOption = valid ? indexOfId(id) : std::nullopt;
        if (!fromOption) {
            return fail(tr("Unknown trader Id \"%1\", available: %2").arg(traderValue, labels.join(", ")));
        }
    }

    QList<std::optional<qsizetype> > assigned;
    QList<std::pair<QString, QString> > headings;
    for (const PlannedCategory &planned: plan.categories()) {
        const std::optional<int> id = config->traderFor(planned.category.templateCategory);
        const std::optional<qsizetype> index = id ? indexOfId(*id) : std::nullopt;
        assigned.append(index ? index : fromOption);
        headings.append({
            Categorizer::displayName(plan.prefix(), planned.category),
            assigned.last() ? labels.at(*assigned.last()) : tr("no trader")
        });
    }
    printPlan(plan, headings, verbose);
    if (config->categoryCount() == 0) {
        Output::warn(text(
            tr("%1 has no categories yet, all prices are based on the default price").arg(
                TraderPlusConfig::PriceFileName)));
    }
    if (plan.categories().isEmpty()) {
        Output::warn(text(tr("Nothing to generate, every entry is excluded")));
        return 0;
    }
    if (dryRun) {
        Output::note(text(tr("Dry run, nothing written")));
        return 0;
    }

    const auto fallback = pickFallbackTrader(assigned, labels);
    if (!fallback) {
        return fail(fallback.error());
    }
    QList<TraderPlusInsertion> insertions;
    QStringList existing;
    const QList<PlannedCategory> categories = plan.categories();
    for (qsizetype index = 0; index < categories.size(); ++index) {
        const PlannedCategory &planned = categories.at(index);
        const QString name = Categorizer::displayName(plan.prefix(), planned.category);
        if (config->hasCategory(name) && !overwrite) {
            existing.append(name);
            continue;
        }
        const std::optional<qsizetype> known = assigned.at(index) ? assigned.at(index) : *fallback;
        const auto trader = known ? std::expected<qsizetype, QString>(*known) : pickTrader(name, labels);
        if (!trader) {
            return fail(trader.error());
        }
        insertions.append({traders.at(*trader).id, name, TraderPlusConfig::products(planned.category, planned.groups)});
    }
    if (!existing.isEmpty()) {
        return fail(tr("Already existing, nothing written (use --overwrite): %1").arg(existing.join(", ")));
    }

    const auto written = config->write(insertions, overwrite);
    if (!written) {
        return fail(written.error());
    }
    Output::section(text(tr("Writing")), text(files(written->size())));
    for (const TraderPlusInsertion &insertion: insertions) {
        Output::success(text(insertion.category),
                        text("→ " + labels.at(*indexOfId(insertion.trader)) + " (" + items(insertion.products.size()) +
                             ")"));
    }
    for (const QString &path: *written) {
        Output::muted(text(QFileInfo(path).fileName()));
    }
    Output::note(text(tr("Restart the server to load the new trader categories")));
    return 0;
}

std::expected<std::optional<qsizetype>, QString> CommandLine::pickFallbackTrader(
    const QList<std::optional<qsizetype> > &assigned,
    const QStringList &labels) {
    const auto open = std::ranges::count_if(assigned, [](const std::optional<qsizetype> &trader) { return !trader; });
    if (open == 0 || !Terminal::interactive()) {
        return std::optional<qsizetype>();
    }
    std::vector<Choice> choices;
    for (const QString &label: labels) {
        choices.push_back({text(label), {}});
    }
    choices.push_back({text(tr("Choose per category")), {}});
    const auto chosen = Select(text(tr("Trader for %1 without a matching trader").arg(categoryCount(open))),
                               std::move(choices)).run();
    if (!chosen) {
        return std::unexpected(tr("No trader chosen"));
    }
    if (*chosen >= static_cast<std::size_t>(labels.size())) {
        return std::optional<qsizetype>();
    }
    return std::optional<qsizetype>(static_cast<qsizetype>(*chosen));
}

std::expected<qsizetype, QString> CommandLine::pickTrader(const QString &category, const QStringList &labels) {
    if (!Terminal::interactive()) {
        return std::unexpected(tr("No trader matches %1, choose one with --trader").arg(category));
    }
    std::vector<Choice> choices;
    for (const QString &label: labels) {
        choices.push_back({text(label), {}});
    }
    const auto chosen = Select(text(tr("Choose the trader for %1").arg(category)), std::move(choices)).run();
    if (!chosen) {
        return std::unexpected(tr("No trader chosen for %1").arg(category));
    }
    return static_cast<qsizetype>(*chosen);
}

QString CommandLine::targetName(TradeTarget target) {
    switch (target) {
        case TradeTarget::Expansion:
            return "Expansion Market";
        case TradeTarget::Trader:
            return "Trader";
        case TradeTarget::TraderPlus:
            return "TraderPlus";
    }
    return {};
}

void CommandLine::printPlan(const TraderPlan &plan, const QList<std::pair<QString, QString> > &headings, bool verbose) {
    int groups = 0;
    int estimated = 0;
    const QList<PlannedCategory> categories = plan.categories();
    for (qsizetype index = 0; index < categories.size(); ++index) {
        const PlannedCategory &planned = categories.at(index);
        Output::section(text(headings.at(index).first),
                        text(items(planned.groups.size()) + " · " + headings.at(index).second));
        const bool anyVariants = std::ranges::any_of(planned.groups, [](const PricedGroup &priced) {
            return !priced.group.variants.isEmpty();
        });
        const bool anyEstimated = std::ranges::any_of(planned.groups, [](const PricedGroup &priced) {
            return priced.estimated;
        });
        std::vector<std::string> headers{text(tr("Item")), "Max", "Min"};
        std::vector<Align> align{Align::Left, Align::Right, Align::Right};
        if (anyVariants) {
            headers.emplace_back(text(tr("Variants")));
            align.push_back(Align::Right);
        }
        if (anyEstimated) {
            headers.emplace_back(text(tr("Price")));
            align.push_back(Align::Left);
        }
        Table table(headers, align);
        for (const PricedGroup &priced: planned.groups) {
            std::vector<std::string> row{
                text(priced.group.base.name), text(QString::number(priced.maxPrice)),
                text(QString::number(priced.minPrice))
            };
            if (anyVariants) {
                row.push_back(priced.group.variants.isEmpty()
                                  ? std::string()
                                  : "+" + text(QString::number(priced.group.variants.size())));
            }
            if (anyEstimated) {
                row.push_back(priced.estimated
                                  ? Style::paint("●", Theme::accent) + " " + text(tr("estimated"))
                                  : std::string());
            }
            table.addRow(std::move(row));
            estimated += priced.estimated ? 1 : 0;
        }
        table.print();
        groups += static_cast<int>(planned.groups.size());
    }

    QMap<int, QStringList> excluded;
    for (const ExcludedEntry &entry: plan.excluded()) {
        excluded[static_cast<int>(entry.reason)].append(entry.entry.name);
    }

    Output::section(text(tr("Excluded")), text(QString::number(plan.excluded().size())));
    if (excluded.isEmpty()) {
        Output::muted(text(tr("none")));
    }
    std::vector<std::pair<std::string, std::string> > rows;
    for (auto it = excluded.cbegin(); it != excluded.cend(); ++it) {
        QString value = QString::number(it.value().size());
        if (!verbose) {
            value += " (" + it.value().mid(0, ExampleCount).join(", ") + (it.value().size() > ExampleCount
                                                                              ? ", ..."
                                                                              : "") + ")";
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
    Output::info(text(tr("Prefix %1").arg(plan.prefix())),
                 text(tr("%1 · %2 · %3 estimated prices · %4 excluded")
                     .arg(categoryCount(plan.categories().size()), items(groups), QString::number(estimated),
                          QString::number(plan.excluded().size()))));
}

bool CommandLine::number(const QCommandLineParser &parser, const QCommandLineOption &option, int maximum,
                         std::optional<int> &target) {
    if (!parser.isSet(option)) {
        return true;
    }
    bool valid = false;
    const int value = parser.value(option).toInt(&valid);
    if (!valid || value < 1 || value > maximum) {
        fail(tr("Invalid value \"%1\" for --%2, use 1 to %3").arg(parser.value(option), option.names().first(),
                                                                  QString::number(maximum)));
        return false;
    }
    target = value;
    return true;
}

std::optional<int> CommandLine::parse(QCommandLineParser &parser, const QList<QCommandLineOption> &options,
                                      HelpFormatter &help,
                                      const QStringList &arguments) {
    const QCommandLineOption helpOption({"h", "help"}, tr("Shows this help"));
    const QCommandLineOption colorOption("color", tr("Colors: auto, always or never"), tr("mode"), "auto");
    const QCommandLineOption languageOption("lang", tr("Language: en or de, default from LANG"), tr("language"));
    parser.addOptions(options);
    parser.addOptions({helpOption, colorOption, languageOption});

    QList<QCommandLineOption> all = options;
    all << helpOption << colorOption << languageOption;
    addOptions(help, all);

    const bool parsed = parser.parse(arguments);
    if (parser.isSet(colorOption) && !Terminal::setColorMode(text(parser.value(colorOption)))) {
        return fail(tr("Unknown color mode \"%1\", use auto, always or never").arg(parser.value(colorOption)));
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
    for (const QCommandLineOption &option: options) {
        QStringList flags;
        for (const QString &name: option.names()) {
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
            return tr("already in market");
        case ExclusionReason::AdminItem:
            return tr("admin item");
        case ExclusionReason::Template:
            return tr("template entry");
        case ExclusionReason::WorldObject:
            return tr("world object");
        case ExclusionReason::EventItem:
            return tr("event or quest item");
        case ExclusionReason::ItemState:
            return tr("item state");
        case ExclusionReason::Crafted:
            return tr("crafted");
        case ExclusionReason::ExcludePattern:
            return "--exclude";
    }
    return {};
}
