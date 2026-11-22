#pragma once

#include "core/server_directory.h"
#include "gui/app_settings.h"
#include "gui/widgets/alert.h"

#include <QListWidget>
#include <QWidget>

class ServerPickerPage : public QWidget {
    Q_OBJECT

public:
    explicit ServerPickerPage(AppSettings &settings, QWidget *parent = nullptr);

    /// Fills the list with the recent servers from the settings.
    void refresh();

    /// Opens the folder as server; shows the error in the alert when it is no DayZ server folder.
    void open(const QString &path);

signals:
    void serverOpened(const ServerDirectory &server);

private:
    AppSettings &m_settings;
    QWidget *m_recentBox;
    QListWidget *m_recent;
    Alert *m_error;
};
