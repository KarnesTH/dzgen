#include "main_window.h"

#include "core/installed_mod.h"
#include "core/trader_plan.h"
#include "gui/icons.h"
#include "gui/pages/day_night_page.h"
#include "gui/pages/guid_page.h"
#include "gui/pages/overview_page.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QStatusBar>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("dzgen");
    resize(1280, 800);

    auto *toolbar = addToolBar(tr("Server"));
    toolbar->setMovable(false);
    m_path = new QLabel;
    m_path->setProperty("role", "mono");
    auto *change = new QPushButton(tr("Change server"));
    change->setProperty("variant", "ghost");
    change->setProperty("scale", "sm");
    change->ensurePolished();
    change->setIcon(Icons::get("folder", change->palette().color(QPalette::ButtonText)));
    toolbar->addWidget(m_path);
    toolbar->addWidget(change);

    auto *central = new QWidget;
    auto *centralLayout = new QHBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);

    auto *sidebar = new QFrame;
    sidebar->setProperty("role", "sidebar");
    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(8, 12, 8, 8);
    sidebarLayout->setSpacing(2);
    auto *brand = new QLabel("dzgen");
    brand->setProperty("role", "title");
    auto *version = new QLabel("v" + QCoreApplication::applicationVersion());
    version->setProperty("role", "badge");
    auto *brandRow = new QHBoxLayout;
    brandRow->setContentsMargins(8, 0, 8, 12);
    brandRow->addWidget(brand);
    brandRow->addStretch(1);
    brandRow->addWidget(version);
    sidebarLayout->addLayout(brandRow);
    m_navigation = new QVBoxLayout;
    m_navigation->setSpacing(2);
    sidebarLayout->addLayout(m_navigation);
    sidebarLayout->addStretch(1);

    m_buttons = new QButtonGroup(this);
    m_buttons->setExclusive(true);
    m_stack = new QStackedWidget;
    m_picker = new ServerPickerPage(m_settings);
    m_stack->addWidget(m_picker);

    centralLayout->addWidget(sidebar);
    centralLayout->addWidget(m_stack, 1);
    setCentralWidget(central);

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
    connect(overview, &OverviewPage::pageRequested, this, &MainWindow::showPage);
    auto *guid = new GuidPage;
    addPage("id", tr("GUID && Whitelist"), guid, [guid](const ServerDirectory &server) { guid->setServer(server); });
    auto *dayNight = new DayNightPage;
    addPage("moon", tr("Day/Night cycle"), dayNight, [dayNight](const ServerDirectory &server) {
        dayNight->setServer(server);
    });
    connect(dayNight, &DayNightPage::configChanged, this, [this, overview] {
        if (m_server) {
            overview->setServer(*m_server);
        }
    });

    connect(change, &QPushButton::clicked, this, &MainWindow::showPicker);
    connect(m_picker, &ServerPickerPage::serverOpened, this, &MainWindow::setServer);
    connect(m_buttons, &QButtonGroup::idClicked, this, &MainWindow::showPage);

    showPicker();
    if (const QString path = m_settings.defaultServer(); !path.isEmpty()) {
        m_picker->open(path);
    }
}

int MainWindow::addPage(const QString &icon, const QString &label, QWidget *page,
                        const std::function<void(const ServerDirectory &)> &onServer) {
    const int index = static_cast<int>(m_serverCallbacks.size());
    auto *button = new QPushButton(label);
    button->setCheckable(true);
    button->ensurePolished();
    button->setIcon(Icons::get(icon, button->palette().color(QPalette::ButtonText)));
    m_navigation->addWidget(button);
    m_buttons->addButton(button, index);
    m_stack->addWidget(page);
    m_serverCallbacks.append(onServer);
    return index;
}

void MainWindow::showPage(int index) {
    if (auto *button = m_buttons->button(index)) {
        button->setChecked(true);
        m_stack->setCurrentIndex(index + 1);
    }
}

void MainWindow::setServer(const ServerDirectory &server) {
    m_server = server;
    m_path->setText(server.rootPath());
    for (QAbstractButton *button: m_buttons->buttons()) {
        button->setEnabled(true);
    }

    const auto mods = InstalledMod::scan(server.rootPath());
    QStringList details{
        QFileInfo(server.missionPath()).fileName().section('.', -1),
        tr("%1 mods").arg(mods ? mods->size() : 0)
    };
    for (const TradeTarget target: TraderPlan::targets(server)) {
        details.append(target == TradeTarget::Expansion
                           ? "Expansion"
                           : target == TradeTarget::Trader
                                 ? "Trader"
                                 : "TraderPlus");
    }
    setStatus("point", Icons::themeColor("field-hint", "success"), tr("Server found"));
    m_details->setText(details.join("   "));

    for (const auto &callback: m_serverCallbacks) {
        callback(server);
    }
    if (m_buttons->buttons().isEmpty()) {
        m_stack->setCurrentWidget(m_picker);
    } else {
        showPage(0);
    }
}

void MainWindow::setStatus(const QString &icon, const QColor &color, const QString &text) {
    m_statusIcon->setPixmap(Icons::get(icon, color).pixmap(24, 24));
    m_statusText->setText(text);
}

void MainWindow::showPicker() {
    for (QAbstractButton *button: m_buttons->buttons()) {
        button->setEnabled(m_server.has_value());
    }
    m_picker->refresh();
    m_stack->setCurrentWidget(m_picker);
    if (!m_server) {
        m_path->setText(tr("No server selected"));
        setStatus("point", Icons::themeColor("field-hint"), tr("No server selected"));
        m_details->clear();
    }
}
