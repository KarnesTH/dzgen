#pragma once

#include <QList>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QWidget>

class Join : public QWidget {
    Q_OBJECT

public:
    /// Lines up one button per label as connected segments of equal width, with an optional button scale (sm).
    explicit Join(const QStringList &labels, const QString &scale = {}, QWidget *parent = nullptr);

    /// Highlights the segment with the variant primary, or none with -1.
    void setCurrent(qsizetype index);

    void setSegmentEnabled(qsizetype index, bool enabled);

signals:
    /// Emitted with the index of the clicked segment.
    void clicked(qsizetype index);

private:
    QList<QPushButton *> m_buttons;
};
