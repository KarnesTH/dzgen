#pragma once

#include <QFrame>

class Divider : public QFrame {
    Q_OBJECT

public:
    /// Creates a 1 px line with role divider, horizontal or vertical; its color comes from the stylesheet.
    explicit Divider(Qt::Orientation orientation = Qt::Horizontal, QWidget *parent = nullptr);
};
