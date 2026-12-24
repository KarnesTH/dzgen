#pragma once

#include "core/server_directory.h"

#include <QCoreApplication>
#include <QHash>
#include <QList>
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
    QString source;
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

    /// Returns the factor of every types source by folder name, 1 for sources without an entry in the backup file.
    static std::expected<QHash<QString, double>, QString> currentFactors(const ServerDirectory &server);

    /// Selects source folders with wildcard patterns (* and ?): all sources without the excluded ones plus the included
    /// ones. Include patterns alone select only their matches.
    static std::expected<QStringList, QString> selectSources(const ServerDirectory &server,
                                                             const QStringList &excludePatterns,
                                                             const QStringList &includePatterns);

    /// Formats the factor like 5x or 0.5x.
    static QString factorText(double factor);

    /// Formats the lowest and highest factor like "1x to 5x", or one factor if all are equal.
    static QString rangeText(const QHash<QString, double> &factors);

    /// Scales nominal and min of every types source by its factor and divides the prices of all items that spawn by the
    /// square root of the factor of their source, in every trade system of the server. Sources without an entry in
    /// `factors` keep their current factor. The original values come from the backup file; a types value changed since
    /// the last run is its own original, a changed or new price counts as priced for the last factor. Files that are
    /// only in the backup file, e.g. of another mission, are scaled as well.
    static std::expected<EconomyScaler, QString> create(const ServerDirectory &server,
                                                        const QHash<QString, double> &factors);

    /// Writes the originals to the backup file first, then every changed file. Deletes the backup file at the end if
    /// every factor is 1.
    std::expected<void, QString> write() const;

    /// Returns the new factor of every source by folder name.
    QHash<QString, double> factors() const;

    /// Returns the factor of every source before the change.
    QHash<QString, double> previousFactors() const;

    /// Returns true if at least one value has to be written.
    bool hasChanges() const;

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

    struct Source {
        QString path;
        Format format = Format::Types;
        QString folder;
    };

    struct Backup {
        double fallback = 1.0;
        QHash<QString, double> factors;
        QHash<QString, double> previous;
        QHash<QString, Originals> files;

        double factorOf(const QString &folder) const { return factors.value(folder, fallback); }
    };

    explicit EconomyScaler(const ServerDirectory &server);

    /// Reads the backup file, or returns an empty backup when it does not exist. A single factor from an older backup
    /// file becomes the fallback for all sources.
    static std::expected<Backup, QString> loadBackup(const ServerDirectory &server);

    /// Finds the numbers of every entry in the file content: nominal and min, or buy and sell price. Commented entries
    /// are skipped.
    static QList<Entry> parse(const QString &content, Format format);

    /// Reads one file, scales its entries and appends it to the files and its originals to the new backup.
    std::expected<void, QString> scale(const Source &source, const Backup &old);

    /// Returns the folder of the types source that spawns the entry or one of its variants, or an empty string.
    QString originOf(const Entry &entry) const;

    /// Multiplies by the factor and rounds, with 1 as the lowest result. Values up to 0 stay unchanged.
    static int scaledAmount(int original, double factor);

    /// Divides by the square root of the factor and rounds to 5 from 20 on, to 1 below, with 1 as the lowest result.
    /// Values up to 0 stay unchanged.
    static int scaledPrice(int original, double factor);

    static std::expected<void, QString> save(const QString &path, const QByteArray &content);

    ServerDirectory m_server;
    Backup m_backup;
    QHash<QString, QString> m_origins;
    QList<ScaledFile> m_files;
};
