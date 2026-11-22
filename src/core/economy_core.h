#pragma once

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <expected>

struct TypesSource {
    QString folder;
    QString path;
};

class EconomyCore {
    Q_DECLARE_TR_FUNCTIONS(EconomyCore)

public:
    /// Starts with db/types.xml of the mission folder, then reads cfgeconomycore.xml and adds every file with
    /// type="types" from all ce blocks.
    static std::expected<EconomyCore, QString> load(const QString &missionPath);

    QList<TypesSource> typesSources() const;

private:
    explicit EconomyCore(const QList<TypesSource> &typesSources);

    QList<TypesSource> m_typesSources;
};
