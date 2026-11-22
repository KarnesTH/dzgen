#include "field.h"

#include <QStyle>
#include <QVBoxLayout>

Field::Field(const QString &label, QWidget *input, const QString &hint, QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    auto *labelWidget = new QLabel(label);
    labelWidget->setProperty("role", "field-label");
    labelWidget->setBuddy(input);
    m_hint = new QLabel(hint);
    m_hint->setProperty("role", "field-hint");
    m_hint->setWordWrap(true);
    m_hint->setVisible(!hint.isEmpty());

    layout->addWidget(labelWidget);
    layout->addWidget(input);
    layout->addWidget(m_hint);
}

void Field::setHint(const QString &hint, const QString &variant) {
    m_hint->setText(hint);
    m_hint->setVisible(!hint.isEmpty());
    m_hint->setProperty("variant", variant);
    m_hint->style()->unpolish(m_hint);
    m_hint->style()->polish(m_hint);
}
