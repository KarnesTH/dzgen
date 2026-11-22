#pragma once

#include "gui/app_settings.h"
#include "gui/widgets/alert.h"
#include "gui/widgets/toggle.h"

#include <QComboBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QWidget>

class SettingsPage : public QWidget {
    Q_OBJECT

public:
    /// Shows language, default server folder, the trader replace default and backups, each saved on change.
    explicit SettingsPage(QWidget *parent = nullptr);

private:
    /// Appends a row with the label and the description on the left and the control right, 320 px wide, with a
    /// divider above every row but the first.
    void addRow(QGridLayout *grid, const QString &label, const QString &description, QWidget *control);

    AppSettings m_settings;
    Alert *m_restart;
    QComboBox *m_language;
    QLineEdit *m_defaultServer;
    Toggle *m_overwrite;
    Toggle *m_backups;
};
