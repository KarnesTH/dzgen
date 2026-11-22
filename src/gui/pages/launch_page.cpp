#include "launch_page.h"

#include "core/service_installer.h"
#include "gui/app_settings.h"
#include "gui/dialogs/service_dialog.h"
#include "gui/icons.h"
#include "gui/widgets/page_header.h"

#include <QDir>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIntValidator>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {
    /// Wraps the widget in a transparent cell widget, left aligned and vertically centered; the item padding of the
    /// table places it.
    QWidget *cell(QWidget *content) {
        auto *cell = new QWidget;
        cell->setAttribute(Qt::WA_TranslucentBackground);
        auto *layout = new QHBoxLayout(cell);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(content, 0, Qt::AlignLeft | Qt::AlignVCenter);
        layout->addStretch(1);
        return cell;
    }

    QPushButton *saveButton(const QString &fileName) {
        auto *button = new QPushButton(LaunchPage::tr("Save %1").arg(fileName));
        button->setProperty("scale", "sm");
        button->ensurePolished();
        button->setIcon(Icons::get("device-floppy", button->palette().color(QPalette::ButtonText)));
        return button;
    }

    /// Returns the number of the field, no value for an empty field, or sets `valid` to false outside of the range.
    std::optional<int> number(const QLineEdit *edit, int minimum, int maximum, bool &valid) {
        const QString text = edit->text().trimmed();
        if (text.isEmpty()) {
            return std::nullopt;
        }
        bool ok = false;
        const int value = text.toInt(&ok);
        if (!ok || value < minimum || value > maximum) {
            valid = false;
            return std::nullopt;
        }
        return value;
    }
}

