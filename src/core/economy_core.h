#pragma once

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <expected>

struct TypesSource {
    QString folder;
    QString path;
};

struct SourceSummary {
    QString folder;
    QString prefix;
    qsizetype types = 0;
};

class EconomyCore {
    Q_DECLARE_TR_FUNCTIONS(EconomyCore)

public:
    /// Starts with db/types.xml of the mission folder, then reads cfgeconomycore.xml and adds every file with
    /// type="types" from all ce blocks.
    static std::expected<EconomyCore, QString> load(const QString &missionPath);

    QList<TypesSource> typesSources() const;

    /// Reads the types of all sources and returns one entry per folder with the detected prefix (Vanilla for db) and
    /// the number of types.
    QList<SourceSummary> summaries() const;

private:
    explicit EconomyCore(const QList<TypesSource> &typesSources);

    QList<TypesSource> m_typesSources;
};
