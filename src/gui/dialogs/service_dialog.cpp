#include "service_dialog.h"

#include "core/service_installer.h"
#include "gui/icons.h"

#include <QApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QRegularExpression>
#include <QScrollArea>
#include <QVBoxLayout>

ServiceDialog::ServiceDialog(const LaunchScript &script, QWidget *parent) : QDialog(parent), m_script(script) {
    setWindowTitle(tr("Install systemd service"));
    setFixedWidth(620);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto *title = new QLabel(tr("Install systemd service"));
    title->setProperty("role", "title");
    layout->addWidget(title);

    m_name = new QLineEdit(LaunchScript::DefaultUnitName);
    m_name->setProperty("role", "mono");
    m_user = new QLineEdit(ServiceInstaller::serviceUser().value_or(QString()));
    m_user->setProperty("role", "mono");
    m_nameField = new Field(tr("Service name"), m_name);
    m_userField = new Field(tr("Runs as"), m_user, tr("Never as root"));
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(12);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    grid->addWidget(m_nameField, 0, 0, Qt::AlignTop);
    grid->addWidget(m_userField, 0, 1, Qt::AlignTop);
    layout->addLayout(grid);

    m_unit = new CodeBlock(QString());
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMaximumHeight(220);
    scroll->setWidget(m_unit);
    scroll->viewport()->setAttribute(Qt::WA_TranslucentBackground);
    layout->addWidget(scroll);

    m_start = new QCheckBox(tr("Enable and start afterwards"));
    m_start->setChecked(true);
    layout->addWidget(m_start);

    auto *notice = new Alert("primary");
    notice->setIcon("lock");
    notice->setMessage(tr("Password required."), tr("To install, the system asks for your password."));
    layout->addWidget(notice);
    m_error = new Alert("error");
    m_error->hide();
    layout->addWidget(m_error);

    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setProperty("variant", "ghost");
    m_install = new QPushButton(tr("Install"));
    m_install->setProperty("variant", "primary");
    m_install->ensurePolished();
    m_install->setIcon(Icons::get("check", m_install->palette().color(QPalette::ButtonText)));
    m_install->setDefault(true);
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(m_install);
    layout->addLayout(buttons);

    connect(m_name, &QLineEdit::textChanged, this, &ServiceDialog::update);
    connect(m_user, &QLineEdit::textChanged, this, &ServiceDialog::update);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_install, &QPushButton::clicked, this, &ServiceDialog::install);
    update();
}

QString ServiceDialog::unitName() const {
    return m_name->text().trimmed();
}

bool ServiceDialog::started() const {
    return m_start->isChecked();
}

void ServiceDialog::update() {
    const QString name = unitName();
    const QString user = m_user->text().trimmed();
    const bool validName = ServiceInstaller::validUnitName(name);
    const bool validUser = !user.isEmpty() && user != "root" && !user.contains(QRegularExpression("\\s"));

    if (!validName) {
        m_nameField->setHint(tr("Only letters, digits, _ . @ and -"), "error");
    } else {
        const ServiceInstaller installer(name);
        m_nameField->setHint(installer.exists()
                                 ? tr("%1 exists and is replaced").arg(installer.unitPath())
                                 : installer.unitPath());
    }
    m_userField->setHint(tr("Never as root"), validUser ? QString() : "error");

    m_unit->setTitle(LaunchScript::fileName(LaunchFormat::Service, validName ? name : LaunchScript::DefaultUnitName));
    m_unit->setText(m_script.content(LaunchFormat::Service, user).trimmed());
    m_install->setEnabled(validName && validUser);
}

void ServiceDialog::install() {
    m_error->hide();
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const auto installed = ServiceInstaller(unitName()).installGraphically(
        m_script.content(LaunchFormat::Service, m_user->text().trimmed()),
        started());
    QApplication::restoreOverrideCursor();
    if (!installed) {
        m_error->setMessage(tr("Not installed."), installed.error());
        m_error->show();
        return;
    }
    accept();
}
