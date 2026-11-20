#include "guid.h"

#include <QCryptographicHash>

std::expected<QString, QString> Guid::generate(const QString &steamId) {
    if (const auto valid = validate(steamId); !valid) {
        return std::unexpected(valid.error());
    }

    const QByteArray hash = QCryptographicHash::hash(steamId.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(hash.toBase64(QByteArray::Base64UrlEncoding));
}

std::expected<void, QString> Guid::validate(const QString &steamId) {
    if (steamId.length() != 17) {
        return std::unexpected(QString("Steam ID must be 17 characters long, got %1").arg(steamId.length()));
    }

    if (!steamId.startsWith("7656119")) {
        return std::unexpected(QString("Steam ID must start with '7656119', got %1").arg(steamId));
    }

    for (const QChar c : steamId) {
        if (c < u'0' || c > u'9') {
            return std::unexpected(QString("Steam ID must only contain digits, got %1").arg(steamId));
        }
    }

    return {};
}
