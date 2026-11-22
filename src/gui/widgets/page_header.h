#pragma once

#include <QHBoxLayout>
#include <QString>
#include <QWidget>

class PageHeader : public QWidget {
    Q_OBJECT

public:
    /// Shows the title (role title) and the description (role muted) on the left and the actions on the right.
    PageHeader(const QString &title, const QString &description, QWidget *parent = nullptr);

    /// Appends a widget to the actions on the right.
    void addAction(QWidget *action);

private:
    QHBoxLayout *m_actions;
};
