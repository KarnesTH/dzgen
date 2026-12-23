#pragma once

#include "core/server_directory.h"

#include <QCoreApplication>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

#include <expected>

struct ScaledItem {
    QString name;
    QList<int> before;
    QList<int> after;
};

struct ScaledFile {
    QString path;
    bool prices = false;
    qsizetype total = 0;
    QList<ScaledItem> changes;
    QByteArray content;
};

class EconomyScaler {
    Q_DECLARE_TR_FUNCTIONS(EconomyScaler)

public:
    static constexpr auto BackupFileName = "dzgen_eco.bak";
    static constexpr double MinimumFactor = 0.1;
    static constexpr double MaximumFactor = 100.0;

    /// Reads a factor like 5x, 5 or 0.5x (also with a decimal comma) between MinimumFactor and MaximumFactor.
    static std::expected<double, QString> parseFactor(const QString &input);

    /// Returns the factor stored in the backup file, or 1 without a backup file.
    static std::expected<double, QString> currentFactor(const ServerDirectory &server);

    /// Scales nominal and min of every types source by the factor and divides the prices of all items that spawn by its
    /// square root, in every trade system of the server. The original values come from the backup file; a types value
    /// changed since the last run is its own original, a changed or new price counts as priced for the last factor.
    /// Files that are only in the backup file, e.g. of another mission, are scaled as well.
    static std::expected<EconomyScaler, QString> create(const ServerDirectory &server, double factor);

    /// Writes the originals to the backup file first, then every changed file. Factor 1 deletes the backup file at the
    /// end.
    std::expected<void, QString> write() const;

    double factor() const;

    double previousFactor() const;

    /// Returns all read files, types sources first.
    QList<ScaledFile> files() const;

private:
    enum class Format { Types, Expansion, Trader, TraderPlus };

    struct Value {
        qsizetype start = 0;
        qsizetype length = 0;
        int number = 0;
    };

    struct Entry {
        QString name;
        QStringList variants;
        QList<Value> values;
    };

    using Originals = QHash<QString, QList<int> >;

    struct Backup {
        double factor = 1.0;
        double previous = 1.0;
        QHash<QString, Originals> files;
    };

    explicit EconomyScaler(const ServerDirectory &server);

    /// Reads the backup file, or returns an empty backup with factor 1 when it does not exist.
    static std::expected<Backup, QString> loadBackup(const ServerDirectory &server);

    /// Finds the numbers of every entry in the file content: nominal and min, or buy and sell price. Commented entries
    /// are skipped.
    static QList<Entry> parse(const QString &content, Format format);

    /// Reads one file, scales its entries and appends it to the files and its originals to the new backup.
    std::expected<void, QString> scale(const QString &path, Format format, const Backup &old);

    /// Multiplies by the factor and rounds, with 1 as the lowest result. Values up to 0 stay unchanged.
    static int scaledAmount(int original, double factor);

    /// Divides by the square root of the factor and rounds to 5 from 20 on, to 1 below, with 1 as the lowest result.
    /// Values up to 0 stay unchanged.
    static int scaledPrice(int original, double factor);

    static std::expected<void, QString> save(const QString &path, const QByteArray &content);

    ServerDirectory m_server;
    Backup m_backup;
    QSet<QString> m_spawning;
    QList<ScaledFile> m_files;
};
