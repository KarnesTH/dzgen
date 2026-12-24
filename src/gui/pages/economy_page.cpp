#include "economy_page.h"

#include "core/economy_scaler.h"
#include "gui/icons.h"
#include "gui/widgets/card.h"
#include "gui/widgets/divider.h"
#include "gui/widgets/page_header.h"
#include "gui/widgets/toast.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLocale>
#include <QSignalBlocker>
#include <QStyle>
#include <QVBoxLayout>

#include <algorithm>

namespace {
    constexpr int CheckColumn = 0;
    constexpr int SourceColumn = 1;
    constexpr int PrefixColumn = 2;
    constexpr int TypesColumn = 3;
    constexpr int FactorColumn = 4;
    constexpr int CheckWidth = 44;
    constexpr int CheckMargin = 15;
    constexpr int VisibleRows = 4;

    const QList Factors{0.5, 1.0, 2.0, 3.0, 5.0, 10.0};

    QIcon buttonIcon(const QString &name, const QPushButton *button) {
        button->ensurePolished();
        return Icons::get(name, button->palette().color(QPalette::ButtonText));
    }
}

EconomyPage::EconomyPage(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(20);
    layout->addWidget(new PageHeader(
        tr("Economy"), tr("Multiplies the loot of the whole server. The trader prices follow automatically.")));

    auto *card = new Card(tr("Loot factor"));
    card->setBodyFlush();
    card->body()->setSpacing(0);
    m_active = new QLabel;
    m_active->setProperty("role", "badge");
    m_active->setProperty("scale", "sm");
    card->addHeaderWidget(m_active);

    QStringList labels;
    for (const double factor: Factors) {
        labels.append(EconomyScaler::factorText(factor));
    }
    m_factors = new Join(labels);
    m_own = new QLineEdit;
    m_own->setProperty("role", "mono");
    m_own->setPlaceholderText(tr("e.g. 1.5x"));
    m_ownField = new Field(tr("Own factor"), m_own);
    m_ownField->setFixedWidth(200);
    auto *inputs = new QHBoxLayout;
    inputs->setContentsMargins(20, 0, 20, 20);
    inputs->setSpacing(24);
    inputs->addWidget(new Field(tr("Factor"), m_factors), 1, Qt::AlignTop);
    inputs->addWidget(m_ownField, 0, Qt::AlignTop);
    card->body()->addLayout(inputs);
    card->body()->addWidget(new Divider);

    m_scope = new QLabel;
    m_scope->setTextFormat(Qt::RichText);
    m_types = new QLabel;
    m_types->setProperty("role", "muted");
    m_adjust = new QPushButton(tr("Adjust selection"));
    m_adjust->setProperty("variant", "ghost");
    m_adjust->setProperty("scale", "sm");
    m_adjust->setLayoutDirection(Qt::RightToLeft);
    auto *scope = new QHBoxLayout;
    scope->setContentsMargins(20, 12, 20, 12);
    scope->setSpacing(12);
    scope->addWidget(m_scope);
    scope->addWidget(m_types);
    scope->addStretch(1);
    scope->addWidget(m_adjust);
    card->body()->addLayout(scope);

    m_table = new QTableWidget(0, 5);
    m_table->setProperty("hover", "none");
    m_table->setHorizontalHeaderLabels({QString(), tr("Source"), tr("Prefix"), tr("Types"), tr("Factor")});
    for (const int column: {SourceColumn, PrefixColumn}) {
        m_table->horizontalHeaderItem(column)->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    }
    for (const int column: {TypesColumn, FactorColumn}) {
        m_table->horizontalHeaderItem(column)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    }
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(SourceColumn, QHeaderView::Stretch);
    m_table->setColumnWidth(CheckColumn, CheckWidth);
    m_table->setColumnWidth(PrefixColumn, 140);
    m_table->setColumnWidth(TypesColumn, 110);
    m_table->setColumnWidth(FactorColumn, 140);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(40);
    m_table->setShowGrid(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    m_all = new QCheckBox(m_table->horizontalHeader());
    m_all->setToolTip(tr("All sources"));
    m_all->setAccessibleName(tr("All sources"));
    m_selection = new QWidget;
    m_selection->setAttribute(Qt::WA_TranslucentBackground);
    auto *selection = new QVBoxLayout(m_selection);
    selection->setContentsMargins(20, 0, 20, 16);
    selection->addWidget(m_table);
    card->body()->addWidget(m_selection);

    m_write = new QPushButton;
    m_write->setProperty("variant", "primary");
    card->addFooterWidget(m_write);
    layout->addWidget(card);
    layout->addStretch(1);
    setSelectionVisible(false);

    connect(m_factors, &Join::clicked, this, [this](qsizetype index) {
        Toast::dismiss(this);
        m_own->clear();
        showFactorError(false);
        m_factor = Factors.at(index);
        update();
    });
    connect(m_own, &QLineEdit::textEdited, this, &EconomyPage::readFactor);
    connect(m_own, &QLineEdit::returnPressed, m_write, &QPushButton::click);
    connect(m_adjust, &QPushButton::clicked, this, [this] { setSelectionVisible(m_selection->isHidden()); });
    connect(m_table, &QTableWidget::itemChanged, this, [this](const QTableWidgetItem *item) {
        if (item->column() != CheckColumn) {
            return;
        }
        Toast::dismiss(this);
        const QString folder = m_sources.at(item->row()).folder;
        if (item->checkState() == Qt::Checked) {
            m_unselected.remove(folder);
        } else {
            m_unselected.insert(folder);
        }
        update();
    });
    connect(m_all, &QCheckBox::clicked, this, [this] {
        Toast::dismiss(this);
        const bool all = m_unselected.isEmpty();
        m_unselected.clear();
        if (all) {
            for (const SourceSummary &source: std::as_const(m_sources)) {
                m_unselected.insert(source.folder);
            }
        }
        fillSources();
        update();
    });
    connect(m_write, &QPushButton::clicked, this, &EconomyPage::write);
}

void EconomyPage::setServer(const ServerDirectory &server) {
    m_server = server;
    m_unselected.clear();
    m_factor.reset();
    m_own->clear();
    showFactorError(false);
    setSelectionVisible(false);
    if (isVisible()) {
        reload();
    }
}

void EconomyPage::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    reload();
}

