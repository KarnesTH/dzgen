#pragma once

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QString>
#include <QVBoxLayout>

class Card : public QFrame {
    Q_OBJECT

public:
    /// Creates a frame with role card, an uppercase eyebrow title above the body layout and a hidden footer below it.
    explicit Card(const QString &title = {}, QWidget *parent = nullptr);

    QVBoxLayout *body() const;

    /// Replaces the eyebrow text.
    void setTitle(const QString &title);

    /// Appends a widget to the right of the title.
    void addHeaderWidget(QWidget *widget);

    /// Removes the body padding so a widget can reach the card edges.
    void setBodyFlush();

    /// Shows the footer and replaces its muted text on the left.
    void setFooterText(const QString &text);

    /// Shows the footer and appends the widget behind the text on its left side.
    void addFooterInfo(QWidget *widget);

    /// Shows the footer and appends the widget to its right side.
    void addFooterWidget(QWidget *widget);

private:
    QWidget *m_content;
    QLabel *m_title;
    QHBoxLayout *m_header;
    QVBoxLayout *m_body;
    QFrame *m_footer;
    QLabel *m_footerText;
    QHBoxLayout *m_footerInfo;
    QHBoxLayout *m_footerWidgets;
};