LaunchPage::LaunchPage(QWidget *parent) : QWidget(parent) {
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *content = new QWidget;
    content->setAttribute(Qt::WA_TranslucentBackground);
    scroll->setWidget(content);
    scroll->viewport()->setAttribute(Qt::WA_TranslucentBackground);
    outer->addWidget(scroll);

    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(20);
    auto *header = new PageHeader(tr("Launch parameters"),
                                  tr("The complete launch line from the installed mods. Frameworks load first."));
    auto *reloadButton = new QPushButton(tr("Reload"));
    reloadButton->setProperty("variant", "ghost");
    reloadButton->setProperty("scale", "sm");
    reloadButton->ensurePolished();
    reloadButton->setIcon(Icons::get("refresh", reloadButton->palette().color(QPalette::ButtonText)));
    header->addAction(reloadButton);
    layout->addWidget(header);

    m_result = new Alert("success");
    m_result->hide();
    layout->addWidget(m_result);

    auto *modsCard = new Card(tr("Mods"));
    auto *all = new QPushButton(tr("All"));
    all->setProperty("variant", "ghost");
    all->setProperty("scale", "sm");
    modsCard->addHeaderWidget(all);
    m_table = new ReorderTable(0, 6);
    m_table->setProperty("hover", "none");
    m_table->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_table->setHorizontalHeaderLabels({QString(), QString(), tr("Pos"), tr("Name"), tr("Folder"), tr("Loaded as")});
    m_table->horizontalHeaderItem(2)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    for (int column = 3; column < 6; ++column) {
        m_table->horizontalHeaderItem(column)->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    }
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    m_table->setColumnWidth(0, 36);
    m_table->setColumnWidth(1, 36);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(40);
    m_table->setShowGrid(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setIconSize(QSize(14, 14));
    m_table->setToolTip(tr("Drag a row to change the load order"));
    modsCard->body()->addWidget(m_table);
    layout->addWidget(modsCard);

    m_commandCard = new Card(tr("Launch line"));
    m_port = new QLineEdit(QString::number(LaunchParameters::DefaultPort));
    m_cpu = new QLineEdit;
    m_cpu->setPlaceholderText(tr("empty"));
    m_fps = new QLineEdit;
    m_fps->setPlaceholderText(tr("max. 200"));
    for (QLineEdit *edit: {m_port, m_cpu, m_fps}) {
        edit->setProperty("role", "mono");
    }
    m_portField = new Field(tr("Port"), m_port);
    m_cpuField = new Field(tr("CPU cores"), m_cpu);
    m_fpsField = new Field(tr("FPS limit"), m_fps);
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(16);
    grid->addWidget(m_portField, 0, 0, Qt::AlignTop);
    grid->addWidget(m_cpuField, 0, 1, Qt::AlignTop);
    grid->addWidget(m_fpsField, 0, 2, Qt::AlignTop);
    for (int column = 0; column < 3; ++column) {
        grid->setColumnStretch(column, 1);
    }
    m_commandCard->body()->addLayout(grid);
    m_command = new CodeBlock(tr("Launch line"));
    m_commandCard->body()->addWidget(m_command);

    m_shell = saveButton(LaunchScript::fileName(LaunchFormat::Shell));
    m_batch = saveButton(LaunchScript::fileName(LaunchFormat::Batch));
    m_powerShell = saveButton(LaunchScript::fileName(LaunchFormat::PowerShell));
    m_service = new QPushButton(tr("Install systemd service"));
    m_service->setProperty("variant", "primary");
    m_service->setProperty("scale", "sm");
    m_service->ensurePolished();
    m_service->setIcon(Icons::get("check", m_service->palette().color(QPalette::ButtonText)));
    for (QPushButton *button: {m_shell, m_batch, m_powerShell, m_service}) {
        m_commandCard->addFooterWidget(button);
    }
    layout->addWidget(m_commandCard);
    layout->addStretch(1);

    m_table->ensurePolished();
    m_grip = Icons::get("grip-vertical", Icons::themeColor("count"));

    connect(reloadButton, &QPushButton::clicked, this, &LaunchPage::reload);
    connect(all, &QPushButton::clicked, this, [this] {
        m_enabled.fill(true);
        fillMods();
        updateCommand();
    });
    connect(m_table, &ReorderTable::rowMoved, this, [this](int from, int to) {
        m_mods.move(from, to);
        m_enabled.move(from, to);
        fillMods();
        m_table->selectRow(to);
        updateCommand();
    });
    connect(m_table, &QTableWidget::itemChanged, this, [this](QTableWidgetItem *item) {
        if (item->column() == 1 && item->row() < m_enabled.size()) {
            m_enabled[item->row()] = item->checkState() == Qt::Checked;
            updateCommand();
        }
    });
    for (QLineEdit *edit: {m_port, m_cpu, m_fps}) {
        connect(edit, &QLineEdit::textChanged, this, &LaunchPage::updateCommand);
    }
    connect(m_shell, &QPushButton::clicked, this, [this] { saveScript(LaunchFormat::Shell); });
    connect(m_batch, &QPushButton::clicked, this, [this] { saveScript(LaunchFormat::Batch); });
    connect(m_powerShell, &QPushButton::clicked, this, [this] { saveScript(LaunchFormat::PowerShell); });
    connect(m_service, &QPushButton::clicked, this, &LaunchPage::installService);
}

void LaunchPage::setServer(const ServerDirectory &server) {
    m_server = server;
    m_result->hide();
    const bool windows = server.windowsServer();
    m_options.platform = windows ? Platform::Windows : Platform::Linux;
    m_commandCard->setFooterText(windows
                                     ? tr("Windows, detected by DayZServer_x64.exe")
                                     : tr("Linux, detected by DayZServer"));
    m_shell->setVisible(!windows);
    m_service->setVisible(!windows && LaunchParameters::currentPlatform() == Platform::Linux);
    m_batch->setVisible(windows);
    m_powerShell->setVisible(windows);
    reload();
}

void LaunchPage::reload() {
    if (!m_server) {
        return;
    }
    const auto mods = InstalledMod::scan(m_server->rootPath());
    m_mods = LaunchParameters::order(mods ? *mods : QList<InstalledMod>(), {});
    m_enabled = QList<bool>(m_mods.size(), true);
    if (!mods) {
        m_result->setVariant("error");
        m_result->setMessage(tr("No mods read."), mods.error());
        m_result->show();
    }
    fillMods();
    updateCommand();
}

void LaunchPage::fillMods() {
    QSignalBlocker blocker(m_table);
    QList<int> widths{
        m_table->horizontalHeader()->sectionSizeHint(4),
        m_table->horizontalHeader()->sectionSizeHint(5)
    };
    m_table->clearContents();
    m_table->setRowCount(static_cast<int>(m_mods.size()));
    for (int row = 0; row < m_mods.size(); ++row) {
        const InstalledMod &mod = m_mods.at(row);
        auto *grip = new QTableWidgetItem(m_grip, QString());
        grip->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);
        m_table->setItem(row, 0, grip);
        auto *check = new QTableWidgetItem;
        check->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled | Qt::ItemIsUserCheckable);
        check->setCheckState(m_enabled.at(row) ? Qt::Checked : Qt::Unchecked);
        check->setToolTip(tr("Load %1").arg(mod.name()));
        m_table->setItem(row, 1, check);
        auto *position = new QTableWidgetItem(QString::number(row + 1));
        position->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);
        position->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(row, 2, position);
        auto *name = new QTableWidgetItem(mod.name());
        name->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);
        m_table->setItem(row, 3, name);
        for (int column = 4; column < 6; ++column) {
            auto *empty = new QTableWidgetItem;
            empty->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);
            m_table->setItem(row, column, empty);
        }
        auto *folder = new QLabel(mod.folder());
        folder->setProperty("role", "mono");
        m_table->setCellWidget(row, 4, cell(folder));
        auto *type = new QLabel(LaunchParameters::isServerMod(mod, m_options) ? "serverMod" : "mod");
        type->setProperty("role", "badge");
        type->setProperty("scale", "sm");
        m_table->setCellWidget(row, 5, cell(type));
        folder->ensurePolished();
        type->ensurePolished();
        widths[0] = qMax(widths[0], folder->sizeHint().width() + 24);
        widths[1] = qMax(widths[1], type->sizeHint().width() + 24);
    }
    m_table->setColumnWidth(4, widths[0]);
    m_table->setColumnWidth(5, widths[1]);
    const int frame = 2 * m_table->frameWidth();
    const int rows = qMax(1, static_cast<int>(m_mods.size()));
    m_table->setFixedHeight(m_table->horizontalHeader()->sizeHint().height()
                            + rows * m_table->verticalHeader()->defaultSectionSize() + frame);
}