void EconomyPage::reload() {
    if (!m_server) {
        return;
    }
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const auto core = EconomyCore::load(m_server->missionPath());
    const auto current = EconomyScaler::currentFactors(*m_server);
    const auto unchanged = EconomyScaler::create(*m_server, {});
    QApplication::restoreOverrideCursor();

    m_sources = core ? core->summaries() : QList<SourceSummary>();
    m_current = current.value_or(QHash<QString, double>());
    m_outdated = unchanged && unchanged->hasChanges();
    if (!unchanged) {
        m_sources.clear();
        Toast::notify(this, "error", tr("Economy not read"), unchanged.error());
    }
    const QList<double> factors = m_current.values();
    if (!m_factor && m_own->text().isEmpty() && !factors.isEmpty() &&
        std::ranges::all_of(factors, [&factors](double factor) { return factor == factors.first(); })) {
        m_factor = factors.first();
    }
    fillSources();
    update();
}

void EconomyPage::fillSources() {
    const QSignalBlocker blocker(m_table);
    m_table->setRowCount(static_cast<int>(m_sources.size()));
    for (int row = 0; row < m_sources.size(); ++row) {
        const SourceSummary &source = m_sources.at(row);
        auto *check = new QTableWidgetItem;
        check->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        check->setCheckState(m_unselected.contains(source.folder) ? Qt::Unchecked : Qt::Checked);
        check->setToolTip(source.folder);
        m_table->setItem(row, CheckColumn, check);
        auto *folder = new QTableWidgetItem(source.folder);
        folder->setFont(QFont("Geist Mono"));
        m_table->setItem(row, SourceColumn, folder);
        m_table->setItem(row, PrefixColumn, new QTableWidgetItem(source.prefix));
        for (const int column: {TypesColumn, FactorColumn}) {
            auto *number = new QTableWidgetItem(column == TypesColumn ? QLocale().toString(source.types) : QString());
            number->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_table->setItem(row, column, number);
        }
    }
    m_all->ensurePolished();
    m_all->adjustSize();
    const int header = m_table->horizontalHeader()->sizeHint().height();
    m_all->move(CheckMargin, (header - m_all->height()) / 2);
    const int frame = m_table->horizontalHeader()->sizeHint().height() + 2 * m_table->frameWidth();
    const int rowHeight = m_table->verticalHeader()->defaultSectionSize();
    const int rows = qMax(1, static_cast<int>(m_sources.size()));
    m_table->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    m_table->setMinimumHeight(frame + qMin(rows, VisibleRows) * rowHeight);
    m_table->setMaximumHeight(frame + rows * rowHeight);
}

