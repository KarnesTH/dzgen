#include "settings_page.h"

#include "gui/widgets/card.h"
#include "gui/widgets/divider.h"
#include "gui/widgets/page_header.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QStyle>
#include <QStyleOptionButton>
#include <QVBoxLayout>

SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(20);
    layout->addWidget(new PageHeader(tr("Settings"), tr("Apply to all servers, changes are saved right away.")));

    m_restart = new Alert("primary");
    m_restart->setMessage(tr("Restart required."), tr("The language changes on the next start."));
    m_restart->hide();
    layout->addWidget(m_restart);

    auto *card = new Card;
    auto *grid = new QGridLayout;
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(24);
    grid->setVerticalSpacing(0);
    grid->setColumnStretch(0, 1);
    grid->setColumnMinimumWidth(1, 320);

    m_language = new QComboBox;
    const QString system = QLocale::system().language() == QLocale::German ? "Deutsch" : "English";
    m_language->addItem(tr("System (%1)").arg(system), "system");
    m_language->addItem("Deutsch", "de");
    m_language->addItem("English", "en");
    m_language->setCurrentIndex(qMax(0, m_language->findData(m_settings.language())));
    addRow(grid, tr("Language"), tr("System language, English as fallback"), m_language);

    m_defaultServer = new QLineEdit(m_settings.defaultServer());
    m_defaultServer->setProperty("role", "mono");
    addRow(grid, tr("Default server folder"), tr("Opened on start"), m_defaultServer);

    m_overwrite = new QCheckBox;
    m_overwrite->setProperty("role", "toggle");
    m_overwrite->setChecked(m_settings.overwriteByDefault());
    addRow(grid, tr("Trader: preset replace"), tr("Replace existing categories by default"), m_overwrite);

    m_backups = new QCheckBox;
    m_backups->setProperty("role", "toggle");
    m_backups->setChecked(m_settings.backups());
    addRow(grid, tr("Create backups"), tr(".bak before every write"), m_backups);

    card->body()->addLayout(grid);
    layout->addWidget(card);
    layout->addStretch(1);

    connect(m_language, &QComboBox::activated, this, [this] {
        m_settings.setLanguage(m_language->currentData().toString());
        m_restart->show();
    });
    connect(m_defaultServer, &QLineEdit::editingFinished, this, [this] {
        m_settings.setDefaultServer(m_defaultServer->text().trimmed());
    });
    connect(m_overwrite, &QCheckBox::toggled, this,
            [this](bool checked) { m_settings.setOverwriteByDefault(checked); });
    connect(m_backups, &QCheckBox::toggled, this, [this](bool checked) { m_settings.setBackups(checked); });
}

void SettingsPage::addRow(QGridLayout *grid, const QString &label, const QString &description, QWidget *control) {
    int row = grid->rowCount();
    if (row > 0 && grid->itemAtPosition(row - 1, 0)) {
        grid->addWidget(new Divider, row, 0, 1, 2);
        ++row;
    }
    auto *text = new QWidget;
    text->setAttribute(Qt::WA_TranslucentBackground);
    auto *textLayout = new QVBoxLayout(text);
    textLayout->setContentsMargins(0, 14, 0, 14);
    textLayout->setSpacing(3);
    auto *title = new QLabel(label);
    auto *hint = new QLabel(description);
    hint->setProperty("role", "faint");
    textLayout->addWidget(title);
    textLayout->addWidget(hint);
    grid->addWidget(text, row, 0);
    auto *box = new QWidget;
    box->setAttribute(Qt::WA_TranslucentBackground);
    box->setFixedWidth(320);
    auto *boxLayout = new QHBoxLayout(box);
    boxLayout->setContentsMargins(0, 0, 0, 0);
    if (auto *toggle = qobject_cast<QCheckBox *>(control)) {
        toggle->ensurePolished();
        QStyleOptionButton option;
        option.initFrom(toggle);
        toggle->setFixedWidth(toggle->style()->subElementRect(QStyle::SE_CheckBoxIndicator, &option, toggle).width());
        boxLayout->addStretch(1);
        boxLayout->addWidget(toggle);
    } else {
        boxLayout->addWidget(control, 1);
    }
    grid->addWidget(box, row, 1);
}
