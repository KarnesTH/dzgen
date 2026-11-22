#include "trader_page.h"

#include "core/categorizer.h"
#include "core/expansion_market_writer.h"
#include "core/price_calculator.h"
#include "gui/app_settings.h"
#include "gui/icons.h"
#include "gui/widgets/divider.h"
#include "gui/widgets/page_header.h"

#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIntValidator>
#include <QLineEdit>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>

namespace {
    void repolish(QWidget *widget, const char *name, const QVariant &value) {
        widget->setProperty(name, value);
        widget->style()->unpolish(widget);
        widget->style()->polish(widget);
    }

    /// Wraps a label with role mono in a transparent cell widget with the horizontal item padding of the table.
    QWidget *monoCell(const QString &text, Qt::Alignment alignment, const QString &toolTip = {}) {
        auto *cell = new QWidget;
        cell->setAttribute(Qt::WA_TranslucentBackground);
        auto *layout = new QHBoxLayout(cell);
        layout->setContentsMargins(12, 0, 12, 0);
        auto *label = new QLabel(text);
        label->setProperty("role", "mono");
        label->setAlignment(alignment | Qt::AlignVCenter);
        label->setToolTip(toolTip);
        layout->addWidget(label);
        return cell;
    }
}

TraderPage::TraderPage(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(20);
    layout->addWidget(new PageHeader(tr("Trader"),
                                     tr("Generates trader categories with prices from the types of one source.")));

    m_state = new Alert("warning");
    m_state->hide();
    layout->addWidget(m_state);

    auto *sourceCard = new Card(tr("Source"));
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(16);
    for (int column = 0; column < 3; ++column) {
        grid->setColumnStretch(column, 1);
    }

    auto *targets = new QWidget;
    targets->setAttribute(Qt::WA_TranslucentBackground);
    auto *targetLayout = new QHBoxLayout(targets);
    targetLayout->setContentsMargins(0, 0, 0, 0);
    targetLayout->setSpacing(0);
    const QList<std::pair<TradeTarget, QString> > targetNames{
        {TradeTarget::Expansion, "Expansion"}, {TradeTarget::Trader, "Trader"}, {TradeTarget::TraderPlus, "TraderPlus"}
    };
    for (const auto &[target, name]: targetNames) {
        auto *button = new QPushButton(name);
        button->setProperty("scale", "sm");
        button->setProperty("join", m_targetButtons.isEmpty()
                                        ? "first"
                                        : m_targetButtons.size() == 1
                                              ? "middle"
                                              : "last");
        button->setEnabled(false);
        targetLayout->addWidget(button, 1);
        m_targetButtons.append(button);
        connect(button, &QPushButton::clicked, this, [this, target] { selectTarget(target); });
    }
    m_source = new QComboBox;
    m_fallback = new QComboBox;
    m_fallbackField = new Field(tr("Trader without match"), m_fallback);
    grid->addWidget(new Field(tr("Trade system"), targets), 0, 0, Qt::AlignTop);
    grid->addWidget(new Field(tr("Types source"), m_source), 0, 1, Qt::AlignTop);
    grid->addWidget(m_fallbackField, 0, 2, Qt::AlignTop);

    m_exclude = new PatternInput("*_Ruined");
    m_include = new PatternInput(tr("Pattern"));
    m_overwrite = new QCheckBox(tr("Replace existing categories"));
    m_overwrite->setProperty("role", "toggle");
    QLabel probe;
    probe.setProperty("role", "field-label");
    probe.ensurePolished();
    auto *overwriteBox = new QWidget;
    overwriteBox->setAttribute(Qt::WA_TranslucentBackground);
    auto *overwriteLayout = new QVBoxLayout(overwriteBox);
    overwriteLayout->setContentsMargins(0, probe.sizeHint().height() + 6, 0, 0);
    overwriteLayout->addWidget(m_overwrite);
    overwriteLayout->addStretch(1);
    grid->addWidget(new Field(tr("Exclude"), m_exclude), 1, 0, Qt::AlignTop);
    grid->addWidget(new Field(tr("Keep anyway"), m_include), 1, 1, Qt::AlignTop);
    grid->addWidget(overwriteBox, 1, 2, Qt::AlignTop);
    sourceCard->body()->addLayout(grid);
    layout->addWidget(sourceCard);

    auto *previewCard = new Card(tr("Preview"));
    previewCard->setBodyFlush();
    previewCard->body()->setSpacing(0);
    previewCard->body()->addWidget(new Divider);
    auto *split = new QHBoxLayout;
    split->setSpacing(0);

    m_categoryList = new QListWidget;
    m_categoryList->setProperty("flush", true);
    m_categoryList->setFixedWidth(240);
    split->addWidget(m_categoryList);
    split->addWidget(new Divider(Qt::Vertical));

    auto *detail = new QVBoxLayout;
    detail->setSpacing(0);
    auto *detailHeader = new QHBoxLayout;
    detailHeader->setContentsMargins(20, 12, 20, 12);
    detailHeader->setSpacing(10);
    m_categoryName = new QLabel;
    m_categoryName->setProperty("role", "strong");
    m_categoryCount = new QLabel;
    m_categoryCount->setProperty("role", "badge");
    m_categoryCount->setProperty("scale", "sm");
    m_trader = new QComboBox;
    m_trader->setProperty("scale", "sm");
    m_trader->setPlaceholderText(tr("Choose trader"));
    detailHeader->addWidget(m_categoryName);
    detailHeader->addWidget(m_categoryCount, 0, Qt::AlignVCenter);
    detailHeader->addStretch(1);
    detailHeader->addWidget(m_trader);
    detail->addLayout(detailHeader);

    m_items = new QTableWidget(0, 3);
    m_items->setProperty("flush", true);
    m_items->setHorizontalHeaderLabels({tr("Item"), tr("Buy"), tr("Sell")});
    m_items->horizontalHeaderItem(0)->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_items->horizontalHeaderItem(1)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_items->horizontalHeaderItem(2)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_items->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_items->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    m_items->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    m_items->setColumnWidth(1, 150);
    m_items->setColumnWidth(2, 120);
    m_items->verticalHeader()->hide();
    m_items->verticalHeader()->setDefaultSectionSize(44);
    m_items->setShowGrid(false);
    m_items->setSelectionMode(QAbstractItemView::NoSelection);
    m_items->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_items->setFocusPolicy(Qt::NoFocus);
    detail->addWidget(m_items, 1);
    split->addLayout(detail, 1);
    previewCard->body()->addLayout(split, 1);

    m_categoriesInfo = new QLabel;
    m_entriesInfo = new QLabel;
    m_estimatedInfo = new QLabel;
    m_excludedInfo = new QLabel;
    for (QLabel *info: {m_categoriesInfo, m_entriesInfo, m_estimatedInfo, m_excludedInfo}) {
        info->setProperty("role", "muted");
        previewCard->addFooterInfo(info);
    }
    m_estimatedInfo->setProperty("variant", "warning");

    m_openFolder = new QPushButton(tr("Open folder"));
    m_openFolder->setProperty("variant", "ghost");
    m_openFolder->setProperty("scale", "sm");
    m_openFolder->ensurePolished();
    m_openFolder->setIcon(Icons::get("folder", m_openFolder->palette().color(QPalette::ButtonText)));
    m_openFolder->hide();
    m_write = new QPushButton;
    m_write->setProperty("variant", "primary");
    m_write->setProperty("scale", "sm");
    m_write->ensurePolished();
    m_write->setIcon(Icons::get("check", m_write->palette().color(QPalette::ButtonText)));
    previewCard->addFooterWidget(m_openFolder);
    previewCard->addFooterWidget(m_write);
    layout->addWidget(previewCard, 1);

    m_estimated = Icons::get("info-circle", Icons::themeColor("field-hint", "warning"));

    connect(m_source, &QComboBox::activated, this, &TraderPage::rebuild);
    connect(m_exclude, &PatternInput::changed, this, &TraderPage::rebuild);
    connect(m_include, &PatternInput::changed, this, &TraderPage::rebuild);
    connect(m_overwrite, &QCheckBox::toggled, this, [this] {
        m_written = false;
        updateState();
    });
    connect(m_fallback, &QComboBox::activated, this, [this] {
        m_written = false;
        fillCategories();
        showCategory(m_current);
        updateState();
    });
    connect(m_trader, &QComboBox::activated, this, [this](int index) {
        if (m_current < 0) {
            return;
        }
        m_manual[m_current] = index;
        m_written = false;
        updateState();
    });
    connect(m_categoryList, &QListWidget::currentRowChanged, this, &TraderPage::showCategory);
    connect(m_openFolder, &QPushButton::clicked, this, [this] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(targetPath()));
    });
    connect(m_write, &QPushButton::clicked, this, &TraderPage::write);
}

