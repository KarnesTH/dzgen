#include "command_line.h"

#include "core/day_night_cycle.h"
#include "core/guid.h"
#include "core/server_directory.h"
#include "core/whitelist.h"

#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QMap>

CommandLine::CommandLine()
    : m_out(stdout), m_err(stderr) {
}

int CommandLine::run(const QStringList &arguments) {
    QCommandLineParser parser;
    parser.setApplicationDescription("Generator for DayZ server files");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("command", "guid | dnc | trader");
    parser.parse(arguments);

    const QStringList positional = parser.positionalArguments();
    if (positional.isEmpty()) {
        parser.process(arguments);
        parser.showHelp(1);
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

    m_err << QString("Unknown command \"%1\", use --help").arg(command) << Qt::endl;
    return 1;
}

int CommandLine::runGuid(const QStringList &arguments) {
    QCommandLineParser parser;
    parser.setApplicationDescription("Generates the GUID of a SteamID64");
    parser.addHelpOption();
    parser.addPositionalArgument("guid", "Command", "guid");
    parser.addPositionalArgument("steamid", "SteamID64 of the player");

    const QCommandLineOption addOption("add", "Adds the GUID to whitelist.txt of the server in the current folder");
    const QCommandLineOption removeOption("remove", "Removes the GUID from whitelist.txt of the server in the current folder");
    const QCommandLineOption commentOption("comment", "Comment written behind the GUID when adding", "text");
    parser.addOptions({addOption, removeOption, commentOption});
    parser.process(arguments);

    const QStringList positional = parser.positionalArguments();
    if (positional.size() != 2) {
        parser.showHelp(1);
    }

    const bool add = parser.isSet(addOption);
    const bool remove = parser.isSet(removeOption);
    if (add && remove) {
        m_err << "--add and --remove cannot be used together" << Qt::endl;
        return 1;
    }

    const auto guid = Guid::generate(positional.at(1));
    if (!guid) {
        m_err << guid.error() << Qt::endl;
        return 1;
    }
    m_out << *guid << Qt::endl;

    const auto server = ServerDirectory::open(QDir::currentPath());
    if (!server) {
        if (add || remove) {
            m_err << server.error() << Qt::endl;
            return 1;
        }
        return 0;
    }

    auto whitelist = Whitelist::load(server->whitelistPath());
    if (!whitelist) {
        m_err << whitelist.error() << Qt::endl;
        return 1;
    }

    if (add || remove) {
        const auto result = add ? whitelist->add(*guid, parser.value(commentOption)) : whitelist->remove(*guid);
        if (!result) {
            m_err << result.error() << Qt::endl;
            return 1;
        }
    }

    m_out << "Whitelisted: " << (whitelist->contains(*guid) ? "yes" : "no") << Qt::endl;
    return 0;
}

int CommandLine::runDayNightCycle(const QStringList &arguments) {
    QCommandLineParser parser;
    parser.setApplicationDescription("Calculates the time accelerations for a day and night duration");
    parser.addHelpOption();
    parser.addPositionalArgument("dnc", "Command", "dnc");
    parser.addPositionalArgument("day", "Real duration of the day, e.g. 2h or 1h30min");
    parser.addPositionalArgument("night", "Real duration of the night, e.g. 30min");

    const QCommandLineOption writeOption("write", "Writes the values to serverDZ.cfg of the server in the current folder");
    parser.addOption(writeOption);
    parser.process(arguments);

    const QStringList positional = parser.positionalArguments();
    if (positional.size() != 3) {
        parser.showHelp(1);
    }

    const auto cycle = DayNightCycle::fromDurations(positional.at(1), positional.at(2));
    if (!cycle) {
        m_err << cycle.error() << Qt::endl;
        return 1;
    }

    m_out << "serverTimeAcceleration = " << cycle->timeAcceleration() << ";" << Qt::endl;
    m_out << "serverNightTimeAcceleration = " << cycle->nightTimeAcceleration() << ";" << Qt::endl;

    if (!parser.isSet(writeOption)) {
        return 0;
    }

    const auto server = ServerDirectory::open(QDir::currentPath());
    if (!server) {
        m_err << server.error() << Qt::endl;
        return 1;
    }

    if (const auto written = cycle->writeTo(server->configPath()); !written) {
        m_err << written.error() << Qt::endl;
        return 1;
    }

    m_out << "Saved to " << server->configPath() << Qt::endl;
    return 0;
}

int CommandLine::runTrader(const QStringList &arguments) {
    QCommandLineParser parser;
    parser.setApplicationDescription("Generates Expansion market categories from the types of one source");
    parser.addHelpOption();
    parser.addPositionalArgument("trader", "Command", "trader");
    parser.addPositionalArgument("source", "Types source, e.g. ce_mortys_weapons or db; without it the sources are listed",
                                 "[source]");

    const QCommandLineOption dryRunOption("dry-run", "Shows the preview without writing anything");
    const QCommandLineOption verboseOption("verbose", "Lists every excluded entry instead of a summary");
    const QCommandLineOption overwriteOption("overwrite", "Replaces existing market files of the same name");
    const QCommandLineOption prefixOption("prefix", "Prefix for the market file names instead of the detected one",
                                          "name");
    const QCommandLineOption excludeOption("exclude", "Excludes entries matching the pattern (* and ?), repeatable",
                                           "pattern");
    const QCommandLineOption includeOption("include", "Keeps entries matching the pattern even if excluded, repeatable",
                                           "pattern");
    parser.addOptions({dryRunOption, verboseOption, overwriteOption, prefixOption, excludeOption, includeOption});
    parser.process(arguments);

    const QStringList positional = parser.positionalArguments();
    if (positional.size() > 2) {
        parser.showHelp(1);
    }

    const auto server = ServerDirectory::open(QDir::currentPath());
    if (!server) {
        m_err << server.error() << Qt::endl;
        return 1;
    }
    if (!QDir(TraderPlan::marketPath(*server)).exists()) {
        m_err << "Expansion market not found in " << TraderPlan::marketPath(*server) << Qt::endl;
        return 1;
    }

    if (positional.size() == 1) {
        const auto sources = TraderPlan::sources(*server);
        if (!sources) {
            m_err << sources.error() << Qt::endl;
            return 1;
        }
        m_out << "Available sources:" << Qt::endl;
        for (const QString &source : *sources) {
            m_out << "  " << source << Qt::endl;
        }
        m_out << "Run: dzgen trader <source> --dry-run" << Qt::endl;
        return 0;
    }

    const std::optional<QString> prefix =
        parser.isSet(prefixOption) ? std::optional<QString>(parser.value(prefixOption)) : std::nullopt;
    const auto plan = TraderPlan::create(*server, positional.at(1), parser.values(excludeOption),
                                         parser.values(includeOption), prefix);
    if (!plan) {
        m_err << plan.error() << Qt::endl;
        return 1;
    }

    const ExpansionMarketWriter writer(server->profilesPath(), plan->prefix());
    printPlan(*plan, writer, parser.isSet(verboseOption));

    if (plan->categories().isEmpty()) {
        m_out << Qt::endl << "Nothing to generate, every entry is excluded." << Qt::endl;
        return 0;
    }

    if (parser.isSet(dryRunOption)) {
        m_out << Qt::endl << "Dry run, nothing written." << Qt::endl;
        return 0;
    }

    if (!parser.isSet(overwriteOption)) {
        QStringList existing;
        for (const PlannedCategory &planned : plan->categories()) {
            const QString path = QDir(TraderPlan::marketPath(*server)).filePath(writer.marketName(planned.category) + ".json");
            if (QFile::exists(path)) {
                existing.append(writer.marketName(planned.category) + ".json");
            }
        }
        if (!existing.isEmpty()) {
            m_err << "Already existing, nothing written (use --overwrite): " << existing.join(", ") << Qt::endl;
            return 1;
        }
    }

    m_out << Qt::endl;
    QList<ItemCategory> categories;
    for (const PlannedCategory &planned : plan->categories()) {
        const auto written = writer.writeCategory(planned.category, planned.groups, true);
        if (!written) {
            m_err << written.error() << Qt::endl;
            return 1;
        }
        m_out << "Written " << *written << Qt::endl;
        categories.append(planned.category);
    }

    const auto assignments = writer.assignToTraders(categories);
    if (!assignments) {
        m_err << assignments.error() << Qt::endl;
        return 1;
    }
    for (const TraderAssignment &assignment : *assignments) {
        m_out << "Trader " << assignment.trader << ": " << assignment.categories.join(", ") << Qt::endl;
    }
    m_out << "Restart the server to load the new market files." << Qt::endl;
    return 0;
}

void CommandLine::printPlan(const TraderPlan &plan, const ExpansionMarketWriter &writer, bool verbose) {
    int groups = 0;
    int estimated = 0;
    for (const PlannedCategory &planned : plan.categories()) {
        m_out << Qt::endl << writer.marketName(planned.category) << ".json";
        m_out << "  (" << planned.groups.size() << " items, traders like "
              << (planned.category.templateCategory.isEmpty() ? QString("none") : planned.category.templateCategory)
              << ")" << Qt::endl;
        for (const PricedGroup &priced : planned.groups) {
            m_out << "  " << priced.group.base.name.leftJustified(36) << QString::number(priced.maxPrice).rightJustified(7)
                  << " /" << QString::number(priced.minPrice).rightJustified(7);
            if (!priced.group.variants.isEmpty()) {
                m_out << "  +" << priced.group.variants.size() << " variants";
            }
            if (priced.estimated) {
                m_out << "  estimated";
                ++estimated;
            }
            m_out << Qt::endl;
        }
        groups += planned.groups.size();
    }

    QMap<int, QStringList> excluded;
    for (const ExcludedEntry &entry : plan.excluded()) {
        excluded[static_cast<int>(entry.reason)].append(entry.entry.name);
    }

    m_out << Qt::endl << "Excluded:" << (excluded.isEmpty() ? " none" : "") << Qt::endl;
    for (auto it = excluded.cbegin(); it != excluded.cend(); ++it) {
        m_out << "  " << reasonText(static_cast<ExclusionReason>(it.key())) << ": " << it.value().size();
        if (verbose) {
            m_out << Qt::endl << "    " << it.value().join(", ");
        } else if (!it.value().isEmpty()) {
            m_out << " (" << it.value().mid(0, 3).join(", ") << (it.value().size() > 3 ? ", ..." : "") << ")";
        }
        m_out << Qt::endl;
    }

    m_out << Qt::endl << "Prefix " << plan.prefix() << ": " << plan.categories().size() << " files, " << groups
          << " items, " << estimated << " estimated prices, " << plan.excluded().size() << " excluded" << Qt::endl;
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