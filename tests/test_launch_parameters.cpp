#include "core/launch_parameters.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {

class TestLaunchParameters : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void ordersFrameworksFirst() const;
    void ordersFirstPatternsAfterFrameworks() const;
    void filtersWithIncludeOverExclude() const;
    void splitsServerMods() const;
    void buildsArguments() const;
    void leavesOutEmptyModListsAndBattleye() const;
    void quotesForPlatform() const;

private:
    void createMod(const QString &folder, const QByteArray &modCpp) const;
    InstalledMod mod(const QString &folder) const;
    ServerDirectory server() const;

    std::unique_ptr<QTemporaryDir> m_dir;
};

void TestLaunchParameters::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
    QDir root(m_dir->path());
    QVERIFY(root.mkpath("mpmissions/dayzOffline.chernarusplus"));
    QFile config(root.filePath("serverDZ.cfg"));
    QVERIFY(config.open(QIODevice::WriteOnly));
    config.write("class Missions\n{\n    class DayZ\n    {\n        template = \"dayzOffline.chernarusplus\";\n    };\n};\n");
    createMod("1001", "name = \"Zombie Overhaul\";\n");
    createMod("1002", "name = \"Dabs Framework\";\n");
    createMod("1003", "name = \"Community Framework\";\n");
    createMod("1004", "name = \"Admin Tools\";\n");
    createMod("@Server Logger", "name = \"Server Logger\";\ntype = \"servermod\";\n");
}

void TestLaunchParameters::cleanup() {
    m_dir.reset();
}

void TestLaunchParameters::ordersFrameworksFirst() const {
    const auto mods = InstalledMod::scan(m_dir->path());
    QVERIFY(mods.has_value());

    const auto sorted = LaunchParameters::order(*mods, {});

    QStringList names;
    for (const InstalledMod &mod : sorted) {
        names.append(mod.name());
    }
    QCOMPARE(names, QStringList({"Community Framework", "Dabs Framework", "Admin Tools", "Server Logger", "Zombie Overhaul"}));
}

void TestLaunchParameters::ordersFirstPatternsAfterFrameworks() const {
    const auto mods = InstalledMod::scan(m_dir->path());
    QVERIFY(mods.has_value());

    const auto sorted = LaunchParameters::order(*mods, {"Zombie*"});

    QCOMPARE(sorted.at(2).name(), QString("Zombie Overhaul"));
}

void TestLaunchParameters::filtersWithIncludeOverExclude() const {
    const auto mods = InstalledMod::scan(m_dir->path());
    QVERIFY(mods.has_value());

    const auto kept = LaunchParameters::filter(*mods, {"100*"}, {"1003"});

    QCOMPARE(kept.size(), 2);
    QCOMPARE(kept.at(0).folder(), QString("1003"));
    QCOMPARE(kept.at(1).folder(), QString("@Server Logger"));
}

void TestLaunchParameters::splitsServerMods() const {
    LaunchOptions options;
    QVERIFY(LaunchParameters::isServerMod(mod("@Server Logger"), options));
    QVERIFY(!LaunchParameters::isServerMod(mod("1004"), options));

    options.serverMods = {"Admin*"};
    options.clientMods = {"Server Logger"};
    QVERIFY(LaunchParameters::isServerMod(mod("1004"), options));
    QVERIFY(!LaunchParameters::isServerMod(mod("@Server Logger"), options));
}

void TestLaunchParameters::buildsArguments() const {
    QVERIFY(QDir(m_dir->path()).mkdir("battleye"));
    const auto mods = InstalledMod::scan(m_dir->path());
    QVERIFY(mods.has_value());
    LaunchOptions options;
    options.cpuCount = 4;
    options.limitFps = 60;

    const QStringList arguments = LaunchParameters::arguments(server(), LaunchParameters::order(*mods, {}), options);

    QCOMPARE(arguments, QStringList({"-config=serverDZ.cfg", "-port=2302", "-profiles=profiles", "-BEpath=battleye",
                                     "-mod=1003;1002;1004;1001", "-serverMod=@Server Logger", "-cpuCount=4", "-limitFPS=60",
                                     "-dologs", "-adminlog", "-netlog", "-freezecheck"}));
}

void TestLaunchParameters::leavesOutEmptyModListsAndBattleye() const {
    const QStringList arguments = LaunchParameters::arguments(server(), {}, LaunchOptions{});

    QCOMPARE(arguments, QStringList({"-config=serverDZ.cfg", "-port=2302", "-profiles=profiles", "-dologs", "-adminlog",
                                     "-netlog", "-freezecheck"}));
}

void TestLaunchParameters::quotesForPlatform() const {
    const QStringList arguments{"-config=serverDZ.cfg", "-mod=1003;1002", "-serverMod=@Server Logger"};

    QCOMPARE(LaunchParameters::commandLine(arguments, Platform::Windows),
             QString(R"(DayZServer_x64.exe -config=serverDZ.cfg "-mod=1003;1002" "-serverMod=@Server Logger")"));
    QCOMPARE(LaunchParameters::commandLine(arguments, Platform::Linux),
             QString(R"(./DayZServer -config=serverDZ.cfg "-mod=1003;1002" "-serverMod=@Server Logger")"));
}

void TestLaunchParameters::createMod(const QString &folder, const QByteArray &modCpp) const {
    QDir root(m_dir->path());
    QVERIFY(root.mkpath(folder + "/addons"));
    QFile output(root.filePath(folder + "/mod.cpp"));
    QVERIFY(output.open(QIODevice::WriteOnly));
    output.write(modCpp);
}

InstalledMod TestLaunchParameters::mod(const QString &folder) const {
    return InstalledMod::read(QDir(m_dir->path()).filePath(folder));
}

ServerDirectory TestLaunchParameters::server() const {
    auto server = ServerDirectory::open(m_dir->path());
    if (!server) {
        qFatal("%s", qPrintable(server.error()));
    }
    return *server;
}

}

QTEST_APPLESS_MAIN(TestLaunchParameters)
#include "test_launch_parameters.moc"