void TraderPage::setServer(const ServerDirectory &server) {
    m_server = server;
    m_exclude->clear();
    m_include->clear();
    m_overwrite->setChecked(AppSettings().overwriteByDefault());

    m_source->clear();
    if (const auto sources = TraderPlan::sources(server)) {
        m_source->addItems(*sources);
    }
    const QList<TradeTarget> found = TraderPlan::targets(server);
    for (qsizetype index = 0; index < m_targetButtons.size(); ++index) {
        m_targetButtons.at(index)->setEnabled(found.contains(static_cast<TradeTarget>(index)));
    }
    selectTarget(found.isEmpty() ? TradeTarget::Expansion : found.first());
}

void TraderPage::selectTarget(TradeTarget target) {
    m_target = target;
    for (qsizetype index = 0; index < m_targetButtons.size(); ++index) {
        repolish(m_targetButtons.at(index), "variant", static_cast<TradeTarget>(index) == target ? "primary" : "");
    }
    m_fallbackField->setVisible(target != TradeTarget::Expansion);
    m_trader->setVisible(target != TradeTarget::Expansion);
    rebuild();
}

void TraderPage::rebuild() {
    m_categories.clear();
    m_excluded = 0;
    m_detected.clear();
    m_manual.clear();
    m_existing.clear();
    m_traders.clear();
    m_traderConfig.reset();
    m_traderPlusConfig.reset();
    m_error.clear();
    m_written = false;

    if (!m_server || TraderPlan::targets(*m_server).isEmpty()) {
        m_error = m_server
                      ? tr("No trade system found in %1 (Expansion market, Trader or TraderPlus).").arg(
                          m_server->profilesPath())
                      : QString();
    } else {
        QApplication::setOverrideCursor(Qt::WaitCursor);
        if (m_target == TradeTarget::Trader) {
            if (const auto config = TraderConfig::load(TraderPlan::traderPath(*m_server))) {
                m_traderConfig = *config;
                for (const TraderModTrader &trader: config->traders()) {
                    m_traders.append(trader.name);
                }
            } else {
                m_error = config.error();
            }
        } else if (m_target == TradeTarget::TraderPlus) {
            if (const auto config = TraderPlusConfig::load(TraderPlan::traderPlusPath(*m_server))) {
                m_traderPlusConfig = *config;
                for (const TraderPlusTrader &trader: config->traders()) {
                    m_traders.append(QString("%1 · %2 (%3)").arg(QString::number(trader.id), trader.role, trader.name));
                }
            } else {
                m_error = config.error();
            }
        }
        if (m_error.isEmpty()) {
            const auto plan = TraderPlan::create(*m_server, m_target, m_source->currentText(), m_exclude->patterns(),
                                                 m_include->patterns(), std::nullopt);
            if (plan) {
                m_prefix = plan->prefix();
                m_categories = plan->categories();
                m_excluded = plan->excluded().size();
            } else {
                m_error = plan.error();
            }
        }
        QApplication::restoreOverrideCursor();
    }

    const QList<TraderPlusTrader> plusTraders = m_traderPlusConfig
                                                    ? m_traderPlusConfig->traders()
                                                    : QList<TraderPlusTrader>();
    for (const PlannedCategory &planned: std::as_const(m_categories)) {
        std::optional<qsizetype> trader;
        if (m_traderConfig) {
            trader = m_traderConfig->traderFor(planned.category.templateCategory);
        } else if (m_traderPlusConfig) {
            if (const auto id = m_traderPlusConfig->traderFor(planned.category.templateCategory)) {
                const auto found = std::ranges::find(plusTraders, *id, &TraderPlusTrader::id);
                if (found != plusTraders.end()) {
                    trader = found - plusTraders.begin();
                }
            }
        }
        m_detected.append(trader);
        m_manual.append(std::nullopt);
        m_existing.append(m_traderConfig
                              ? m_traderConfig->hasCategory(nameOf(planned))
                              : m_traderPlusConfig
                                    ? m_traderPlusConfig->hasCategory(nameOf(planned))
                                    : QFile::exists(QDir(targetPath()).filePath(nameOf(planned))));
    }

    const int fallback = m_fallback->currentIndex();
    m_fallback->clear();
    m_fallback->addItems(m_traders);
    m_fallback->addItem(tr("Choose per category"));
    m_fallback->setCurrentIndex(fallback >= 0 && fallback < m_traders.size()
                                    ? fallback
                                    : static_cast<int>(m_traders.size()));
    m_trader->clear();
    m_trader->addItems(m_traders);

    const QString shown = m_current >= 0 && m_categoryList->item(m_current)
                              ? m_categoryList->item(m_current)->data(Qt::UserRole).toString()
                              : QString();
    m_current = -1;
    fillCategories();
    int row = 0;
    for (int index = 0; index < m_categories.size(); ++index) {
        if (Categorizer::displayName(m_prefix, m_categories.at(index).category) == shown) {
            row = index;
        }
    }
    m_categoryList->setCurrentRow(m_categories.isEmpty() ? -1 : row);
    if (m_categories.isEmpty()) {
        showCategory(-1);
    }
    updateState();
}

