#include "day_night_page.h"

#include "core/day_night_cycle.h"
#include "gui/app_settings.h"
#include "gui/icons.h"
#include "gui/widgets/card.h"
#include "gui/widgets/divider.h"
#include "gui/widgets/page_header.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QVBoxLayout>

#include <cmath>

namespace {
    constexpr double PhaseMinutes = 720.0;

    /// Rounds the minutes and formats them as "2h 30min", "2h" or "45min".
    QString formatMinutes(double minutes) {
        const int total = static_cast<int>(std::lround(minutes));
        const int hours = total / 60;
        const int rest = total % 60;
        if (hours == 0) {
            return QString("%1min").arg(rest);
        }
        return rest == 0 ? QString("%1h").arg(hours) : QString("%1h %2min").arg(hours).arg(rest);
    }

    QString formatValue(const std::optional<double> &value) {
        return value ? QString::number(*value) : QString();
    }
}

DayNightPage::DayNightPage(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(20);
    layout->addWidget(new PageHeader(tr("Day/Night cycle"),
                                     tr(
                                         "Calculates the time accelerations of serverDZ.cfg from how long a day and a night should last.")));

    m_card = new Card;
    m_day = new QLineEdit;
    m_day->setProperty("role", "mono");
    m_day->setPlaceholderText("2h 30min");
    m_dayField = new Field(tr("Day"), m_day, tr("e.g. 2h 30min or 90min"));
    m_night = new QLineEdit;
    m_night->setProperty("role", "mono");
    m_night->setPlaceholderText("30min");
    m_nightField = new Field(tr("Night"), m_night, tr("e.g. 2h 30min or 90min"));
    auto *fields = new QHBoxLayout;
    fields->setSpacing(16);
    fields->addWidget(m_dayField, 1);
    fields->addWidget(m_nightField, 1);

    m_dayShare = new QLabel;
    m_dayShare->setProperty("role", "field-hint");
    m_nightShare = new QLabel;
    m_nightShare->setProperty("role", "field-hint");
    auto *shares = new QHBoxLayout;
    shares->addWidget(m_dayShare);
    shares->addStretch(1);
    shares->addWidget(m_nightShare);
    m_split = new QProgressBar;
    m_split->setProperty("variant", "warning");
    m_split->setTextVisible(false);
    auto *inputs = new QVBoxLayout;
    inputs->setSpacing(16);
    inputs->addLayout(fields);
    auto *splitBox = new QVBoxLayout;
    splitBox->setSpacing(6);
    splitBox->addLayout(shares);
    splitBox->addWidget(m_split);
    inputs->addLayout(splitBox);
    inputs->addStretch(1);

    m_table = new QTableWidget(2, 3);
    m_table->setHorizontalHeaderLabels({tr("Setting"), tr("Current"), tr("New")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->hide();
    m_table->setShowGrid(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    const QStringList keys{"serverTimeAcceleration", "serverNightTimeAcceleration"};
    for (int i = 0; i < keys.size(); ++i) {
        auto *key = new QTableWidgetItem(keys.at(i));
        key->setFont(QFont("Geist Mono"));
        m_table->setItem(i, 0, key);
        for (int column = 1; column < 3; ++column) {
            auto *value = new QTableWidgetItem;
            value->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_table->setItem(i, column, value);
        }
    }
    m_table->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_table->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);

    auto *work = new QHBoxLayout;
    work->setSpacing(20);
    work->addLayout(inputs, 1);
    work->addWidget(new Divider(Qt::Vertical));
    work->addWidget(m_table, 1, Qt::AlignTop);
    m_card->body()->addLayout(work);

    m_write = new QPushButton(tr("Write to serverDZ.cfg"));
    m_write->setProperty("variant", "primary");
    m_write->ensurePolished();
    m_write->setIcon(Icons::get("check", m_write->palette().color(QPalette::ButtonText)));
    m_card->addFooterWidget(m_write);

    m_result = new Alert("success");
    m_result->hide();
    layout->addWidget(m_result);
    layout->addWidget(m_card);
    layout->addStretch(1);

    connect(m_day, &QLineEdit::textChanged, this, &DayNightPage::update);
    connect(m_night, &QLineEdit::textChanged, this, &DayNightPage::update);
    connect(m_day, &QLineEdit::textEdited, m_result, &Alert::hide);
    connect(m_night, &QLineEdit::textEdited, m_result, &Alert::hide);
    connect(m_write, &QPushButton::clicked, this, &DayNightPage::write);
    update();
}

void DayNightPage::setServer(const ServerDirectory &server) {
    m_server = server;
    m_result->hide();
    readCurrent();
    if (m_currentDay && m_currentNight && *m_currentDay > 0 && *m_currentNight > 0) {
        m_day->setText(formatMinutes(PhaseMinutes / *m_currentDay));
        m_night->setText(formatMinutes(PhaseMinutes / (*m_currentDay * *m_currentNight)));
    }
    update();
}

void DayNightPage::readCurrent() {
    m_currentDay = m_server
                       ? DayNightCycle::currentValue(m_server->configPath(), "serverTimeAcceleration")
                       : std::nullopt;
    m_currentNight = m_server
                         ? DayNightCycle::currentValue(m_server->configPath(), "serverNightTimeAcceleration")
                         : std::nullopt;
    m_table->item(0, 1)->setText(formatValue(m_currentDay));
    m_table->item(1, 1)->setText(formatValue(m_currentNight));
}

void DayNightPage::update() {
    const QString day = m_day->text().trimmed();
    const QString night = m_night->text().trimmed();
    const QString hint = tr("e.g. 2h 30min or 90min");
    m_dayField->setHint(hint);
    m_nightField->setHint(hint);

    const auto cycle = day.isEmpty() || night.isEmpty()
                           ? std::expected<DayNightCycle, QString>(std::unexpected(QString()))
                           : DayNightCycle::fromDurations(day, night);
    if (!cycle) {
        if (!cycle.error().isEmpty()) {
            const bool dayInvalid = !DayNightCycle::fromDurations(day, day);
            (dayInvalid ? m_dayField : m_nightField)->setHint(cycle.error(), "error");
        }
        m_table->item(0, 2)->setText(QString());
        m_table->item(1, 2)->setText(QString());
        m_dayShare->clear();
        m_nightShare->clear();
        m_card->setFooterText(QString());
        m_split->setRange(0, 1);
        m_split->setValue(0);
        m_write->setEnabled(false);
        return;
    }

    const double dayMinutes = PhaseMinutes / cycle->timeAcceleration();
    const double nightMinutes = PhaseMinutes / (cycle->timeAcceleration() * cycle->nightTimeAcceleration());
    m_table->item(0, 2)->setText(QString::number(cycle->timeAcceleration()));
    m_table->item(1, 2)->setText(QString::number(cycle->nightTimeAcceleration()));
    m_dayShare->setText(tr("Day %1").arg(formatMinutes(dayMinutes)));
    m_nightShare->setText(tr("Night %1").arg(formatMinutes(nightMinutes)));
    m_card->setFooterText(tr("One full cycle lasts %1").arg(formatMinutes(dayMinutes + nightMinutes)));
    m_split->setRange(0, static_cast<int>(std::lround(dayMinutes + nightMinutes)));
    m_split->setValue(static_cast<int>(std::lround(dayMinutes)));

    const bool changed = !m_currentDay || !m_currentNight || QString::number(*m_currentDay) != QString::number(
                             cycle->timeAcceleration())
                         || QString::number(*m_currentNight) != QString::number(cycle->nightTimeAcceleration());
    m_write->setEnabled(m_server.has_value() && changed);
}

void DayNightPage::write() {
    if (!m_server) {
        return;
    }
    const auto cycle = DayNightCycle::fromDurations(m_day->text().trimmed(), m_night->text().trimmed());
    if (cycle) {
        AppSettings().backup(m_server->configPath());
    }
    const auto written = cycle ? cycle->writeTo(m_server->configPath()) : std::unexpected(cycle.error());
    m_result->setVariant(written ? "success" : "error");
    m_result->setMessage(written ? tr("Saved.") : tr("Not saved."),
                         written
                             ? tr("serverDZ.cfg was updated, the new cycle applies after a server restart.")
                             : written.error());
    m_result->show();
    readCurrent();
    update();
    if (written) {
        emit configChanged();
    }
}
