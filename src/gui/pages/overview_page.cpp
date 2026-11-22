#include "overview_page.h"

#include "core/day_night_cycle.h"
#include "core/economy_core.h"
#include "core/installed_mod.h"
#include "core/service_installer.h"
#include "core/trader_plan.h"
#include "core/types_file.h"
#include "core/whitelist.h"
#include "gui/icons.h"
#include "gui/widgets/card.h"
#include "gui/widgets/page_header.h"

#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

namespace {
    QString entryCount(qsizetype count) {
        return count == 1 ? OverviewPage::tr("1 entry") : OverviewPage::tr("%1 entries").arg(count);
    }
}

OverviewPage::OverviewPage(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(20);

    auto *header = new PageHeader(tr("Overview"), tr("Everything dzgen found in this server folder."));
    auto *reload = new QPushButton(tr("Reload"));
    reload->setProperty("variant", "ghost");
    reload->setProperty("scale", "sm");
    reload->ensurePolished();
    reload->setIcon(Icons::get("refresh", reload->palette().color(QPalette::ButtonText)));
    header->addAction(reload);
    layout->addWidget(header);

    auto *stats = new QHBoxLayout;
    stats->setSpacing(12);
    for (const QString &title: {tr("Mission"), tr("Mods"), tr("Trade system"), tr("Day/Night")}) {
        auto *frame = new QFrame;
        frame->setProperty("role", "stat");
        auto *frameLayout = new QVBoxLayout(frame);
        frameLayout->setContentsMargins(20, 18, 20, 18);
        frameLayout->setSpacing(8);
        auto *titleLabel = new QLabel(title.toUpper());
        titleLabel->setProperty("role", "stat-title");
        auto *value = new QLabel;
        value->setProperty("role", "stat-value");
        auto *description = new QLabel;
        description->setProperty("role", "stat-desc");
        frameLayout->addWidget(titleLabel);
        frameLayout->addWidget(value);
        frameLayout->addWidget(description);
        stats->addWidget(frame, 1);
        m_values.append(value);
        m_descriptions.append(description);
    }
    layout->addLayout(stats);

    auto *row = new QHBoxLayout;
    row->setSpacing(20);
    auto *sourcesCard = new Card(tr("Types sources from cfgeconomycore.xml"));
    m_sources = new QTableWidget(0, 2);
    m_sources->setHorizontalHeaderLabels({tr("Source"), tr("Types")});
    m_sources->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_sources->verticalHeader()->hide();
    m_sources->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_sources->setSelectionMode(QAbstractItemView::NoSelection);
    sourcesCard->body()->addWidget(m_sources);
    row->addWidget(sourcesCard, 1);

    auto *side = new QVBoxLayout;
    side->setSpacing(20);
    m_info = new InfoBox(tr("Server"));
    side->addWidget(m_info);
    auto *generators = new Card(tr("Generators"));
    const QList<std::pair<QString, QString> > buttons{
        {"id", tr("GUID & Whitelist")}, {"moon", tr("Day/Night cycle")},
        {"shopping-cart", tr("Trader")}, {"rocket", tr("Launch parameters")}
    };
    for (qsizetype index = 0; index < buttons.size(); ++index) {
        auto *button = new QPushButton(QString(buttons.at(index).second).replace('&', "&&"));
        button->setProperty("align", "left");
        button->ensurePolished();
        button->setIcon(Icons::get(buttons.at(index).first, button->palette().color(QPalette::ButtonText)));
        generators->body()->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, index] {
            emit pageRequested(static_cast<int>(index) + 1);
        });
    }
    side->addWidget(generators);
    side->addStretch(1);
    auto *sideWidget = new QWidget;
    sideWidget->setFixedWidth(340);
    sideWidget->setLayout(side);
    side->setContentsMargins(0, 0, 0, 0);
    row->addWidget(sideWidget);
    layout->addLayout(row, 1);

    connect(reload, &QPushButton::clicked, this, [this] {
        if (m_server) {
            setServer(*m_server);
        }
    });
}

void OverviewPage::setServer(const ServerDirectory &server) {
    m_server = server;
    const QString mission = QFileInfo(server.missionPath()).fileName();
    m_values[0]->setText(mission.section('.', -1));
    m_descriptions[0]->setText(mission);

    const auto mods = InstalledMod::scan(server.rootPath());
    const qsizetype serverMods = mods ? std::ranges::count_if(*mods, &InstalledMod::serverMod) : 0;
    m_values[1]->setText(QString::number(mods ? mods->size() : 0));
    m_descriptions[1]->setText(tr("installed, %1 server mods").arg(serverMods));

    QStringList systems;
    for (const TradeTarget target: TraderPlan::targets(server)) {
        systems.append(target == TradeTarget::Expansion
                           ? "Expansion"
                           : target == TradeTarget::Trader
                                 ? "Trader"
                                 : "TraderPlus");
    }
    m_values[2]->setText(systems.isEmpty() ? tr("none") : systems.join(", "));
    m_descriptions[2]->setText(systems.isEmpty()
                                   ? tr("no trade system found")
                                   : QDir(server.rootPath()).relativeFilePath(server.profilesPath()));

    const auto day = DayNightCycle::currentValue(server.configPath(), "serverTimeAcceleration");
    const auto night = DayNightCycle::currentValue(server.configPath(), "serverNightTimeAcceleration");
    m_values[3]->setText(day && night ? QString::fromUtf8("×%1 / ×%2").arg(*day).arg(*night) : tr("not set"));
    m_descriptions[3]->setText(QFileInfo(server.configPath()).fileName());

    m_sources->setRowCount(0);
    if (const auto core = EconomyCore::load(server.missionPath())) {
        QList<std::pair<QString, qsizetype> > counts;
        for (const TypesSource &source: core->typesSources()) {
            const auto types = TypesFile::load(source.path);
            const qsizetype count = types ? types->entries().size() : 0;
            auto existing = std::ranges::find(counts, source.folder, &std::pair<QString, qsizetype>::first);
            if (existing == counts.end()) {
                counts.append({source.folder, count});
            } else {
                existing->second += count;
            }
        }
        for (const auto &[folder, count]: counts) {
            const int row = m_sources->rowCount();
            m_sources->insertRow(row);
            m_sources->setItem(row, 0, new QTableWidgetItem(folder));
            auto *countItem = new QTableWidgetItem(QString::number(count));
            countItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_sources->setItem(row, 1, countItem);
        }
    }

    const QDir root(server.rootPath());
    const auto whitelist = Whitelist::load(server.whitelistPath());
    QString launchFile = tr("none");
    if (QFile::exists(ServiceInstaller("dayz-server").unitPath())) {
        launchFile = "dayz-server.service";
    } else if (root.exists("start_server.sh")) {
        launchFile = "start_server.sh";
    } else if (root.exists("start_server.bat")) {
        launchFile = "start_server.bat";
    }
    m_info->setRows({
        {tr("Folder"), server.rootPath(), {}},
        {tr("Config"), QFileInfo(server.configPath()).fileName(), {}},
        {tr("Profiles"), root.relativeFilePath(server.profilesPath()), {}},
        {
            tr("BattlEye"), root.exists("battleye") ? tr("present") : tr("missing"),
            root.exists("battleye") ? "success" : "warning"
        },
        {tr("Whitelist"), whitelist ? entryCount(whitelist->entries().size()) : tr("missing"), {}},
        {tr("Launch file"), launchFile, {}},
    });
}