void TraderPage::fillCategories() {
    QSignalBlocker blocker(m_categoryList);
    const int current = m_categoryList->currentRow();
    m_categoryList->clear();
    m_categoryList->ensurePolished();
    for (const PlannedCategory &planned: std::as_const(m_categories)) {
        const QString name = Categorizer::displayName(m_prefix, planned.category);
        auto *row = new QWidget;
        row->setAttribute(Qt::WA_TranslucentBackground);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(8);
        auto *label = new QLabel(name);
        auto *count = new QLabel(QString::number(planned.groups.size()));
        count->setProperty("role", "count");
        rowLayout->addWidget(label, 1);
        rowLayout->addWidget(count);
        label->ensurePolished();
        count->ensurePolished();
        auto *item = new QListWidgetItem(m_categoryList);
        item->setData(Qt::UserRole, name);
        item->setSizeHint(rowLayout->sizeHint() + QSize(0, 16));
        m_categoryList->setItemWidget(item, row);
    }
    m_categoryList->setCurrentRow(current);
}

void TraderPage::showCategory(int row) {
    m_current = row;
    m_items->setRowCount(0);
    if (row < 0 || row >= m_categories.size()) {
        m_categoryName->clear();
        m_categoryCount->hide();
        m_trader->setEnabled(false);
        m_trader->setCurrentIndex(-1);
        return;
    }
    const PlannedCategory &planned = m_categories.at(row);
    m_categoryName->setText(Categorizer::displayName(m_prefix, planned.category));
    m_categoryCount->setText(QString::number(planned.groups.size()));
    m_categoryCount->show();
    const auto trader = traderOf(row);
    m_trader->setEnabled(true);
    m_trader->setCurrentIndex(trader ? static_cast<int>(*trader) : -1);

    m_items->setRowCount(static_cast<int>(planned.groups.size()));
    for (int line = 0; line < planned.groups.size(); ++line) {
        const PricedGroup &priced = planned.groups.at(line);
        QStringList variants;
        for (const TypeEntry &variant: priced.group.variants) {
            variants.append(variant.name);
        }
        m_items->setCellWidget(line, 0, monoCell(priced.group.base.name, Qt::AlignLeft, variants.join('\n')));

        auto *buyCell = new QWidget;
        buyCell->setAttribute(Qt::WA_TranslucentBackground);
        auto *buyLayout = new QHBoxLayout(buyCell);
        buyLayout->setContentsMargins(0, 0, 12, 0);
        buyLayout->setSpacing(6);
        buyLayout->addStretch(1);
        if (priced.estimated) {
            auto *icon = new QLabel;
            icon->setPixmap(m_estimated.pixmap(13, 13));
            icon->setToolTip(tr("Estimated, the types have no nominal"));
            buyLayout->addWidget(icon);
        }
        auto *edit = new QLineEdit(QString::number(priced.maxPrice));
        edit->setProperty("role", "mono");
        edit->setProperty("scale", "sm");
        edit->setAlignment(Qt::AlignRight);
        edit->setFixedWidth(90);
        edit->setValidator(new QIntValidator(1, 9999999, edit));
        buyLayout->addWidget(edit);
        m_items->setCellWidget(line, 1, buyCell);
        connect(edit, &QLineEdit::editingFinished, this, [this, line, edit] { changePrice(line, edit); });

        m_items->setCellWidget(line, 2, monoCell(QString::number(priced.minPrice), Qt::AlignRight));
    }
}

