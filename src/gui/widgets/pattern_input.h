#pragma once

#include <QHBoxLayout>
#include <QIcon>
#include <QLineEdit>
#include <QStringList>
#include <QWidget>

class PatternInput : public QWidget {
    Q_OBJECT

public:
    /// Stacks a line edit and a row of removable chips (role chip); Enter adds the entered pattern as a chip.
    explicit PatternInput(const QString &placeholder, QWidget *parent = nullptr);

    /// Returns the patterns of all chips.
    QStringList patterns() const;

    /// Removes all chips and clears the line edit.
    void clear();

signals:
    /// Emitted after a chip was added or removed.
    void changed();

private:
    /// Adds the text of the line edit as chip unless it is empty or already present, then clears the line edit.
    void addPattern();

    QLineEdit *m_edit;
    QHBoxLayout *m_chips;
    QStringList m_patterns;
    QIcon m_remove;
};
