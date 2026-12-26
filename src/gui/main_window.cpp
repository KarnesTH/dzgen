#include "main_window.h"

#include "core/installed_mod.h"
#include "core/trader_plan.h"
#include "gui/icons.h"
#include "gui/pages/day_night_page.h"
#include "gui/pages/economy_page.h"
#include "gui/pages/guid_page.h"
#include "gui/pages/launch_page.h"
#include "gui/pages/overview_page.h"
#include "gui/pages/settings_page.h"
#include "gui/pages/trader_page.h"
#include "gui/widgets/toast.h"

#include <QCoreApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QStatusBar>
#include <QStyle>

namespace {
    constexpr int ExpandedMargin = 8;
    constexpr int CollapsedMargin = 14;
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("dzgen");
    setWindowIcon(QIcon(":/dzgen-logo.svg"));
    resize(1280, 800);

    m_toolbar = addToolBar(tr("Server"));
    m_toolbar->setMovable(false);
    m_path = new QLabel;
    m_path->setProperty("role", "mono");
    auto *change = new QPushButton(tr("Change server"));
    change->setProperty("variant", "ghost");
    change->setProperty("scale", "sm");
    change->ensurePolished();
    change->setIcon(Icons::get("folder", change->palette().color(QPalette::ButtonText)));
    m_toolbar->addWidget(m_path);
    m_toolbar->addWidget(change);

    m_sidebar = new QFrame;
    m_sidebar->setProperty("role", "sidebar");
    m_sidebar->setProperty("collapsed", m_settings.sidebarCollapsed());
    m_sidebarLayout = new QVBoxLayout(m_sidebar);
    m_sidebarLayout->setContentsMargins(ExpandedMargin, 12, ExpandedMargin, 8);
    m_sidebarLayout->setSpacing(2);
    m_logo = new QLabel;
    m_logo->setPixmap(QIcon(":/dzgen-logo.svg").pixmap(28, 28));
    m_brand = new QLabel("dzgen");
    m_brand->setProperty("role", "title");
    m_brandRow = new QHBoxLayout;
    m_brandRow->setContentsMargins(4, 0, 4, 14);
    m_brandRow->setSpacing(10);
    m_toggle = new QPushButton;
    m_toggle->setProperty("variant", "ghost");
    m_toggle->setProperty("scale", "sm");
    m_brandRow->addWidget(m_logo);
    m_brandRow->addWidget(m_brand, 1);
    m_brandRow->addWidget(m_toggle);
    m_sidebarLayout->addLayout(m_brandRow);
    m_navigation = new QVBoxLayout;
    m_navigation->setSpacing(2);
    m_sidebarLayout->addLayout(m_navigation);
    m_sidebarLayout->addStretch(1);
    m_footerNavigation = new QVBoxLayout;
    m_footerNavigation->setSpacing(2);
    m_sidebarLayout->addLayout(m_footerNavigation);

    m_buttons = new QButtonGroup(this);
    m_buttons->setExclusive(true);
    m_pages = new QStackedWidget;

    m_shell = new QWidget;
    auto *shellLayout = new QHBoxLayout(m_shell);
    shellLayout->setContentsMargins(0, 0, 0, 0);
    shellLayout->setSpacing(0);
    shellLayout->addWidget(m_sidebar);
    shellLayout->addWidget(m_pages, 1);

    m_picker = new ServerPickerPage(m_settings);
    m_root = new QStackedWidget;
    m_root->addWidget(m_picker);
    m_root->addWidget(m_shell);
    setCentralWidget(m_root);

    m_statusIcon = new QLabel;
    m_statusText = new QLabel;
    m_details = new QLabel;
    auto *statusRow = new QWidget;
    statusRow->setObjectName("statusRow");
    statusRow->setAttribute(Qt::WA_TranslucentBackground);
    auto *statusLayout = new QHBoxLayout(statusRow);
    statusLayout->setContentsMargins(0, 0, 0, 0);
    statusLayout->setSpacing(0);
    statusLayout->addWidget(m_statusIcon);
    statusLayout->addWidget(m_statusText);
    statusLayout->addSpacing(12);
    statusLayout->addWidget(m_details);
    statusBar()->addWidget(statusRow);
    statusBar()->addPermanentWidget(new QLabel("v" + QCoreApplication::applicationVersion()));

