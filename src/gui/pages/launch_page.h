#pragma once

#include "core/installed_mod.h"
#include "core/launch_parameters.h"
#include "core/launch_script.h"
#include "core/server_directory.h"
#include "gui/widgets/alert.h"
#include "gui/widgets/card.h"
#include "gui/widgets/code_block.h"
#include "gui/widgets/field.h"
#include "gui/widgets/reorder_table.h"

#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QPushButton>
#include <QWidget>

#include <optional>

class LaunchPage : public QWidget {
    Q_OBJECT

public:
    explicit LaunchPage(QWidget *parent = nullptr);

    /// Scans the installed mods, orders them with frameworks first and shows the buttons of the server platform.
    void setServer(const ServerDirectory &server);

signals:
    /// Emitted after a start script was saved or the service was installed.
    void launchChanged();

private:
    /// Reads the mods of the server again, all enabled, in the default order.
    void reload();

    /// Fills the mod table from the current order with checkbox, position, name, folder and load type and makes it
    /// tall enough for all rows; the page scrolls instead.
    void fillMods();

    /// Reads port, CPU cores and FPS limit into the options and marks invalid fields, then shows the command line.
    void updateCommand();

    /// Returns the enabled mods in the current order.
    QList<InstalledMod> enabledMods() const;

    /// Writes the start script of the format into the server folder after backing up an existing one.
    void saveScript(LaunchFormat format);

    /// Opens the service dialog and shows the result.
    void installService();

    std::optional<ServerDirectory> m_server;
    LaunchOptions m_options;
    QList<InstalledMod> m_mods;
    QList<bool> m_enabled;

    Alert *m_result;
    ReorderTable *m_table;
    QLineEdit *m_port;
    QLineEdit *m_cpu;
    QLineEdit *m_fps;
    Field *m_portField;
    Field *m_cpuField;
    Field *m_fpsField;
    CodeBlock *m_command;
    Card *m_commandCard;
    QPushButton *m_shell;
    QPushButton *m_batch;
    QPushButton *m_powerShell;
    QPushButton *m_service;
    QIcon m_grip;
};
