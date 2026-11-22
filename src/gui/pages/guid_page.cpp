#include "guid_page.h"

#include "core/day_night_cycle.h"
#include "core/guid.h"
#include "core/whitelist.h"
#include "gui/app_settings.h"
#include "gui/icons.h"
#include "gui/widgets/divider.h"
#include "gui/widgets/page_header.h"

#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QStyle>
#include <QVBoxLayout>

namespace {
    enum ResultColumn { GuidColumn, StateColumn, CommentColumn, CopyColumn };

    void setVariant(QWidget *widget, const QString &variant) {
        widget->setProperty("variant", variant);
        widget->style()->unpolish(widget);
        widget->style()->polish(widget);
    }
}

GuidPage::GuidPage(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(20);
    layout->addWidget(new PageHeader(tr("GUID & Whitelist"),
                                     tr("Generates the BattlEye GUIDs of SteamID64s and maintains whitelist.txt.")));

    m_generateCard = new Card(tr("Generate"));
    m_steamIds = new QPlainTextEdit;
    m_steamIds->setProperty("role", "code");
    m_steamIds->setPlaceholderText("76561190000000001\n76561190000000002");
    m_steamIds->setFixedWidth(220);
    auto *idsLabel = new QLabel(tr("SteamID64"));
    idsLabel->setProperty("role", "field-label");
    auto *idsHint = new QLabel(tr("One per line"));
    idsHint->setProperty("role", "field-hint");
    auto *idsColumn = new QVBoxLayout;
    idsColumn->setSpacing(6);
    idsColumn->addWidget(idsLabel);
    idsColumn->addWidget(m_steamIds, 1);
    idsColumn->addWidget(idsHint);

    m_results = new QTableWidget(0, 4);
    m_results->setHorizontalHeaderLabels({tr("GUID"), tr("Status"), tr("Comment"), QString()});
    m_results->horizontalHeader()->setSectionResizeMode(GuidColumn, QHeaderView::ResizeToContents);
    m_results->horizontalHeader()->setSectionResizeMode(StateColumn, QHeaderView::ResizeToContents);
    m_results->horizontalHeader()->setSectionResizeMode(CommentColumn, QHeaderView::Stretch);
    m_results->horizontalHeader()->setSectionResizeMode(CopyColumn, QHeaderView::Fixed);
    m_results->setColumnWidth(CopyColumn, 44);
    m_results->verticalHeader()->hide();
    m_results->setSelectionMode(QAbstractItemView::NoSelection);
    m_results->setEditTriggers(QAbstractItemView::AllEditTriggers);
    m_results->setIconSize(QSize(16, 16));
    auto *guidLabel = new QLabel(tr("GUID"));
    guidLabel->setProperty("role", "field-label");
    auto *resultColumn = new QVBoxLayout;
    resultColumn->setSpacing(6);
    resultColumn->addWidget(guidLabel);
    resultColumn->addWidget(m_results, 1);

    auto *work = new QHBoxLayout;
    work->setSpacing(20);
    work->addLayout(idsColumn);
    work->addWidget(new Divider(Qt::Vertical));
    work->addLayout(resultColumn, 1);
    m_generateCard->body()->addLayout(work);

    m_copyAll = new QPushButton(tr("Copy all"));
    m_copyAll->setProperty("variant", "ghost");
    m_copyAll->ensurePolished();
    m_copyAll->setIcon(Icons::get("copy", m_copyAll->palette().color(QPalette::ButtonText)));
    m_addNew = new QPushButton;
    m_addNew->setProperty("variant", "primary");
    m_addNew->ensurePolished();
    m_addNew->setIcon(Icons::get("plus", m_addNew->palette().color(QPalette::ButtonText)));
    m_generateCard->addFooterWidget(m_copyAll);
    m_generateCard->addFooterWidget(m_addNew);
    layout->addWidget(m_generateCard);

    m_listCard = new Card;
    m_enabled = new QLabel;
    m_enabled->setProperty("role", "badge");
    m_listCard->addHeaderWidget(m_enabled);
    m_table = new QTableWidget(0, 3);
    m_table->setHorizontalHeaderLabels({tr("GUID"), tr("Comment"), QString()});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    m_table->setColumnWidth(2, 44);
    m_table->setIconSize(QSize(16, 16));
    m_table->verticalHeader()->hide();
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    m_table->ensurePolished();
    m_trash = Icons::get("trash", m_table->palette().color(QPalette::Text));
    m_copy = Icons::get("copy", m_table->palette().color(QPalette::Text));
    m_listed = Icons::get("check", Icons::themeColor("field-hint", "success"));
    m_new = Icons::get("plus", m_table->palette().color(QPalette::Text));
    m_invalid = Icons::get("alert-triangle", Icons::themeColor("field-hint", "error"));
    m_listCard->body()->addWidget(m_table);
    layout->addWidget(m_listCard, 1);

    connect(m_steamIds, &QPlainTextEdit::textChanged, this, &GuidPage::updateGuids);
    connect(m_results, &QTableWidget::cellClicked, this, [this](int row, int column) {
        if (const QString guid = m_results->item(row, GuidColumn)->data(Qt::UserRole).toString();
            column == CopyColumn && !guid.isEmpty()) {
            QGuiApplication::clipboard()->setText(guid);
        }
    });
    connect(m_table, &QTableWidget::cellClicked, this, [this](int row, int column) {
        if (column == 2) {
            remove(m_table->item(row, 2)->data(Qt::UserRole).toString());
        }
    });
    connect(m_copyAll, &QPushButton::clicked, this, [this] {
        QStringList guids;
        for (int row = 0; row < m_results->rowCount(); ++row) {
            if (const QString guid = m_results->item(row, GuidColumn)->data(Qt::UserRole).toString(); !guid.isEmpty()) {
                guids.append(guid);
            }
        }
        QGuiApplication::clipboard()->setText(guids.join('\n'));
    });
    connect(m_addNew, &QPushButton::clicked, this, &GuidPage::addNew);
    updateGuids();
}

