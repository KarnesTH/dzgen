#include "command_line.h"

#include "core/day_night_cycle.h"
#include "core/guid.h"
#include "core/server_directory.h"
#include "core/whitelist.h"

#include <QCommandLineParser>
#include <QDir>

CommandLine::CommandLine()
    : m_out(stdout), m_err(stderr) {
}

int CommandLine::run(const QStringList &arguments) {
    QCommandLineParser parser;
    parser.setApplicationDescription("Generator for DayZ server files");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("command", "guid | dnc");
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