void TraderPage::changePrice(int row, QLineEdit *edit) {
    if (m_current < 0) {
        return;
    }
    PricedGroup &priced = m_categories[m_current].groups[row];
    bool valid = false;
    const int value = edit->text().trimmed().toInt(&valid);
    if (valid && value > 0 && PriceCalculator::roundPrice(value) != priced.maxPrice) {
        priced.maxPrice = PriceCalculator::roundPrice(value);
        priced.minPrice = PriceCalculator::roundPrice(priced.maxPrice * 0.6);
        m_written = false;
        updateState();
    }
    edit->setText(QString::number(priced.maxPrice));
    m_items->cellWidget(row, 2)->findChild<QLabel *>()->setText(QString::number(priced.minPrice));
}

std::optional<qsizetype> TraderPage::traderOf(int row) const {
    if (m_manual.at(row)) {
        return m_manual.at(row);
    }
    if (m_detected.at(row)) {
        return m_detected.at(row);
    }
    if (m_fallback->currentIndex() >= 0 && m_fallback->currentIndex() < m_traders.size()) {
        return m_fallback->currentIndex();
    }
    return std::nullopt;
}

void TraderPage::updateState() {
    int existing = 0;
    int unassigned = 0;
    int entries = 0;
    int estimated = 0;
    for (int row = 0; row < m_categories.size(); ++row) {
        if (m_existing.at(row) && !m_overwrite->isChecked()) {
            ++existing;
        }
        if (m_target != TradeTarget::Expansion && !traderOf(row)) {
            ++unassigned;
        }
        entries += static_cast<int>(m_categories.at(row).groups.size());
        estimated += static_cast<int>(std::ranges::count_if(m_categories.at(row).groups, &PricedGroup::estimated));
    }
    const auto count = static_cast<int>(m_categories.size());
    m_categoriesInfo->setText(count == 1 ? tr("1 category") : tr("%1 categories").arg(count));
    m_entriesInfo->setText(entries == 1 ? tr("1 entry") : tr("%1 entries").arg(entries));
    m_estimatedInfo->setText(tr("%1 estimated").arg(estimated));
    m_estimatedInfo->setVisible(estimated > 0);
    m_excludedInfo->setText(tr("%1 excluded").arg(m_excluded));

    m_state->show();
    if (!m_error.isEmpty()) {
        m_state->setVariant("error");
        m_state->setMessage(tr("No preview."), m_error);
    } else if (m_written) {
        m_state->setVariant("success");
        m_state->setMessage(count == 1 ? tr("1 category written.") : tr("%1 categories written.").arg(count),
                            m_target == TradeTarget::Expansion || !m_backups
                                ? tr("Restart the server.")
                                : tr("The previous files are next to them as .bak. Restart the server."));
    } else if (m_categories.isEmpty()) {
        m_state->setVariant("warning");
        m_state->setMessage(tr("Nothing to write."), tr("Every entry of this source is excluded."));
    } else if (existing > 0) {
        m_state->setVariant("error");
        m_state->setMessage(tr("Already exists."),
                            (existing == 1
                                 ? tr("1 category already exists.")
                                 : tr("%1 categories already exist.").arg(existing)) + ' '
                            + tr("Turn on \"Replace existing categories\"."));
    } else if (unassigned > 0) {
        m_state->setVariant("warning");
        m_state->setMessage(tr("Trader missing."),
                            unassigned == 1
                                ? tr("Choose a trader for 1 category.")
                                : tr("Choose a trader for %1 categories.").arg(unassigned));
    } else if (m_traderPlusConfig && m_traderPlusConfig->categoryCount() == 0) {
        m_state->setVariant("warning");
        m_state->setMessage(tr("No comparison prices."),
                            tr("%1 has no categories yet, all prices are based on the default price.")
                            .arg(TraderPlusConfig::PriceFileName));
    } else {
        m_state->hide();
    }

    m_openFolder->setVisible(m_written);
    m_write->setText(m_written
                         ? tr("Written")
                         : count == 1
                               ? tr("Write 1 category")
                               : tr("Write %1 categories").arg(count));
    m_write->setEnabled(!m_written && m_error.isEmpty() && count > 0 && existing == 0 && unassigned == 0);
}

