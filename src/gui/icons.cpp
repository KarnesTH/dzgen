#include "icons.h"

#include <QFile>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

QIcon Icons::get(const QString &name, const QColor &color) {
    QFile file(":/icons/" + name + ".svg");
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QByteArray svg = file.readAll();
    svg.replace("currentColor", color.name().toLatin1());

    QSvgRenderer renderer(svg);
    QIcon icon;
    for (const int size: {24, 48}) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        renderer.render(&painter);
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}

QColor Icons::themeColor(const QString &role, const QString &variant) {
    QLabel probe;
    probe.setProperty("role", role);
    probe.setProperty("variant", variant);
    probe.ensurePolished();
    return probe.palette().color(QPalette::WindowText);
}
