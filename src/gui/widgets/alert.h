#pragma once

#include <QFrame>
#include <QLabel>
#include <QString>

class Alert : public QFrame {
    Q_OBJECT

public:
    /// Creates a frame with role alert and the variant (primary, success, warning, error) holding an icon and a text.
    explicit Alert(const QString &variant, QWidget *parent = nullptr);

    /// Shows the title in bold and the text in the line below.
    void setMessage(const QString &title, const QString &text);

    /// Changes the variant and the icon (check for success, alert-triangle for warning and error, info-circle else).
    void setVariant(const QString &variant);

    /// Replaces the icon with the named one in the signal color of the variant.
    void setIcon(const QString &name);

private:
    QLabel *m_icon;
    QLabel *m_text;
};
