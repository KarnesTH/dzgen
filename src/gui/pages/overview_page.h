#pragma once

#include "core/server_directory.h"

#include <QLabel>
#include <QList>
#include <QTableWidget>
#include <QWidget>

#include <optional>

class OverviewPage : public QWidget {
    Q_OBJECT

public:
    explicit OverviewPage(QWidget *parent = nullptr);

    /// Reads map, mods, trade systems, day and night values, server files and types sources with their prefix.
    void setServer(const ServerDirectory &server);

private:
    QList<QLabel *> m_values;
    QTableWidget *m_sources;
    std::optional<ServerDirectory> m_server;
};
