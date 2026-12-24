#pragma once

#include "core/economy_core.h"
#include "core/server_directory.h"
#include "gui/widgets/field.h"
#include "gui/widgets/join.h"

#include <QCheckBox>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QPushButton>
#include <QSet>
#include <QShowEvent>
#include <QTableWidget>
#include <QWidget>

#include <optional>

class EconomyPage : public QWidget {
    Q_OBJECT

public:
    explicit EconomyPage(QWidget *parent = nullptr);

    /// Selects all types sources of the server and its current factor.
    void setServer(const ServerDirectory &server);

signals:
    /// Emitted after types and prices were written.
    void economyChanged();

protected:
    /// Reads the server again, so changes by other tools are included.
    void showEvent(QShowEvent *event) override;

private:
    /// Reads the types sources, their factors and whether values changed since the last run.
    void reload();

    /// Fills the source table with check state, prefix and number of types.
    void fillSources();

    /// Highlights the segment of the factor and refreshes factor column, scope, badge and button.
    void update();

    /// Reads the factor from the own factor field, or shows an error for an invalid one.
    void readFactor();

    /// Marks the own factor field and shows the allowed range below it, or removes both.
    void showFactorError(bool visible);

    /// Opens or closes the source table and turns the chevron.
    void setSelectionVisible(bool visible);

    /// Scales the selected sources and shows the result as toast.
    void write();

    QList<SourceSummary> selected() const;

    std::optional<ServerDirectory> m_server;
    QList<SourceSummary> m_sources;
    QHash<QString, double> m_current;
    QSet<QString> m_unselected;
    std::optional<double> m_factor;
    bool m_outdated = false;

    QLabel *m_active;
    Join *m_factors;
    QLineEdit *m_own;
    Field *m_ownField;
    QLabel *m_scope;
    QLabel *m_types;
    QPushButton *m_adjust;
    QWidget *m_selection;
    QTableWidget *m_table;
    QCheckBox *m_all;
    QPushButton *m_write;
};
