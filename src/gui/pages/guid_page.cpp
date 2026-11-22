#include "guid_page.h"

#include "core/day_night_cycle.h"
#include "core/guid.h"
#include "core/whitelist.h"
#include "gui/icons.h"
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
                                     tr("Generates the BattlEye GUID of a SteamID64 and maintains whitelist.txt.")));

    auto *row = new QHBoxLayout;
    row->setSpacing(20);

    auto *guidCard = new Card(tr("Generate GUID"));
    guidCard->setFixedWidth(480);
    m_steamId = new QLineEdit;
    m_steamId->setProperty("role", "mono");
    m_steamId->setPlaceholderText("7656119…");
    m_steamId->setMaxLength(17);
    m_steamIdField = new Field(tr("SteamID64"), m_steamId, tr("17 digits, starts with 7656119"));
    m_guid = new QLineEdit;
    m_guid->setReadOnly(true);
    m_guid->setProperty("role", "mono");
    auto *copy = new QPushButton;
    copy->setToolTip(tr("Copy"));
    copy->setFixedSize(m_guid->sizeHint().height(), m_guid->sizeHint().height());
    copy->ensurePolished();
    copy->setIcon(Icons::get("copy", copy->palette().color(QPalette::ButtonText)));
    auto *guidRow = new QWidget;
    guidRow->setAttribute(Qt::WA_TranslucentBackground);
    auto *guidLayout = new QHBoxLayout(guidRow);
    guidLayout->setContentsMargins(0, 0, 0, 0);
    guidLayout->setSpacing(10);
    guidLayout->addWidget(m_guid, 1);
    guidLayout->addWidget(copy);
    connect(copy, &QPushButton::clicked, this, [this] { QGuiApplication::clipboard()->setText(m_guid->text()); });
    m_state = new QLabel;
    m_state->setProperty("role", "badge");
    m_comment = new QLineEdit;
    m_comment->setPlaceholderText(tr("e.g. player name"));
    auto *commentField = new Field(tr("Comment"), m_comment, tr("Saved behind the GUID as // comment"));
    m_add = new QPushButton(tr("Add to whitelist"));
    m_add->setProperty("variant", "primary");
    m_add->ensurePolished();
    m_add->setIcon(Icons::get("plus", m_add->palette().color(QPalette::ButtonText)));
    m_remove = new QPushButton(tr("Remove"));
    m_remove->setProperty("variant", "ghost");
    m_remove->ensurePolished();
    m_remove->setIcon(Icons::get("trash", m_remove->palette().color(QPalette::ButtonText)));
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    buttons->addWidget(m_add);
    buttons->addWidget(m_remove);
    buttons->addStretch(1);
    guidCard->body()->addWidget(m_steamIdField);
    guidCard->body()->addWidget(new Field(tr("GUID"), guidRow));
    guidCard->body()->addWidget(m_state, 0, Qt::AlignLeft);
    guidCard->body()->addWidget(commentField);
    guidCard->body()->addLayout(buttons);
    guidCard->body()->addStretch(1);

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
    m_table->ensurePolished();
    m_trash = Icons::get("trash", m_table->palette().color(QPalette::Text));
    connect(m_table, &QTableWidget::cellClicked, this, [this](int row, int column) {
        if (column == 2) {
            remove(m_table->item(row, 2)->data(Qt::UserRole).toString());
        }
    });
    m_table->verticalHeader()->hide();
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    m_listCard->body()->addWidget(m_table);

    row->addWidget(guidCard, 0, Qt::AlignTop);
    row->addWidget(m_listCard, 1);
    layout->addLayout(row, 1);

    connect(m_steamId, &QLineEdit::textChanged, this, &GuidPage::updateGuid);
    connect(m_add, &QPushButton::clicked, this, &GuidPage::add);
    connect(m_remove, &QPushButton::clicked, this, [this] { remove(m_guid->text()); });
    updateGuid();
}

void GuidPage::setServer(const ServerDirectory &server) {
    m_server = server;
    reload();
    updateGuid();
}

void GuidPage::updateGuid() {
    const QString steamId = m_steamId->text().trimmed();
    const auto guid = steamId.isEmpty()
                          ? std::expected<QString, QString>(std::unexpected(QString()))
                          : Guid::generate(steamId);
    if (!guid) {
        m_guid->setText(QString());
        m_steamIdField->setHint(guid.error().isEmpty() ? tr("17 digits, starts with 7656119") : guid.error(),
                                guid.error().isEmpty() ? QString() : "error");
        m_state->hide();
        m_add->setEnabled(false);
        m_remove->setEnabled(false);
        return;
    }
    m_guid->setText(*guid);
    m_guid->setCursorPosition(0);
    m_steamIdField->setHint(tr("17 digits, starts with 7656119"));

    const auto whitelist = m_server ? Whitelist::load(m_server->whitelistPath()) : std::unexpected(QString());
    const bool listed = whitelist && whitelist->contains(*guid);
    m_state->setText(listed ? tr("On the whitelist") : tr("Not on the whitelist"));
    setVariant(m_state, listed ? "success" : QString());
    m_state->show();
    m_add->setEnabled(m_server.has_value() && !listed);
    m_remove->setEnabled(listed);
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

void GuidPage::add() {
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
    auto whitelist = Whitelist::load(path);
    const auto added = whitelist
                           ? whitelist->add(m_guid->text(), m_comment->text().trimmed())
                           : std::unexpected(whitelist.error());
    if (!added) {
        QMessageBox::warning(this, tr("Whitelist"), added.error());
        return;
    }
    m_comment->clear();
    reload();
    updateGuid();
}

void GuidPage::remove(const QString &guid) {
    if (!m_server || guid.isEmpty()) {
        return;
    }
    auto whitelist = Whitelist::load(m_server->whitelistPath());
    const auto removed = whitelist ? whitelist->remove(guid) : std::unexpected(whitelist.error());
    if (!removed) {
        QMessageBox::warning(this, tr("Whitelist"), removed.error());
        return;
    }
    reload();
    updateGuid();
}
