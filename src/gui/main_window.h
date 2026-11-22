#pragma once

#include "core/server_directory.h"
#include "gui/app_settings.h"
#include "gui/pages/server_picker_page.h"

#include <QButtonGroup>
#include <QColor>
#include <QLabel>
#include <QMainWindow>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <functional>
#include <optional>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    /// Adds a checkable sidebar button with icon and label and the page to the stack. The callback receives the server
    /// whenever one is opened. Returns the sidebar index.
    int addPage(const QString &icon, const QString &label, QWidget *page,
                const std::function<void(const ServerDirectory &)> &onServer);

    /// Shows the page with the sidebar index and checks its button.
    void showPage(int index);

    /// Stores the server, enables the sidebar, updates toolbar and status bar, passes it to every page and shows the
    /// first page.
    void setServer(const ServerDirectory &server);

    /// Shows the icon in the color followed by the text as rich text in the status label, the icon as inline PNG.
    void setStatus(const QString &icon, const QColor &color, const QString &text);

    /// Disables the sidebar and shows the server picker.
    void showPicker();

    AppSettings m_settings;
    std::optional<ServerDirectory> m_server;
    QStackedWidget *m_stack;
    ServerPickerPage *m_picker;
    QVBoxLayout *m_navigation;
    QButtonGroup *m_buttons;
    QList<std::function<void(const ServerDirectory &)> > m_serverCallbacks;
    QLabel *m_path;
    QLabel *m_statusIcon;
    QLabel *m_statusText;
    QLabel *m_details;
};
