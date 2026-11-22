#pragma once

#include <QFrame>
#include <QLabel>
#include <QString>
#include <QTextEdit>

class CodeBlock : public QFrame {
    Q_OBJECT

public:
    /// Creates a frame with role code-block holding a header with the title and a copy button above a read-only,
    /// wrapping text field that grows with its content. Lines break at spaces, never behind a hyphen.
    explicit CodeBlock(const QString &title, QWidget *parent = nullptr);

    void setTitle(const QString &title);

    void setText(const QString &text);

    QString text() const;

private:
    QLabel *m_title;
    QTextEdit *m_text;
    QString m_raw;
};
