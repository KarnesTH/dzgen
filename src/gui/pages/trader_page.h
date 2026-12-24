#pragma once

#include "core/server_directory.h"
#include "core/trader_config.h"
#include "core/trader_plan.h"
#include "core/trader_plus_config.h"
#include "gui/widgets/card.h"
#include "gui/widgets/field.h"
#include "gui/widgets/join.h"
#include "gui/widgets/pattern_input.h"
#include "gui/widgets/toggle.h"

#include <QComboBox>
#include <QIcon>
#include <QLabel>
#include <QList>
#include <QListWidget>
#include <QPushButton>
#include <QShowEvent>
#include <QStringList>
#include <QTableWidget>
#include <QWidget>

#include <optional>

class TraderPage : public QWidget {
    Q_OBJECT

public:
    explicit TraderPage(QWidget *parent = nullptr);

    /// Enables the trade systems found on the server, selects the first one and lists the types sources.
    void setServer(const ServerDirectory &server);

protected:
    /// Shows again what blocks writing.
    void showEvent(QShowEvent *event) override;

private:
    /// Highlights the button of the trade system, shows the trader choices only for Trader and TraderPlus and
    /// rebuilds the preview.
    void selectTarget(TradeTarget target);

    /// Loads the trader config of the target, creates the plan from the current settings, assigns the trader of every
    /// template category and marks categories that already exist.
    void rebuild();

    /// Lists the categories with their item count and selects the previously shown one.
    void fillCategories();

    /// Shows name, item count, trader and the items of the category with editable buy price.
    void showCategory(int row);

    /// Takes the buy price of the item, rounds it and sets the sell price to 60 % of it.
    void changePrice(int row, QLineEdit *edit);

    /// Returns the manual, the detected or the fallback trader of the category.
    std::optional<qsizetype> traderOf(int row) const;

    /// Updates the footer counts, enables writing and shows what blocks it.
    void updateState();

    /// Shows what blocks writing as toast while the page is visible, or closes the toast.
    void showState(int existing, int unassigned);

    /// Writes all categories with the writer of the target and shows the result.
    void write();

    /// Returns the folder the target writes into.
    QString targetPath() const;

    /// Returns the name used as file or category name of the target.
    QString nameOf(const PlannedCategory &planned) const;

    std::optional<ServerDirectory> m_server;
    TradeTarget m_target = TradeTarget::Expansion;
    QString m_prefix;
    QList<PlannedCategory> m_categories;
    qsizetype m_excluded = 0;
    QList<std::optional<qsizetype> > m_detected;
    QList<std::optional<qsizetype> > m_manual;
    QList<bool> m_existing;
    QStringList m_traders;
    std::optional<TraderConfig> m_traderConfig;
    std::optional<TraderPlusConfig> m_traderPlusConfig;
    QString m_error;
    bool m_written = false;
    bool m_backups = true;
    int m_current = -1;

    Join *m_targets;
    QComboBox *m_source;
    QComboBox *m_fallback;
    Field *m_fallbackField;
    PatternInput *m_exclude;
    PatternInput *m_include;
    Toggle *m_overwrite;
    QListWidget *m_categoryList;
    QLabel *m_categoryName;
    QLabel *m_categoryCount;
    QComboBox *m_trader;
    QTableWidget *m_items;
    QLabel *m_categoriesInfo;
    QLabel *m_entriesInfo;
    QLabel *m_estimatedInfo;
    QLabel *m_excludedInfo;
    QPushButton *m_openFolder;
    QPushButton *m_write;
    QIcon m_estimated;
};
