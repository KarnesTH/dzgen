#pragma once

#include <QList>
#include <QString>
#include <expected>

struct TypesSource {
    QString folder;
    QString path;
};

class EconomyCore {
public:
    /// Reads cfgeconomycore.xml in the mission folder and collects every file with type="types" from all ce blocks.
    static std::expected<EconomyCore, QString> load(const QString &missionPath);

    QList<TypesSource> typesSources() const;

private:
    explicit EconomyCore(const QList<TypesSource> &typesSources);

    QList<TypesSource> m_typesSources;
};