    auto *overview = new OverviewPage;
    addPage("home", tr("Overview"), overview,
            [overview](const ServerDirectory &server) { overview->setServer(server); });
    auto *guid = new GuidPage;
    addPage("id", tr("GUID && Whitelist"), guid, [guid](const ServerDirectory &server) { guid->setServer(server); });
    auto *dayNight = new DayNightPage;
    addPage("moon", tr("Day/Night cycle"), dayNight, [dayNight](const ServerDirectory &server) {
        dayNight->setServer(server);
    });
    auto *trader = new TraderPage;
    addPage("shopping-cart", tr("Trader"), trader, [trader](const ServerDirectory &server) {
        trader->setServer(server);
    });
    auto *economy = new EconomyPage;
    addPage("packages", tr("Economy"), economy, [economy](const ServerDirectory &server) {
        economy->setServer(server);
    });
    auto *launch = new LaunchPage;
    addPage("rocket", tr("Launch parameters"), launch, [launch](const ServerDirectory &server) {
        launch->setServer(server);
    });
    addPage("settings", tr("Settings"), new SettingsPage, [](const ServerDirectory &) {
    }, true);
    const auto reloadOverview = [this, overview] {
        if (m_server) {
            overview->setServer(*m_server);
        }
    };
    connect(dayNight, &DayNightPage::configChanged, this, reloadOverview);
    connect(launch, &LaunchPage::launchChanged, this, reloadOverview);
    connect(economy, &EconomyPage::economyChanged, this, [this, trader] {
        if (m_server) {
            trader->setServer(*m_server);
        }
    });

    connect(change, &QPushButton::clicked, this, &MainWindow::showPicker);
    connect(m_picker, &ServerPickerPage::serverOpened, this, &MainWindow::setServer);
    connect(m_buttons, &QButtonGroup::idClicked, this, &MainWindow::showPage);
    connect(m_toggle, &QPushButton::clicked, this, [this] {
        const bool collapsed = !m_sidebar->property("collapsed").toBool();
        m_settings.setSidebarCollapsed(collapsed);
        setSidebarCollapsed(collapsed);
    });

    setSidebarCollapsed(m_settings.sidebarCollapsed());
    showPicker();
    if (const QString path = m_settings.defaultServer(); !path.isEmpty()) {
        m_picker->open(path);
    }
}

int MainWindow::addPage(const QString &icon, const QString &label, QWidget *page,
                        const std::function<void(const ServerDirectory &)> &onServer, bool footer) {
    const int index = static_cast<int>(m_serverCallbacks.size());
    auto *button = new QPushButton(label);
    button->setProperty("label", label);
    button->setCheckable(true);
    button->ensurePolished();
    button->setIcon(Icons::get(icon, button->palette().color(QPalette::ButtonText)));
    (footer ? m_footerNavigation : m_navigation)->addWidget(button);
    m_buttons->addButton(button, index);
    m_pages->addWidget(page);
    m_serverCallbacks.append(onServer);
    setSidebarCollapsed(m_sidebar->property("collapsed").toBool());
    return index;
}

void MainWindow::showPage(int index) {
    if (auto *button = m_buttons->button(index)) {
        Toast::dismiss(this);
        button->setChecked(true);
        m_pages->setCurrentIndex(index);
    }
}

void MainWindow::setServer(const ServerDirectory &server) {
    m_server = server;
    m_path->setText(server.rootPath());

    const auto mods = InstalledMod::scan(server.rootPath());
    QStringList details{server.mapName(), tr("%1 mods").arg(mods ? mods->size() : 0)};
    for (const TradeTarget target: TraderPlan::targets(server)) {
        details.append(target == TradeTarget::Expansion
                           ? "Expansion"
                           : target == TradeTarget::Trader
                                 ? "Trader"
                                 : "TraderPlus");
    }
    m_statusIcon->setPixmap(Icons::get("point", Icons::themeColor("field-hint", "success")).pixmap(24, 24));
    m_statusText->setText(tr("Server found"));
    m_details->setText(details.join("   "));

    for (const auto &callback: m_serverCallbacks) {
        callback(server);
    }
    m_toolbar->show();
    statusBar()->show();
    m_root->setCurrentWidget(m_shell);
    showPage(0);
}

void MainWindow::showPicker() {
    Toast::dismiss(this);
    m_picker->refresh();
    m_toolbar->hide();
    statusBar()->hide();
    m_root->setCurrentWidget(m_picker);
}

void MainWindow::setSidebarCollapsed(bool collapsed) {
    m_sidebar->setProperty("collapsed", collapsed);
    m_sidebar->style()->unpolish(m_sidebar);
    m_sidebar->style()->polish(m_sidebar);
    const int margin = collapsed ? CollapsedMargin : ExpandedMargin;
    m_sidebarLayout->setContentsMargins(margin, 12, margin, 8);
    m_brandRow->setContentsMargins(collapsed ? 0 : 4, 0, collapsed ? 0 : 4, 14);
    m_logo->setVisible(!collapsed);
    m_brand->setVisible(!collapsed);
    m_brandRow->setAlignment(m_toggle, collapsed ? Qt::AlignHCenter : Qt::AlignRight);

    for (QAbstractButton *button: m_buttons->buttons()) {
        const QString label = button->property("label").toString();
        button->setText(collapsed ? QString() : label);
        button->setToolTip(collapsed ? QString(label).replace("&&", "&") : QString());
    }
    m_toggle->setToolTip(collapsed ? tr("Expand") : tr("Collapse"));
    m_toggle->ensurePolished();
    m_toggle->setIcon(Icons::get(collapsed ? "layout-sidebar-left-expand" : "layout-sidebar-left-collapse",
                                 m_toggle->palette().color(QPalette::ButtonText)));
}
