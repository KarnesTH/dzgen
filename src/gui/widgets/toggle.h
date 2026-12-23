#pragma once

#include <QAbstractButton>
#include <QColor>
#include <QVariantAnimation>

class Toggle : public QAbstractButton {
    Q_OBJECT
    Q_PROPERTY(QColor trackColor MEMBER m_trackColor DESIGNABLE true)
    Q_PROPERTY(QColor trackCheckedColor MEMBER m_trackCheckedColor DESIGNABLE true)
    Q_PROPERTY(QColor borderColor MEMBER m_borderColor DESIGNABLE true)
    Q_PROPERTY(QColor borderCheckedColor MEMBER m_borderCheckedColor DESIGNABLE true)
    Q_PROPERTY(QColor knobColor MEMBER m_knobColor DESIGNABLE true)
    Q_PROPERTY(QColor knobCheckedColor MEMBER m_knobCheckedColor DESIGNABLE true)
    Q_PROPERTY(QColor focusColor MEMBER m_focusColor DESIGNABLE true)
    Q_PROPERTY(QColor disabledColor MEMBER m_disabledColor DESIGNABLE true)

public:
    static constexpr int TrackWidth = 40;
    static constexpr int TrackHeight = 24;
    static constexpr int KnobMargin = 4;
    static constexpr int TextSpacing = 10;

    /// Creates a checkable switch; the optional text is drawn right of the track and toggles it as well. All colors
    /// come from the stylesheet through qproperty-*.
    explicit Toggle(const QString &text = {}, QWidget *parent = nullptr);

    /// Returns the track size, plus spacing and text width when there is a text.
    QSize sizeHint() const override;

    QSize minimumSizeHint() const override;

protected:
    /// Draws the rounded track with the focus color as border on keyboard focus, the round knob at the animated position and the text in the palette text color.
    void paintEvent(QPaintEvent *event) override;

    /// Moves the knob to the new state without animation, used when the state is set from code.
    void checkStateSet() override;

    /// Toggles the state on click and animates the knob from its current position.
    void nextCheckState() override;

private:
    QColor m_trackColor;
    QColor m_trackCheckedColor;
    QColor m_borderColor;
    QColor m_borderCheckedColor;
    QColor m_knobColor;
    QColor m_knobCheckedColor;
    QColor m_focusColor;
    QColor m_disabledColor;
    QVariantAnimation m_animation;
    double m_position = 0.0;
};
