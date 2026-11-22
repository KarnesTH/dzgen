#include "divider.h"

Divider::Divider(Qt::Orientation orientation, QWidget *parent) : QFrame(parent) {
    setProperty("role", "divider");
    if (orientation == Qt::Horizontal) {
        setFixedHeight(1);
    } else {
        setFixedWidth(1);
    }
}
