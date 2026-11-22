#pragma once

#include <QCoreApplication>
#include <QString>
#include <expected>

class Guid {
    Q_DECLARE_TR_FUNCTIONS(Guid)

public:
    static std::expected<QString, QString> generate(const QString &steamId);

private:
    static std::expected<void, QString> validate(const QString &steamId);
};