void EconomyPage::update() {
    m_factors->setCurrent(m_factor && m_own->text().isEmpty() ? Factors.indexOf(*m_factor) : -1);

    const bool original = std::ranges::all_of(m_current, [](double factor) { return factor == 1.0; });
    m_active->setText(tr("Active: %1").arg(EconomyScaler::rangeText(m_current)));
    m_active->setProperty("variant", original ? "" : "primary");
    m_active->style()->unpolish(m_active);
    m_active->style()->polish(m_active);

    const QList<SourceSummary> sources = selected();
    const bool all = sources.size() == m_sources.size();
    qsizetype types = 0;
    bool applied = m_factor && !sources.isEmpty();
    for (const SourceSummary &source: sources) {
        types += source.types;
        applied = applied && m_current.value(source.folder, 1.0) == *m_factor;
    }
    const QString scope = all
                              ? tr("Complete economy")
                              : tr("%1 of %2 sources").arg(sources.size()).arg(m_sources.size());
    m_scope->setText(tr("Applies to: %1").arg("<b>" + scope + "</b>"));
    m_types->setText(tr("%1 types and their prices").arg(QLocale().toString(types)));
    m_all->setCheckState(all ? Qt::Checked : sources.isEmpty() ? Qt::Unchecked : Qt::PartiallyChecked);

    const QSignalBlocker blocker(m_table);
    for (int row = 0; row < m_sources.size(); ++row) {
        const QString folder = m_sources.at(row).folder;
        const QString current = EconomyScaler::factorText(m_current.value(folder, 1.0));
        const QString next = m_factor && !m_unselected.contains(folder)
                                 ? EconomyScaler::factorText(*m_factor)
                                 : current;
        m_table->item(row, FactorColumn)->setText(current == next ? current : current + " → " + next);
    }

    const QString factor = m_factor ? EconomyScaler::factorText(*m_factor) : QString();
    const bool restore = m_factor == 1.0 && all && !applied;
    m_write->setText(!m_factor || sources.isEmpty()
                         ? tr("Set economy")
                         : applied
                               ? (m_outdated ? tr("Apply %1 again") : tr("%1 is active")).arg(factor)
                               : restore
                                     ? tr("Restore original")
                                     : all
                                           ? tr("Set economy to %1").arg(factor)
                                           : sources.size() == 1
                                                 ? tr("Set 1 source to %1").arg(factor)
                                                 : tr("Set %1 sources to %2").arg(sources.size()).arg(factor));
    m_write->setEnabled(m_factor && !sources.isEmpty() && (!applied || m_outdated));
    m_write->setIcon(buttonIcon(restore ? "arrow-back-up" : "check", m_write));
}

void EconomyPage::readFactor() {
    Toast::dismiss(this);
    const bool empty = m_own->text().trimmed().isEmpty();
    const auto factor = EconomyScaler::parseFactor(m_own->text());
    m_factor = factor ? std::optional(*factor) : std::nullopt;
    showFactorError(!empty && !factor);
    update();
}

void EconomyPage::showFactorError(bool visible) {
    m_ownField->setHint(visible
                            ? tr("Allowed are %1 to %2").arg(
                                EconomyScaler::factorText(EconomyScaler::MinimumFactor),
                                EconomyScaler::factorText(EconomyScaler::MaximumFactor))
                            : QString(), "error");
    m_own->setProperty("state", visible ? "error" : "");
    m_own->style()->unpolish(m_own);
    m_own->style()->polish(m_own);
}

void EconomyPage::setSelectionVisible(bool visible) {
    m_selection->setVisible(visible);
    m_adjust->setIcon(buttonIcon(visible ? "chevron-up" : "chevron-down", m_adjust));
}

void EconomyPage::write() {
    if (!m_server || !m_factor) {
        return;
    }
    const QList<SourceSummary> sources = selected();
    QHash<QString, double> factors;
    for (const SourceSummary &source: sources) {
        factors.insert(source.folder, *m_factor);
    }
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const auto scaler = EconomyScaler::create(*m_server, factors);
    const auto written = scaler ? scaler->write() : std::unexpected(scaler.error());
    QApplication::restoreOverrideCursor();
    reload();
    if (!written) {
        Toast::notify(this, "error", tr("Not written"), written.error());
        return;
    }

    const bool restored = std::ranges::all_of(scaler->factors(), [](double factor) { return factor == 1.0; });
    const QString factor = EconomyScaler::factorText(*m_factor);
    if (restored) {
        Toast::notify(this, "success", tr("Original values restored"),
                      tr("%1 is deleted. Restart the server to load them.").arg(EconomyScaler::BackupFileName));
    } else {
        Toast::notify(this, "success", sources.size() == m_sources.size()
                                           ? tr("Economy set to %1").arg(factor)
                                           : sources.size() == 1
                                                 ? tr("1 source set to %1").arg(factor)
                                                 : tr("%1 sources set to %2").arg(sources.size()).arg(factor),
                      tr("The original values are in %1. Restart the server to load the new ones.").arg(
                          EconomyScaler::BackupFileName));
    }
    emit economyChanged();
}

QList<SourceSummary> EconomyPage::selected() const {
    QList<SourceSummary> sources;
    for (const SourceSummary &source: m_sources) {
        if (!m_unselected.contains(source.folder)) {
            sources.append(source);
        }
    }
    return sources;
}
