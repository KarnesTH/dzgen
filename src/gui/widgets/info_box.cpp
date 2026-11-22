#include "info_box.h"

#include <QLabel>

InfoBox::InfoBox(const QString &title, QWidget *parent) : QFrame(parent) {
    setProperty("role", "infobox");
    m_layout = new QGridLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);
    auto *titleLabel = new QLabel(title);
    titleLabel->setProperty("role", "infobox-title");
    m_layout->addWidget(titleLabel, 0, 0, 1, 2);
    m_layout->setColumnStretch(1, 1);
}

void InfoBox::setRows(const QList<InfoRow> &rows) {
    while (m_layout->count() > 1) {
        delete m_layout->takeAt(1)->widget();
    }
    for (qsizetype index = 0; index < rows.size(); ++index) {
        const bool last = index == rows.size() - 1;
        auto *key = new QLabel(rows.at(index).key);
        key->setProperty("role", "infobox-key");
        auto *value = new QLabel(rows.at(index).value);
        value->setProperty("role", "infobox-value");
        value->setProperty("variant", rows.at(index).variant);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        if (last) {
            key->setProperty("last", true);
            value->setProperty("last", true);
        }
        m_layout->addWidget(key, static_cast<int>(index) + 1, 0);
        m_layout->addWidget(value, static_cast<int>(index) + 1, 1);
    }
}