void GuidPage::setServer(const ServerDirectory &server) {
    m_server = server;
    reload();
    updateGuids();
}

void GuidPage::updateGuids() {
    const auto whitelist = m_server ? Whitelist::load(m_server->whitelistPath()) : std::unexpected(QString());
    QStringList steamIds;
    for (const QString &line: m_steamIds->toPlainText().split('\n')) {
        if (const QString steamId = line.trimmed(); !steamId.isEmpty() && !steamIds.contains(steamId)) {
            steamIds.append(steamId);
        }
    }

    int valid = 0;
    int fresh = 0;

    m_results->setRowCount(0);
    for (const QString &steamId: steamIds) {
        const auto guid = Guid::generate(steamId);
        const bool listed = guid && whitelist && whitelist->contains(*guid);
        const int row = m_results->rowCount();
        m_results->insertRow(row);

        auto *guidItem = new QTableWidgetItem(guid ? *guid : steamId);
        guidItem->setFont(QFont("Geist Mono"));
        guidItem->setFlags(guidItem->flags() & ~Qt::ItemIsEditable);
        guidItem->setData(Qt::UserRole, guid ? *guid : QString());
        guidItem->setToolTip(guid ? steamId : guid.error());
        m_results->setItem(row, GuidColumn, guidItem);
        auto *state = new QTableWidgetItem(guid ? (listed ? m_listed : m_new) : m_invalid,
                                           guid ? (listed ? tr("listed") : tr("new")) : tr("invalid"));
        state->setFlags(state->flags() & ~Qt::ItemIsEditable);
        state->setToolTip(guid ? QString() : guid.error());
        m_results->setItem(row, StateColumn, state);

        auto *comment = new QTableWidgetItem;
        if (!guid || listed) {
            comment->setFlags(comment->flags() & ~Qt::ItemIsEditable);
        }
        m_results->setItem(row, CommentColumn, comment);
        auto *copy = new QTableWidgetItem(guid ? m_copy : QIcon(), QString());
        copy->setFlags(copy->flags() & ~Qt::ItemIsEditable);
        copy->setToolTip(guid ? tr("Copy") : QString());
        m_results->setItem(row, CopyColumn, copy);

        valid += guid ? 1 : 0;
        fresh += guid && !listed ? 1 : 0;
    }

    const int invalid = static_cast<int>(steamIds.size()) - valid;
    QStringList counts{tr("%1 generated").arg(valid), tr("%1 new").arg(fresh)};
    if (invalid > 0) {
        counts.append(tr("%1 invalid").arg(invalid));
    }
    m_generateCard->setFooterText(counts.join(" · "));
    m_addNew->setText(tr("Add %1 to whitelist").arg(fresh));
    m_addNew->setEnabled(m_server.has_value() && fresh > 0);
    m_copyAll->setEnabled(valid > 0);
}

