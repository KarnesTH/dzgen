#include "pattern_input.h"

#include "gui/icons.h"

#include <QPushButton>
#include <QVBoxLayout>

PatternInput::PatternInput(const QString &placeholder, QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TranslucentBackground);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);
    m_edit = new QLineEdit;
    m_edit->setProperty("role", "mono");
    m_edit->setPlaceholderText(placeholder);
    m_chips = new QHBoxLayout;
    m_chips->setContentsMargins(0, 0, 0, 0);
    m_chips->setSpacing(6);
    m_chips->addStretch(1);
    layout->addWidget(m_edit);
    layout->addLayout(m_chips);

    QPushButton probe;
    probe.setProperty("role", "chip");
    probe.ensurePolished();
    m_remove = Icons::get("x", probe.palette().color(QPalette::ButtonText));

    connect(m_edit, &QLineEdit::returnPressed, this, &PatternInput::addPattern);
}

QStringList PatternInput::patterns() const {
    return m_patterns;
}

void PatternInput::clear() {
    m_edit->clear();
    m_patterns.clear();
    while (m_chips->count() > 1) {
        delete m_chips->takeAt(0)->widget();
    }
}

void PatternInput::addPattern() {
    const QString pattern = m_edit->text().trimmed();
    m_edit->clear();
    if (pattern.isEmpty() || m_patterns.contains(pattern)) {
        return;
    }
    m_patterns.append(pattern);
    auto *chip = new QPushButton(pattern);
    chip->setProperty("role", "chip");
    chip->setIcon(m_remove);
    chip->setIconSize(QSize(12, 12));
    chip->setLayoutDirection(Qt::RightToLeft);
    chip->setToolTip(tr("Remove %1").arg(pattern));
    m_chips->insertWidget(m_chips->count() - 1, chip);
    connect(chip, &QPushButton::clicked, this, [this, chip, pattern] {
        m_patterns.removeAll(pattern);
        chip->deleteLater();
        emit changed();
    });
    emit changed();
}