void TraderPage::write() {
    if (!m_server) {
        return;
    }
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QString error;
    const bool overwrite = m_overwrite->isChecked();
    m_backups = AppSettings().backups();
    if (m_target == TradeTarget::Expansion) {
        const ExpansionMarketWriter writer(m_server->profilesPath(), m_prefix);
        QList<ItemCategory> categories;
        for (const PlannedCategory &planned: std::as_const(m_categories)) {
            if (const auto written = writer.writeCategory(planned.category, planned.groups, overwrite); !written) {
                error = written.error();
                break;
            }
            categories.append(planned.category);
        }
        if (error.isEmpty()) {
            if (const auto assignments = writer.assignToTraders(categories); !assignments) {
                error = assignments.error();
            }
        }
    } else if (m_traderConfig) {
        QList<TraderModInsertion> insertions;
        for (int row = 0; row < m_categories.size(); ++row) {
            const PlannedCategory &planned = m_categories.at(row);
            insertions.append({
                *traderOf(row), nameOf(planned), TraderConfig::itemLines(planned.category, planned.groups)
            });
        }
        if (const auto written = m_traderConfig->write(insertions, overwrite, m_backups); !written) {
            error = written.error();
        }
    } else if (m_traderPlusConfig) {
        const QList<TraderPlusTrader> traders = m_traderPlusConfig->traders();
        QList<TraderPlusInsertion> insertions;
        for (int row = 0; row < m_categories.size(); ++row) {
            const PlannedCategory &planned = m_categories.at(row);
            insertions.append({
                traders.at(*traderOf(row)).id, nameOf(planned),
                TraderPlusConfig::products(planned.category, planned.groups)
            });
        }
        if (const auto written = m_traderPlusConfig->write(insertions, overwrite, m_backups); !written) {
            error = written.error();
        }
    }
    QApplication::restoreOverrideCursor();

    if (!error.isEmpty()) {
        m_state->setVariant("error");
        m_state->setMessage(tr("Not written."), error);
        m_state->show();
        return;
    }
    m_written = true;
    m_existing.fill(true);
    updateState();
}

QString TraderPage::targetPath() const {
    if (!m_server) {
        return {};
    }
    switch (m_target) {
        case TradeTarget::Expansion:
            return TraderPlan::marketPath(*m_server);
        case TradeTarget::Trader:
            return TraderPlan::traderPath(*m_server);
        case TradeTarget::TraderPlus:
            return TraderPlan::traderPlusPath(*m_server);
    }
    return {};
}

QString TraderPage::nameOf(const PlannedCategory &planned) const {
    if (m_target == TradeTarget::Expansion) {
        return ExpansionMarketWriter(m_server->profilesPath(), m_prefix).marketName(planned.category) + ".json";
    }
    return Categorizer::displayName(m_prefix, planned.category);
}
