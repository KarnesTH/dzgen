#pragma once

#include "core/server_directory.h"
#include "gui/widgets/alert.h"
#include "gui/widgets/card.h"
#include "gui/widgets/field.h"

#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>

#include <optional>

class DayNightPage : public QWidget {
    Q_OBJECT

public:
    explicit DayNightPage(QWidget *parent = nullptr);

    /// Reads the current accelerations from serverDZ.cfg and fills both durations from them.
    void setServer(const ServerDirectory &server);

signals:
    /// Emitted after serverDZ.cfg was written.
    void configChanged();

private:
    /// Calculates the accelerations from both durations, shows them as new values with the day/night split or shows
    /// the validation error as hint of the field it belongs to.
    void update();

    /// Writes both accelerations to serverDZ.cfg and reloads the current values.
    void write();

    /// Reads serverTimeAcceleration and serverNightTimeAcceleration into the current column.
    void readCurrent();

    std::optional<ServerDirectory> m_server;
    std::optional<double> m_currentDay;
    std::optional<double> m_currentNight;
    QLineEdit *m_day;
    QLineEdit *m_night;
    Field *m_dayField;
    Field *m_nightField;
    QLabel *m_dayShare;
    QLabel *m_nightShare;
    QProgressBar *m_split;
    Card *m_card;
    QPushButton *m_write;
    QTableWidget *m_table;
    Alert *m_result;
};
