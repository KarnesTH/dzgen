#include "card.h"

Card::Card(const QString &title, QWidget *parent) : QFrame(parent) {
    setProperty("role", "card");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 18);
    layout->setSpacing(14);

    m_header = new QHBoxLayout;
    m_title = new QLabel(title.toUpper());
    m_title->setProperty("role", "eyebrow");
    m_title->setVisible(!title.isEmpty());
    m_header->addWidget(m_title, 1);
    layout->addLayout(m_header);

    m_body = new QVBoxLayout;
    m_body->setSpacing(14);
    layout->addLayout(m_body, 1);
}

QVBoxLayout *Card::body() const {
    return m_body;
}

void Card::setTitle(const QString &title) {
    m_title->setText(title.toUpper());
    m_title->setVisible(!title.isEmpty());
}

void Card::addHeaderWidget(QWidget *widget) {
    m_header->addWidget(widget);
}
