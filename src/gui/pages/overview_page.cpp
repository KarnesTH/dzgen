#include "overview_page.h"

#include "core/day_night_cycle.h"
#include "core/economy_core.h"
#include "core/installed_mod.h"
#include "core/prefix_detector.h"
#include "core/service_installer.h"
#include "core/trader_plan.h"
#include "core/types_file.h"
#include "core/whitelist.h"
#include "gui/icons.h"
#include "gui/widgets/card.h"
#include "gui/widgets/page_header.h"

#include <QDir>
#include <QGridLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

namespace {
    enum Value { Map, Mods, TradeSystem, DayNight, BattlEye, WhitelistEntries, LaunchMethod, System };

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

    auto *serverCard = new Card(tr("Server"));
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(20);
    grid->setVerticalSpacing(20);
    const QStringList keys{
        tr("Mission"), tr("Mods"), tr("Trade system"), tr("Day/Night"),
        tr("BattlEye"), tr("Whitelist"), tr("Launch method"), tr("Platform")
    };
    for (int index = 0; index < keys.size(); ++index) {
        auto *cell = new QVBoxLayout;
        cell->setSpacing(4);
        auto *key = new QLabel(keys.at(index));
        key->setProperty("role", "field-hint");
        auto *value = new QLabel;
        cell->addWidget(key);
        cell->addWidget(value);
        grid->addLayout(cell, index / 4, index % 4);
        m_values.append(value);
    }
    for (int column = 0; column < 4; ++column) {
        grid->setColumnStretch(column, 1);
    }
    serverCard->body()->addLayout(grid);
    layout->addWidget(serverCard);

    auto *sourcesCard = new Card(tr("Types sources"));
    m_sources = new QTableWidget(0, 3);
    m_sources->setHorizontalHeaderLabels({tr("Source"), tr("Prefix"), tr("Types")});
    m_sources->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_sources->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_sources->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_sources->verticalHeader()->hide();
    m_sources->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_sources->setSelectionMode(QAbstractItemView::NoSelection);
    sourcesCard->body()->addWidget(m_sources);
    sourcesCard->setFooterText(tr("From cfgeconomycore.xml"));
    layout->addWidget(sourcesCard, 1);

    connect(reload, &QPushButton::clicked, this, [this] {
        if (m_server) {
            setServer(*m_server);
        }
    });
}

void OverviewPage::setServer(const ServerDirectory &server) {
    m_server = server;
    const QDir root(server.rootPath());

    const auto mods = InstalledMod::scan(server.rootPath());
    const qsizetype serverMods = mods ? std::ranges::count_if(*mods, &InstalledMod::serverMod) : 0;
    QStringList systems;
    for (const TradeTarget target: TraderPlan::targets(server)) {
        systems.append(target == TradeTarget::Expansion
                           ? "Expansion"
                           : target == TradeTarget::Trader
                                 ? "Trader"
                                 : "TraderPlus");
    }
    const auto day = DayNightCycle::currentValue(server.configPath(), "serverTimeAcceleration");
    const auto night = DayNightCycle::currentValue(server.configPath(), "serverNightTimeAcceleration");
    const auto whitelist = Whitelist::load(server.whitelistPath());
    QString launchMethod = tr("not set up");
    if (QFile::exists(ServiceInstaller("dayz-server").unitPath())) {
        launchMethod = tr("systemd service");
    } else if (root.exists("start_server.sh")) {
        launchMethod = "start_server.sh";
    } else if (root.exists("start_server.bat")) {
        launchMethod = "start_server.bat";
    } else if (root.exists("start_server.ps1")) {
        launchMethod = "start_server.ps1";
    }

    m_values[Map]->setText(server.mapName());
    m_values[Mods]->setText(tr("%1 installed, %2 server mods").arg(mods ? mods->size() : 0).arg(serverMods));
    m_values[TradeSystem]->setText(systems.isEmpty() ? tr("none") : systems.join(", "));
    m_values[DayNight]->setText(day && night ? QString::fromUtf8("×%1 / ×%2").arg(*day).arg(*night) : tr("not set"));
    m_values[BattlEye]->setText(root.exists("battleye") ? tr("present") : tr("missing"));
    m_values[WhitelistEntries]->setText(whitelist ? entryCount(whitelist->entries().size()) : tr("missing"));
    m_values[LaunchMethod]->setText(launchMethod);
    m_values[System]->setText(server.windowsServer() ? "Windows" : "Linux");

    m_sources->setRowCount(0);
    if (const auto core = EconomyCore::load(server.missionPath())) {
        QList<std::pair<QString, QList<TypeEntry> > > sources;
        for (const TypesSource &source: core->typesSources()) {
            const auto types = TypesFile::load(source.path);
            const QList<TypeEntry> entries = types ? types->entries() : QList<TypeEntry>();
            auto existing = std::ranges::find(sources, source.folder, &std::pair<QString, QList<TypeEntry> >::first);
            if (existing == sources.end()) {
                sources.append({source.folder, entries});
            } else {
                existing->second.append(entries);
            }
        }
        for (const auto &[folder, entries]: sources) {
            const int row = m_sources->rowCount();
            m_sources->insertRow(row);
            m_sources->setItem(row, 0, new QTableWidgetItem(folder));
            const auto prefix = folder == u"db" ? std::optional<QString>("Vanilla") : PrefixDetector::detect(entries);
            m_sources->setItem(row, 1, new QTableWidgetItem(prefix.value_or(QString())));
            auto *count = new QTableWidgetItem(QString::number(entries.size()));
            count->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_sources->setItem(row, 2, count);
        }
    }
}
