#pragma once

#include "core/server_directory.h"
#include "gui/widgets/card.h"

#include <QIcon>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>

#include <optional>

class GuidPage : public QWidget {
    Q_OBJECT

public:
    explicit GuidPage(QWidget *parent = nullptr);

    /// Uses whitelist.txt of the server and reloads the list.
    void setServer(const ServerDirectory &server);

private:
    /// Generates the GUID of every entered SteamID64 (one per line, duplicates once) and lists it with its whitelist
    /// state, or the validation error for invalid IDs; updates the footer counts and the buttons.
    void updateGuids();

    /// Reads whitelist.txt into the table with one remove icon per row and shows whether enableWhitelist is set.
    void reload();

    /// Adds every new GUID with the comment from its row; creates an empty whitelist.txt first when it is missing.
    void addNew();

    /// Removes the GUID from whitelist.txt.
    void remove(const QString &guid);

    std::optional<ServerDirectory> m_server;
    QPlainTextEdit *m_steamIds;
    QTableWidget *m_results;
    Card *m_generateCard;
    QPushButton *m_copyAll;
    QPushButton *m_addNew;
    Card *m_listCard;
    QLabel *m_enabled;
    QTableWidget *m_table;
    QIcon m_trash;
    QIcon m_copy;
    QIcon m_listed;
    QIcon m_new;
    QIcon m_invalid;
};