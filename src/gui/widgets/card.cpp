#include "card.h"

Card::Card(const QString &title, QWidget *parent) : QFrame(parent) {
    setProperty("role", "card");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_content = new QWidget;
    m_content->setAttribute(Qt::WA_TranslucentBackground);
    auto *content = new QVBoxLayout(m_content);
    content->setContentsMargins(20, 16, 20, 20);
    content->setSpacing(16);
    m_header = new QHBoxLayout;
    m_title = new QLabel(title.toUpper());
    m_title->setProperty("role", "eyebrow");
    m_title->setVisible(!title.isEmpty());
    m_header->addWidget(m_title, 1);
    content->addLayout(m_header);
    m_body = new QVBoxLayout;
    m_body->setSpacing(16);
    content->addLayout(m_body, 1);
    layout->addWidget(m_content, 1);

    m_footer = new QFrame;
    m_footer->setProperty("role", "card-footer");
    auto *footer = new QHBoxLayout(m_footer);
    footer->setContentsMargins(20, 14, 20, 14);
    footer->setSpacing(8);
    m_footerText = new QLabel;
    m_footerText->setProperty("role", "muted");
    m_footerText->hide();
    m_footerInfo = new QHBoxLayout;
    m_footerInfo->setSpacing(16);
    m_footerWidgets = new QHBoxLayout;
    m_footerWidgets->setSpacing(8);
    footer->addWidget(m_footerText);
    footer->addLayout(m_footerInfo);
    footer->addStretch(1);
    footer->addLayout(m_footerWidgets);
    m_footer->hide();
    layout->addWidget(m_footer);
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

void Card::setBodyFlush() {
    m_content->layout()->setContentsMargins(0, 16, 0, 0);
    m_header->setContentsMargins(20, 0, 20, 0);
}

void Card::setFooterText(const QString &text) {
    m_footerText->setText(text);
    m_footerText->show();
    m_footer->show();
}

void Card::addFooterInfo(QWidget *widget) {
    m_footerInfo->addWidget(widget);
    m_footer->show();
}

void Card::addFooterWidget(QWidget *widget) {
    m_footerWidgets->addWidget(widget);
    m_footer->show();
}
