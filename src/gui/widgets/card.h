#pragma once

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QString>
#include <QVBoxLayout>

class Card : public QFrame {
    Q_OBJECT

public:
    /// Creates a frame with role card, an uppercase eyebrow title and an empty body layout.
    explicit Card(const QString &title = {}, QWidget *parent = nullptr);

    QVBoxLayout *body() const;

    /// Replaces the eyebrow text.
    void setTitle(const QString &title);

    /// Appends a widget to the right of the title.
    void addHeaderWidget(QWidget *widget);

private:
    QLabel *m_title;
    QHBoxLayout *m_header;
    QVBoxLayout *m_body;
};
