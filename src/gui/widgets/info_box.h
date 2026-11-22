#pragma once

#include <QFrame>
#include <QGridLayout>
#include <QList>
#include <QString>
#include <utility>

struct InfoRow {
    QString key;
    QString value;
    QString variant;
};

class InfoBox : public QFrame {
    Q_OBJECT

public:
    /// Creates a frame with role infobox and the title across both columns.
    explicit InfoBox(const QString &title, QWidget *parent = nullptr);

    /// Replaces the rows below the title; the labels of the last row get last=true.
    void setRows(const QList<InfoRow> &rows);

private:
    QGridLayout *m_layout;
};
