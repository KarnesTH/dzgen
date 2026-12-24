#include "toast.h"

#include "gui/icons.h"

#include <QHBoxLayout>
#include <QMainWindow>
#include <QPushButton>
#include <QStatusBar>

#include <chrono>

using namespace std::chrono_literals;

namespace {
    constexpr int ToastWidth = 360;
    constexpr int Margin = 16;
    constexpr int CloseSize = 26;
    constexpr auto Duration = 8s;
}

Toast::Toast(const QString &variant, const QString &title, const QString &text, QWidget *window)
    : Alert(variant, window), m_title(title), m_description(text) {
    setProperty("role", "toast");
    setVariant(variant);
    setMessage(title, text);
    auto *close = new QPushButton;
    close->setProperty("variant", "ghost");
    close->setProperty("scale", "sm");
    close->setFixedSize(CloseSize, CloseSize);
    close->setToolTip(tr("Close"));
    close->setAccessibleName(tr("Close"));
    close->ensurePolished();
    close->setIcon(Icons::get("x", close->palette().color(QPalette::ButtonText)));
    qobject_cast<QHBoxLayout *>(layout())->addWidget(close, 0, Qt::AlignTop);
    connect(close, &QPushButton::clicked, this, &Toast::deleteLater);

    m_timer.setSingleShot(true);
    m_timer.setInterval(Duration);
    connect(&m_timer, &QTimer::timeout, this, &Toast::deleteLater);
    if (variant == u"success" || variant == u"primary") {
        m_timer.start();
    }
    window->installEventFilter(this);
}

void Toast::notify(QWidget *widget, const QString &variant, const QString &title, const QString &text) {
    QWidget *window = widget->window();
    for (const Toast *toast: window->findChildren<Toast *>(Qt::FindDirectChildrenOnly)) {
        if (toast->isVisible() && toast->m_title == title && toast->m_description == text) {
            return;
        }
    }
    dismiss(widget);
    auto *toast = new Toast(variant, title, text, window);
    toast->show();
    toast->place();
    toast->raise();
}

void Toast::dismiss(QWidget *widget) {
    for (Toast *toast: widget->window()->findChildren<Toast *>(Qt::FindDirectChildrenOnly)) {
        toast->hide();
        toast->deleteLater();
    }
}

bool Toast::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::Resize) {
        place();
    }
    return Alert::eventFilter(watched, event);
}

void Toast::enterEvent(QEnterEvent *event) {
    m_timer.stop();
    Alert::enterEvent(event);
}

void Toast::leaveEvent(QEvent *event) {
    if (const QString variant = property("variant").toString(); variant == u"success" || variant == u"primary") {
        m_timer.start();
    }
    Alert::leaveEvent(event);
}

void Toast::place() {
    resize(ToastWidth, layout()->heightForWidth(ToastWidth));
    int bottom = Margin;
    if (const auto *window = qobject_cast<QMainWindow *>(parentWidget()); window && window->statusBar()->isVisible()) {
        bottom += window->statusBar()->height();
    }
    move(parentWidget()->width() - width() - Margin, parentWidget()->height() - height() - bottom);
}
