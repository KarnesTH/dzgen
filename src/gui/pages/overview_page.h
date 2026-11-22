#pragma once

#include "core/server_directory.h"
#include "gui/widgets/info_box.h"

#include <QLabel>
#include <QList>
#include <QTableWidget>
#include <QWidget>

class OverviewPage : public QWidget {
    Q_OBJECT

public:
    explicit OverviewPage(QWidget *parent = nullptr);

    /// Reads mission, mods, trade systems, day and night values, types sources and server files of the server.
    void setServer(const ServerDirectory &server);

signals:
    /// Emitted by the generator buttons with the sidebar index of the page to open.
    void pageRequested(int index);

private:
    QList<QLabel *> m_values;
    QList<QLabel *> m_descriptions;
    QTableWidget *m_sources;
    InfoBox *m_info;
    std::optional<ServerDirectory> m_server;
};
