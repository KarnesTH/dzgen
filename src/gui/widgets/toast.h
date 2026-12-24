#pragma once

#include "gui/widgets/alert.h"

#include <QEnterEvent>
#include <QTimer>

class Toast : public Alert {
    Q_OBJECT

public:
    /// Shows the message in the lower right corner of the window of the widget and replaces the previous one. Success
    /// and primary messages close after a few seconds, paused while the mouse is over them, all others stay.
    static void notify(QWidget *widget, const QString &variant, const QString &title, const QString &text);

    /// Closes the message in the window of the widget.
    static void dismiss(QWidget *widget);

protected:
    /// Follows the size of the window.
    bool eventFilter(QObject *watched, QEvent *event) override;

    void enterEvent(QEnterEvent *event) override;

    void leaveEvent(QEvent *event) override;

private:
    Toast(const QString &variant, const QString &title, const QString &text, QWidget *window);

    /// Fits the height to the text and moves the toast above the status bar.
    void place();

    QString m_title;
    QString m_description;
    QTimer m_timer;
};
