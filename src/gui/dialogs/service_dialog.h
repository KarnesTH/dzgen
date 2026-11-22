#pragma once

#include "core/launch_script.h"
#include "gui/widgets/alert.h"
#include "gui/widgets/code_block.h"
#include "gui/widgets/field.h"

#include <QCheckBox>
#include <QDialog>
#include <QLineEdit>
#include <QPushButton>

class ServiceDialog : public QDialog {
    Q_OBJECT

public:
    /// Shows service name and user with the resulting unit file, the start option and the password notice.
    ServiceDialog(const LaunchScript &script, QWidget *parent = nullptr);

    QString unitName() const;

    /// True when the service should be enabled and started after installing.
    bool started() const;

private:
    /// Validates name and user, shows the unit path and the unit file and enables installing.
    void update();

    /// Installs the unit with pkexec and closes the dialog, or shows the error.
    void install();

    LaunchScript m_script;
    QLineEdit *m_name;
    QLineEdit *m_user;
    Field *m_nameField;
    Field *m_userField;
    CodeBlock *m_unit;
    QCheckBox *m_start;
    Alert *m_error;
    QPushButton *m_install;
};
