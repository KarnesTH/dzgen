#include "toggle.h"

#include <QPainter>

Toggle::Toggle(const QString &text, QWidget *parent) : QAbstractButton(parent) {
    setText(text);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_animation.setDuration(120);
    m_animation.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        m_position = value.toDouble();
        update();
    });
}

QSize Toggle::sizeHint() const {
    if (text().isEmpty()) {
        return {TrackWidth, TrackHeight};
    }
    const QFontMetrics metrics(font());
    return {TrackWidth + TextSpacing + metrics.horizontalAdvance(text()), qMax(TrackHeight, metrics.height())};
}

QSize Toggle::minimumSizeHint() const {
    return sizeHint();
}

void Toggle::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const bool enabled = isEnabled();
    const bool checked = isChecked();

    const QRectF track(1, (height() - TrackHeight) / 2.0 + 1, TrackWidth - 2, TrackHeight - 2);
    painter.setPen(hasFocus()
                       ? QPen(m_focusColor, 2)
                       : QPen(enabled && checked ? m_borderCheckedColor : m_borderColor));
    painter.setBrush(!enabled ? m_disabledColor : checked ? m_trackCheckedColor : m_trackColor);
    painter.drawRoundedRect(track, track.height() / 2, track.height() / 2);

    const double diameter = TrackHeight - 2 * KnobMargin;
    const double travel = TrackWidth - 2 * KnobMargin - diameter;
    const QRectF knob(KnobMargin + travel * m_position, (height() - diameter) / 2.0, diameter, diameter);
    painter.setPen(Qt::NoPen);
    painter.setBrush(!enabled ? m_borderColor : checked ? m_knobCheckedColor : m_knobColor);
    painter.drawEllipse(knob);

    if (!text().isEmpty()) {
        painter.setPen(palette().color(enabled ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
        painter.drawText(QRect(TrackWidth + TextSpacing, 0, width() - TrackWidth - TextSpacing, height()),
                         Qt::AlignLeft | Qt::AlignVCenter, text());
    }
}

void Toggle::checkStateSet() {
    m_animation.stop();
    m_position = isChecked() ? 1.0 : 0.0;
    update();
}

void Toggle::nextCheckState() {
    const double from = m_position;
    QAbstractButton::nextCheckState();
    m_animation.stop();
    m_animation.setStartValue(from);
    m_animation.setEndValue(isChecked() ? 1.0 : 0.0);
    m_animation.start();
}
