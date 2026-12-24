#pragma once

#include "core/server_directory.h"
#include "gui/app_settings.h"
#include "gui/pages/server_picker_page.h"

#include <QButtonGroup>
#include <QColor>
#include <QFrame>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <QToolBar>
#include <QVBoxLayout>

#include <functional>
#include <optional>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    /// Adds a checkable sidebar button with icon and label, at the bottom of the sidebar with `footer`, and the page to
    /// the page stack. The callback receives the server whenever one is opened. Returns the sidebar index.
    int addPage(const QString &icon, const QString &label, QWidget *page,
                const std::function<void(const ServerDirectory &)> &onServer, bool footer = false);

    /// Shows the page with the sidebar index and checks its button. Closes the last toast.
    void showPage(int index);

    /// Stores the server, updates toolbar and status bar, passes it to every page and shows the app with the first
    /// page.
    void setServer(const ServerDirectory &server);

    /// Shows the server picker alone, without toolbar, sidebar and status bar.
    void showPicker();

    /// Switches the sidebar between labels and icons only and swaps the toggle icon.
    void setSidebarCollapsed(bool collapsed);

    AppSettings m_settings;
    std::optional<ServerDirectory> m_server;
    QStackedWidget *m_root;
    QWidget *m_shell;
    QStackedWidget *m_pages;
    ServerPickerPage *m_picker;
    QToolBar *m_toolbar;
    QFrame *m_sidebar;
    QLabel *m_logo;
    QLabel *m_brand;
    QHBoxLayout *m_brandRow;
    QVBoxLayout *m_sidebarLayout;
    QVBoxLayout *m_navigation;
    QVBoxLayout *m_footerNavigation;
    QButtonGroup *m_buttons;
    QPushButton *m_toggle;
    QList<std::function<void(const ServerDirectory &)> > m_serverCallbacks;
    QLabel *m_path;
    QLabel *m_statusIcon;
    QLabel *m_statusText;
    QLabel *m_details;
};
