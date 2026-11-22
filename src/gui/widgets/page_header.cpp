#include "page_header.h"

#include <QLabel>
#include <QVBoxLayout>

PageHeader::PageHeader(const QString &title, const QString &description, QWidget *parent) : QWidget(parent) {
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto *text = new QVBoxLayout;
    text->setSpacing(6);
    auto *titleLabel = new QLabel(title);
    titleLabel->setProperty("role", "title");
    auto *descriptionLabel = new QLabel(description);
    descriptionLabel->setProperty("role", "muted");
    descriptionLabel->setWordWrap(true);
    text->addWidget(titleLabel);
    text->addWidget(descriptionLabel);

    m_actions = new QHBoxLayout;
    m_actions->setSpacing(8);
    layout->addLayout(text, 1);
    layout->addLayout(m_actions);
}

void PageHeader::addAction(QWidget *action) {
    m_actions->addWidget(action);
}
