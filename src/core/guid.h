#pragma once

#include <QString>
#include <expected>

class Guid {
public:
    /// Hashes the SteamID with SHA-256 and encodes the hash as URL-safe Base64.
    static std::expected<QString, QString> generate(const QString &steamId);

private:
    /// Checks that the SteamID has 17 characters, starts with 7656119 and contains only ASCII digits.
    static std::expected<void, QString> validate(const QString &steamId);
};
