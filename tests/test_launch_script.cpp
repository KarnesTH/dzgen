#include "core/launch_script.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

namespace {

const QStringList Arguments{"-config=serverDZ.cfg", "-port=2302", "-mod=1559212036;2545327648", "-serverMod=@Server Logger",
                            "-dologs"};

class TestLaunchScript : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void listsFormatsPerPlatform() const;
    void namesFiles() const;
    void buildsService() const;
    void escapesServiceSpecifiers() const;
    void buildsShellScript() const;
    void buildsBatchWithCrlf() const;
    void buildsPowerShellWithCrlf() const;
    void writesExecutableShellScript() const;
    void refusesExistingWithoutOverwrite() const;
    void refusesServiceWrite() const;

private:
    LaunchScript script(const QStringList &arguments = Arguments) const;

    std::unique_ptr<QTemporaryDir> m_dir;
};

void TestLaunchScript::init() {
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
    QDir root(m_dir->path());
    QVERIFY(root.mkpath("mpmissions/dayzOffline.chernarusplus"));
    QFile config(root.filePath("serverDZ.cfg"));
    QVERIFY(config.open(QIODevice::WriteOnly));
    config.write("class Missions\n{\n    class DayZ\n    {\n        template = \"dayzOffline.chernarusplus\";\n    };\n};\n");
}

void TestLaunchScript::cleanup() {
    m_dir.reset();
}

void TestLaunchScript::listsFormatsPerPlatform() const {
    QCOMPARE(LaunchScript::formats(Platform::Linux), QList<LaunchFormat>({LaunchFormat::Service, LaunchFormat::Shell}));
    QCOMPARE(LaunchScript::formats(Platform::Windows), QList<LaunchFormat>({LaunchFormat::Batch, LaunchFormat::PowerShell}));
}

void TestLaunchScript::namesFiles() const {
    QCOMPARE(LaunchScript::fileName(LaunchFormat::Service), QString("dayz-server.service"));
    QCOMPARE(LaunchScript::fileName(LaunchFormat::Service, "dayz-pvp"), QString("dayz-pvp.service"));
    QCOMPARE(LaunchScript::fileName(LaunchFormat::Shell), QString("start_server.sh"));
    QCOMPARE(LaunchScript::fileName(LaunchFormat::Batch), QString("start_server.bat"));
    QCOMPARE(LaunchScript::fileName(LaunchFormat::PowerShell), QString("start_server.ps1"));
}

void TestLaunchScript::buildsService() const {
    const QString root = QDir(m_dir->path()).absolutePath();
    const QString content = script().content(LaunchFormat::Service, "dayz");

    QVERIFY(content.contains("User=dayz\n"));
    QVERIFY(content.contains("WorkingDirectory=" + root + "\n"));
    QVERIFY(content.contains("ExecStart=" + root + R"(/DayZServer -config=serverDZ.cfg -port=2302 "-mod=1559212036;2545327648" "-serverMod=@Server Logger" -dologs)" + "\n"));
    QVERIFY(content.contains("Restart=on-failure\nRestartSec=10\n"));
    QVERIFY(content.contains("WantedBy=multi-user.target\n"));
    QVERIFY(!content.contains('\r'));
}

void TestLaunchScript::escapesServiceSpecifiers() const {
    const QString content = script({"-profiles=100%", "-name=$HOME"}).content(LaunchFormat::Service, "dayz");

    QVERIFY(content.contains("-profiles=100%% -name=$$HOME\n"));
}

void TestLaunchScript::buildsShellScript() const {
    const QString content = script().content(LaunchFormat::Shell);

    QVERIFY(content.startsWith("#!/usr/bin/env bash\n"));
    QVERIFY(content.contains(R"(    ./DayZServer -config=serverDZ.cfg -port=2302 '-mod=1559212036;2545327648' '-serverMod=@Server Logger' -dologs)" "\n"));
    QVERIFY(content.contains("    sleep 10\n"));
}

void TestLaunchScript::buildsBatchWithCrlf() const {
    const QString content = script({"-config=serverDZ.cfg", "-mod=1;2", "-profiles=100%"}).content(LaunchFormat::Batch);

    QVERIFY(content.startsWith("@echo off\r\ncd /d \"%~dp0\"\r\n:start\r\n"));
    QVERIFY(content.contains(R"(start "DayZ Server" /wait DayZServer_x64.exe -config=serverDZ.cfg "-mod=1;2" -profiles=100%%)" "\r\n"));
    QVERIFY(content.contains("timeout /t 10 /nobreak >nul\r\ngoto start\r\n"));
    QVERIFY(!content.contains(QRegularExpression("[^\r]\n")));
}

void TestLaunchScript::buildsPowerShellWithCrlf() const {
    const QString content = script({"-config=serverDZ.cfg", "-serverMod=@Bob's Logger"}).content(LaunchFormat::PowerShell);

    QVERIFY(content.contains("    '-config=serverDZ.cfg'\r\n"));
    QVERIFY(content.contains(R"(    '"-serverMod=@Bob''s Logger"')" "\r\n"));
    QVERIFY(content.contains("Start-Process -FilePath $executable -ArgumentList $arguments -WorkingDirectory $PSScriptRoot -Wait\r\n"));
    QVERIFY(!content.contains(QRegularExpression("[^\r]\n")));
}

void TestLaunchScript::writesExecutableShellScript() const {
    const auto written = script().write(LaunchFormat::Shell, false);

    QVERIFY(written.has_value());
    QCOMPARE(QFileInfo(*written).fileName(), QString("start_server.sh"));
    QVERIFY(QFileInfo(*written).isExecutable());
}

void TestLaunchScript::refusesExistingWithoutOverwrite() const {
    QVERIFY(script().write(LaunchFormat::Batch, false).has_value());

    QVERIFY(!script().write(LaunchFormat::Batch, false).has_value());
    QVERIFY(script().write(LaunchFormat::Batch, true).has_value());
}

void TestLaunchScript::refusesServiceWrite() const {
    QVERIFY(!script().write(LaunchFormat::Service, true).has_value());
}

LaunchScript TestLaunchScript::script(const QStringList &arguments) const {
    const auto server = ServerDirectory::open(m_dir->path());
    if (!server) {
        qFatal("%s", qPrintable(server.error()));
    }
    return LaunchScript(*server, arguments);
}

}

QTEST_APPLESS_MAIN(TestLaunchScript)
#include "test_launch_script.moc"