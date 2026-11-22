#include "server_picker_page.h"

#include "gui/icons.h"
#include "gui/widgets/card.h"

#include <QDir>
#include <QFileDialog>
#include <QLabel>
#include <QPushButton>
#include <QSizePolicy>
#include <QVBoxLayout>

ServerPickerPage::ServerPickerPage(AppSettings &settings, QWidget *parent) : QWidget(parent), m_settings(settings) {
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(28, 24, 28, 24);
    auto *column = new QWidget;
    column->setFixedWidth(560);
    auto *layout = new QVBoxLayout(column);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);

    auto *empty = new QFrame;
    empty->setProperty("role", "empty");
    auto *emptyLayout = new QVBoxLayout(empty);
    emptyLayout->setSpacing(10);
    auto *icon = new QLabel;
    icon->setProperty("role", "empty-icon");
    icon->ensurePolished();
    icon->setPixmap(Icons::get("server", icon->palette().color(QPalette::WindowText)).pixmap(22, 22));
    auto *title = new QLabel(tr("No server selected"));
    title->setProperty("role", "empty-title");
    auto *text = new QLabel(tr(
        "Choose the folder of your DayZ server, the folder with serverDZ.cfg. dzgen remembers the servers you used last."));
    text->setProperty("role", "empty-text");
    text->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    auto *choose = new QPushButton(tr("Choose folder"));
    choose->setProperty("variant", "primary");
    choose->ensurePolished();
    choose->setIcon(Icons::get("folder", choose->palette().color(QPalette::ButtonText)));
    emptyLayout->addWidget(icon, 0, Qt::AlignHCenter);
    emptyLayout->addSpacing(6);
    emptyLayout->addWidget(title);
    emptyLayout->addWidget(text);
    emptyLayout->addWidget(choose, 0, Qt::AlignHCenter);

    auto *recentCard = new Card(tr("Recently used"));
    m_recent = new QListWidget;
    recentCard->body()->addWidget(m_recent);

    m_error = new Alert("error");
    m_error->hide();

    layout->addWidget(empty);
    layout->addWidget(recentCard);
    layout->addWidget(m_error);
    outer->addStretch(1);
    outer->addWidget(column, 0, Qt::AlignHCenter);
    outer->addStretch(1);

    connect(choose, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getExistingDirectory(this, tr("Choose the DayZ server folder"),
                                                               m_settings.defaultServer());
        if (!path.isEmpty()) {
            open(path);
        }
    });
    connect(m_recent, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
        open(item->data(Qt::UserRole).toString());
    });
    refresh();
}

void ServerPickerPage::refresh() {
    m_recent->clear();
    m_recent->ensurePolished();
    const QIcon icon = Icons::get("server", m_recent->palette().color(QPalette::Text));
    for (const QString &path: m_settings.recentServers()) {
        auto *item = new QListWidgetItem(icon, QDir(path).dirName() + "\n" + path, m_recent);
        item->setData(Qt::UserRole, path);
    }
    const int rows = m_recent->count();
    m_recent->setFixedHeight(rows > 0 ? rows * m_recent->sizeHintForRow(0) + 2 * m_recent->frameWidth() + 8 : 0);
    m_recent->parentWidget()->setVisible(rows > 0);
}

void ServerPickerPage::open(const QString &path) {
    const auto server = ServerDirectory::open(path);
    if (!server) {
        m_error->setMessage(tr("No DayZ server folder."), server.error());
        m_error->show();
        return;
    }
    m_error->hide();
    m_settings.addRecentServer(path);
    refresh();
    emit serverOpened(*server);
}