void LaunchPage::updateCommand() {
    if (!m_server) {
        return;
    }
    bool portValid = true;
    bool cpuValid = true;
    bool fpsValid = true;
    const auto port = number(m_port, 1, 65535, portValid);
    m_options.port = port.value_or(LaunchParameters::DefaultPort);
    m_options.cpuCount = number(m_cpu, 1, 256, cpuValid);
    m_options.limitFps = number(m_fps, 1, 200, fpsValid);
    m_portField->setHint(portValid ? QString() : tr("1 to 65535"), portValid ? QString() : "error");
    m_cpuField->setHint(cpuValid ? QString() : tr("A number from 1"), cpuValid ? QString() : "error");
    m_fpsField->setHint(fpsValid ? QString() : tr("1 to 200"), fpsValid ? QString() : "error");

    const QStringList arguments = LaunchParameters::arguments(*m_server, enabledMods(), m_options);
    m_command->setText(LaunchParameters::commandLine(arguments, m_options.platform));
    const bool valid = portValid && cpuValid && fpsValid;
    for (QPushButton *button: {m_shell, m_batch, m_powerShell, m_service}) {
        button->setEnabled(valid);
    }
}

QList<InstalledMod> LaunchPage::enabledMods() const {
    QList<InstalledMod> mods;
    for (int row = 0; row < m_mods.size(); ++row) {
        if (m_enabled.at(row)) {
            mods.append(m_mods.at(row));
        }
    }
    return mods;
}

void LaunchPage::saveScript(LaunchFormat format) {
    if (!m_server) {
        return;
    }
    const LaunchScript script(*m_server, LaunchParameters::arguments(*m_server, enabledMods(), m_options));
    const QString path = QDir(m_server->rootPath()).filePath(LaunchScript::fileName(format));
    AppSettings().backup(path);
    const auto written = script.write(format, true);
    if (!written) {
        m_result->setVariant("error");
        m_result->setMessage(tr("Not saved."), written.error());
    } else {
        m_result->setVariant("success");
        m_result->setMessage(tr("%1 saved.").arg(LaunchScript::fileName(format)), *written);
        emit launchChanged();
    }
    m_result->show();
}

void LaunchPage::installService() {
    if (!m_server) {
        return;
    }
    const LaunchScript script(*m_server, LaunchParameters::arguments(*m_server, enabledMods(), m_options));
    ServiceDialog dialog(script, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    const QString unit = LaunchScript::fileName(LaunchFormat::Service, dialog.unitName());
    m_result->setVariant("success");
    m_result->setMessage(tr("Service installed."), dialog.started()
                                                       ? tr("%1 is enabled and running.").arg(unit)
                                                       : tr("Start it with systemctl start %1.").arg(unit));
    m_result->show();
    emit launchChanged();
}
