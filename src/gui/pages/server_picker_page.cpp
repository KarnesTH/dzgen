#include "server_picker_page.h"

#include "gui/icons.h"

#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

ServerPickerPage::ServerPickerPage(AppSettings &settings, QWidget *parent) : QWidget(parent), m_settings(settings) {
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 40, 40, 40);
    auto *column = new QWidget;
    column->setAttribute(Qt::WA_TranslucentBackground);
    column->setFixedWidth(460);
    auto *layout = new QVBoxLayout(column);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(32);

    auto *intro = new QVBoxLayout;
    intro->setSpacing(12);
    auto *logo = new QLabel;
    logo->setPixmap(QIcon(":/dzgen_logo.svg").pixmap(64, 64));
    auto *title = new QLabel("dzgen");
    title->setProperty("role", "title");
    auto *text = new QLabel(tr("Choose the folder of your DayZ server, the one with serverDZ.cfg."));
    text->setProperty("role", "muted");
    text->setAlignment(Qt::AlignHCenter);
    text->setWordWrap(true);
    auto *choose = new QPushButton(tr("Choose server folder"));
    choose->setProperty("variant", "primary");
    choose->ensurePolished();
    choose->setIcon(Icons::get("folder", choose->palette().color(QPalette::ButtonText)));
    intro->addWidget(logo, 0, Qt::AlignHCenter);
    intro->addWidget(title, 0, Qt::AlignHCenter);
    intro->addWidget(text);
    intro->addSpacing(8);
    intro->addWidget(choose, 0, Qt::AlignHCenter);

    m_error = new Alert("error");
    m_error->hide();

    m_recentBox = new QWidget;
    m_recentBox->setAttribute(Qt::WA_TranslucentBackground);
    auto *recentLayout = new QVBoxLayout(m_recentBox);
    recentLayout->setContentsMargins(0, 0, 0, 0);
    recentLayout->setSpacing(8);
    auto *recentTitle = new QLabel(tr("Recently used").toUpper());
    recentTitle->setProperty("role", "eyebrow");
    m_recent = new QListWidget;
    m_recent->setSelectionMode(QAbstractItemView::NoSelection);
    m_recent->setFocusPolicy(Qt::NoFocus);
    recentLayout->addWidget(recentTitle);
    recentLayout->addWidget(m_recent);

    layout->addLayout(intro);
    layout->addWidget(m_error);
    layout->addWidget(m_recentBox);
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
    connect(m_recent, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        open(item->data(Qt::UserRole).toString());
    });
    refresh();
}

void ServerPickerPage::refresh() {
    m_recent->clear();
    m_recent->ensurePolished();
    const QColor text = m_recent->palette().color(QPalette::Text);
    const QPixmap server = Icons::get("server", text).pixmap(16, 16);
    const QPixmap chevron = Icons::get("chevron-right", text).pixmap(14, 14);
    for (const QString &path: m_settings.recentServers()) {
        auto *row = new QWidget;
        row->setAttribute(Qt::WA_TranslucentBackground);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(12);
        auto *icon = new QLabel;
        icon->setPixmap(server);
        auto *labels = new QVBoxLayout;
        labels->setSpacing(3);
        auto *name = new QLabel(QDir(path).dirName());
        auto *location = new QLabel(path);
        location->setProperty("role", "field-hint");
        labels->addWidget(name);
        labels->addWidget(location);
        rowLayout->addWidget(icon);
        rowLayout->addLayout(labels, 1);
        if (const auto directory = ServerDirectory::open(path)) {
            auto *map = new QLabel(directory->mapName());
            map->setProperty("role", "badge");
            rowLayout->addWidget(map, 0, Qt::AlignVCenter);
        }
        auto *arrow = new QLabel;
        arrow->setPixmap(chevron);
        rowLayout->addWidget(arrow);

        for (QWidget *child: row->findChildren<QWidget *>()) {
            child->ensurePolished();
        }
        rowLayout->activate();
        auto *item = new QListWidgetItem(m_recent);
        item->setData(Qt::UserRole, path);
        item->setSizeHint(rowLayout->sizeHint() + QSize(0, 20));
        m_recent->setItemWidget(item, row);
    }
    int height = 2 * m_recent->frameWidth() + 8;
    for (int index = 0; index < m_recent->count(); ++index) {
        height += m_recent->item(index)->sizeHint().height();
    }
    m_recent->setFixedHeight(height);
    m_recentBox->setVisible(m_recent->count() > 0);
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
