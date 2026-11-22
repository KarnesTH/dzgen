#include "code_block.h"

#include "gui/icons.h"
#include "gui/widgets/divider.h"

#include <QAbstractTextDocumentLayout>
#include <QClipboard>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QMimeData>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
    constexpr QChar WordJoiner(0x2060);

    /// Text edit that removes the word joiners from copied text.
    class CodeEdit : public QTextEdit {
    protected:
        QMimeData *createMimeDataFromSelection() const override {
            auto *data = new QMimeData;
            data->setText(textCursor().selectedText().remove(WordJoiner));
            return data;
        }
    };
}

CodeBlock::CodeBlock(const QString &title, QWidget *parent) : QFrame(parent) {
    setProperty("role", "code-block");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *header = new QHBoxLayout;
    header->setContentsMargins(14, 4, 4, 4);
    header->setSpacing(8);
    m_title = new QLabel(title);
    m_title->setProperty("role", "code-header");
    auto *copy = new QPushButton;
    copy->setProperty("variant", "ghost");
    copy->setProperty("scale", "sm");
    copy->setToolTip(tr("Copy"));
    copy->ensurePolished();
    copy->setIcon(Icons::get("copy", copy->palette().color(QPalette::ButtonText)));
    header->addWidget(m_title, 1);
    header->addWidget(copy);
    layout->addLayout(header);
    layout->addWidget(new Divider);

    m_text = new CodeEdit;
    m_text->setProperty("role", "code");
    m_text->setReadOnly(true);
    m_text->setAcceptRichText(false);
    m_text->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    m_text->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_text->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    layout->addWidget(m_text);

    connect(m_text->document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged, this,
            [this](const QSizeF &size) {
                const QMargins margins = m_text->contentsMargins();
                m_text->setFixedHeight(static_cast<int>(size.height()) + margins.top() + margins.bottom());
            });
    connect(copy, &QPushButton::clicked, this, [this] { QGuiApplication::clipboard()->setText(text()); });
}

void CodeBlock::setTitle(const QString &title) {
    m_title->setText(title);
}

void CodeBlock::setText(const QString &text) {
    m_raw = text;
    m_text->setPlainText(QString(text).replace('-', QString('-') + WordJoiner));
}

QString CodeBlock::text() const {
    return m_raw;
}
