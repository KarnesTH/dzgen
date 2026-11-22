#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

class Icons {
public:
    /// Reads :/icons/<name>.svg, replaces currentColor with the color and renders it into a 24 px and a 48 px pixmap.
    static QIcon get(const QString &name, const QColor &color);
};
