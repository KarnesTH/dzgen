#include "alert.h"

#include "gui/icons.h"

#include <QHBoxLayout>
#include <QStyle>

Alert::Alert(const QString &variant, QWidget *parent) : QFrame(parent) {
    setProperty("role", "alert");
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(12);
    m_icon = new QLabel;
    m_icon->setAlignment(Qt::AlignTop);
    m_text = new QLabel;
    m_text->setWordWrap(true);
    m_text->setTextFormat(Qt::RichText);
    layout->addWidget(m_icon);
    layout->addWidget(m_text, 1);
    setVariant(variant);
}

void Alert::setMessage(const QString &title, const QString &text) {
    m_text->setText(QString("<b>%1</b><br>%2").arg(title.toHtmlEscaped(), text.toHtmlEscaped()));
}

void Alert::setVariant(const QString &variant) {
    setProperty("variant", variant);
    style()->unpolish(this);
    style()->polish(this);
    ensurePolished();
    const QString name = variant == u"success"
                             ? "check"
                             : (variant == u"warning" || variant == u"error")
                                   ? "alert-triangle"
                                   : "info-circle";
    setIcon(name);
}

void Alert::setIcon(const QString &name) {
    const QString variant = property("variant").toString();
    const QColor color = variant == u"primary"
                             ? m_text->palette().color(QPalette::WindowText)
                             : Icons::themeColor("field-hint", variant);
    m_icon->setPixmap(Icons::get(name, color).pixmap(18, 18));
}
