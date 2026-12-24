#include "join.h"

#include <QHBoxLayout>
#include <QStyle>

Join::Join(const QStringList &labels, const QString &scale, QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TranslucentBackground);
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    for (qsizetype index = 0; index < labels.size(); ++index) {
        auto *button = new QPushButton(labels.at(index));
        button->setProperty("scale", scale);
        button->setProperty("join", index == 0 ? "first" : index == labels.size() - 1 ? "last" : "middle");
        layout->addWidget(button, 1);
        m_buttons.append(button);
        connect(button, &QPushButton::clicked, this, [this, index] { emit clicked(index); });
    }
}

void Join::setCurrent(qsizetype index) {
    for (qsizetype position = 0; position < m_buttons.size(); ++position) {
        QPushButton *button = m_buttons.at(position);
        button->setProperty("variant", position == index ? "primary" : "");
        button->style()->unpolish(button);
        button->style()->polish(button);
    }
}

void Join::setSegmentEnabled(qsizetype index, bool enabled) {
    m_buttons.at(index)->setEnabled(enabled);
}