void GuidPage::reload() {
    m_table->setRowCount(0);
    if (!m_server) {
        return;
    }
    const auto enabled = DayNightCycle::currentValue(m_server->configPath(), "enableWhitelist");
    const bool active = enabled && *enabled > 0;
    m_enabled->setText(active ? tr("active") : tr("inactive"));
    setVariant(m_enabled, active ? "success" : "warning");
    m_enabled->setToolTip(active ? QString() : tr("enableWhitelist = 1 is not set in serverDZ.cfg"));

    const auto whitelist = Whitelist::load(m_server->whitelistPath());
    const QList<WhitelistEntry> entries = whitelist ? whitelist->entries() : QList<WhitelistEntry>();
    m_listCard->setTitle(
        tr("whitelist.txt · %1").arg(entries.size() == 1 ? tr("1 entry") : tr("%1 entries").arg(entries.size())));
    for (const WhitelistEntry &entry: entries) {
        const int row = m_table->rowCount();
        m_table->insertRow(row);
        auto *guid = new QTableWidgetItem(entry.guid);
        guid->setFont(QFont("Geist Mono"));
        m_table->setItem(row, 0, guid);
        m_table->setItem(row, 1, new QTableWidgetItem(entry.comment));
        auto *removeItem = new QTableWidgetItem(m_trash, QString());
        removeItem->setToolTip(tr("Remove"));
        removeItem->setData(Qt::UserRole, entry.guid);
        m_table->setItem(row, 2, removeItem);
    }
}

void GuidPage::addNew() {
    if (!m_server) {
        return;
    }
    const QString path = m_server->whitelistPath();
    if (!QFile::exists(path)) {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            QMessageBox::warning(this, tr("Whitelist"), file.errorString());
            return;
        }
    }
    AppSettings().backup(path);
    auto whitelist = Whitelist::load(path);
    if (!whitelist) {
        QMessageBox::warning(this, tr("Whitelist"), whitelist.error());
        return;
    }
    for (int row = 0; row < m_results->rowCount(); ++row) {
        const QString guid = m_results->item(row, GuidColumn)->data(Qt::UserRole).toString();
        if (guid.isEmpty() || whitelist->contains(guid)) {
            continue;
        }
        const auto added = whitelist->add(guid, m_results->item(row, CommentColumn)->text().trimmed());
        if (!added) {
            QMessageBox::warning(this, tr("Whitelist"), added.error());
            break;
        }
    }
    reload();
    updateGuids();
}

void GuidPage::remove(const QString &guid) {
    if (!m_server || guid.isEmpty()) {
        return;
    }
    AppSettings().backup(m_server->whitelistPath());
    auto whitelist = Whitelist::load(m_server->whitelistPath());
    const auto removed = whitelist ? whitelist->remove(guid) : std::unexpected(whitelist.error());
    if (!removed) {
        QMessageBox::warning(this, tr("Whitelist"), removed.error());
        return;
    }
    reload();
    updateGuids();
}
