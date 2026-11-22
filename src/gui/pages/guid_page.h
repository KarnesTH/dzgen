#pragma once

#include "core/server_directory.h"
#include "gui/widgets/card.h"
#include "gui/widgets/field.h"

#include <QIcon>
#include <QLabel>
#include <QLineEdit>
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
    /// Generates the GUID of the entered SteamID64, shows it with its whitelist state or shows the validation error as
    /// hint, and enables the buttons that apply.
    void updateGuid();

    /// Reads whitelist.txt into the table with one remove button per row and shows whether enableWhitelist is set.
    void reload();

    /// Adds the GUID with the comment; creates an empty whitelist.txt first when it is missing.
    void add();

    /// Removes the GUID from whitelist.txt.
    void remove(const QString &guid);

    std::optional<ServerDirectory> m_server;
    QLineEdit *m_steamId;
    Field *m_steamIdField;
    QLineEdit *m_guid;
    QLabel *m_state;
    QLineEdit *m_comment;
    QPushButton *m_add;
    QPushButton *m_remove;
    Card *m_listCard;
    QLabel *m_enabled;
    QTableWidget *m_table;
    QIcon m_trash;
};
