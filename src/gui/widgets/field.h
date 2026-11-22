#pragma once

#include <QLabel>
#include <QString>
#include <QWidget>

class Field : public QWidget {
    Q_OBJECT

public:
    /// Stacks a label (role field-label), the input and an optional hint (role field-hint) vertically.
    Field(const QString &label, QWidget *input, const QString &hint = {}, QWidget *parent = nullptr);

    /// Replaces the hint text and sets its variant (success, error or empty).
    void setHint(const QString &hint, const QString &variant = {});

private:
    QLabel *m_hint;
};
