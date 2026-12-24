#include "economy_scaler.h"

#include "core/economy_core.h"
#include "core/trader_config.h"
#include "core/trader_plan.h"
#include "core/trader_plus_config.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>

#include <algorithm>
#include <cmath>

std::expected<double, QString> EconomyScaler::parseFactor(const QString &input) {
    static const QRegularExpression format(R"(^(\d+(?:[.,]\d+)?)x?$)", QRegularExpression::CaseInsensitiveOption);

    const QRegularExpressionMatch match = format.match(input.trimmed());
    const double factor = match.captured(1).replace(',', '.').toDouble();
    if (!match.hasMatch() || factor < MinimumFactor || factor > MaximumFactor) {
        return std::unexpected(tr("Invalid factor \"%1\", use %2x to %3x").arg(
            input, QString::number(MinimumFactor), QString::number(MaximumFactor)));
    }
    return factor;
}

std::expected<QHash<QString, double>, QString> EconomyScaler::currentFactors(const ServerDirectory &server) {
    const auto backup = loadBackup(server);
    if (!backup) {
        return std::unexpected(backup.error());
    }
    const auto folders = TraderPlan::sources(server);
    if (!folders) {
        return std::unexpected(folders.error());
    }
    QHash<QString, double> factors;
    for (const QString &folder: *folders) {
        factors.insert(folder, backup->factorOf(folder));
    }
    return factors;
}

std::expected<QStringList, QString> EconomyScaler::selectSources(const ServerDirectory &server,
                                                                 const QStringList &excludePatterns,
                                                                 const QStringList &includePatterns) {
    const auto folders = TraderPlan::sources(server);
    if (!folders) {
        return std::unexpected(folders.error());
    }
    const auto matching = [&folders](const QStringList &patterns) -> std::expected<QStringList, QString> {
        QStringList matches;
        for (const QString &pattern: patterns) {
            const QStringList found = folders->filter(
                QRegularExpression::fromWildcard(pattern, Qt::CaseInsensitive));
            if (found.isEmpty()) {
                return std::unexpected(tr("No source matches \"%1\", available: %2").arg(pattern, folders->join(", ")));
            }
            matches.append(found);
        }
        return matches;
    };
    const auto excluded = matching(excludePatterns);
    if (!excluded) {
        return std::unexpected(excluded.error());
    }
    const auto included = matching(includePatterns);
    if (!included) {
        return std::unexpected(included.error());
    }

    const bool onlyIncluded = excludePatterns.isEmpty() && !includePatterns.isEmpty();
    QStringList selected;
    for (const QString &folder: *folders) {
        if (included->contains(folder) || (!onlyIncluded && !excluded->contains(folder))) {
            selected.append(folder);
        }
    }
    if (selected.isEmpty()) {
        return std::unexpected(tr("Every source is excluded"));
    }
    return selected;
}

QString EconomyScaler::factorText(double factor) {
    return QString::number(factor) + 'x';
}

QString EconomyScaler::rangeText(const QHash<QString, double> &factors) {
    if (factors.isEmpty()) {
        return factorText(1.0);
    }
    const auto [lowest, highest] = std::ranges::minmax(factors.values());
    return lowest == highest ? factorText(lowest) : tr("%1 to %2").arg(factorText(lowest), factorText(highest));
}

std::expected<EconomyScaler, QString> EconomyScaler::create(const ServerDirectory &server,
                                                            const QHash<QString, double> &factors) {
    const auto old = loadBackup(server);
    if (!old) {
        return std::unexpected(old.error());
    }
    const auto core = EconomyCore::load(server.missionPath());
    if (!core) {
        return std::unexpected(core.error());
    }

    QList<Source> sources;
    const auto add = [&sources](const QString &path, Format format, const QString &folder = {}) {
        const QString clean = QDir::cleanPath(path);
        if (!std::ranges::contains(sources, clean, &Source::path)) {
            sources.append({clean, format, folder});
        }
    };
    for (const TypesSource &source: core->typesSources()) {
        add(source.path, Format::Types, source.folder);
    }
    for (const TradeTarget target: TraderPlan::targets(server)) {
        if (target == TradeTarget::Expansion) {
            const QDir market(TraderPlan::marketPath(server));
            for (const QString &name: market.entryList({"*.json"}, QDir::Files, QDir::Name)) {
                add(market.filePath(name), Format::Expansion);
            }
        } else if (target == TradeTarget::Trader) {
            const auto config = TraderConfig::load(TraderPlan::traderPath(server));
            if (!config) {
                return std::unexpected(config.error());
            }
            for (const QString &path: config->filePaths()) {
                add(path, Format::Trader);
            }
        } else if (const QString path = QDir(TraderPlan::traderPlusPath(server)).filePath(
            TraderPlusConfig::PriceFileName); QFile::exists(path)) {
            add(path, Format::TraderPlus);
        }
    }

    const QDir root(server.rootPath());
    for (const QString &key: old->files.keys()) {
        const QString path = root.filePath(key);
        if (key.startsWith("..") || !QFile::exists(path)) {
            continue;
        }
        if (key.endsWith(".xml")) {
            add(path, Format::Types, key.section('/', 2, -2));
        } else if (key.endsWith(".txt")) {
            add(path, Format::Trader);
        } else {
            add(path, key.endsWith(TraderPlusConfig::PriceFileName) ? Format::TraderPlus : Format::Expansion);
        }
    }
    std::ranges::stable_partition(sources, [](const Source &source) { return source.format == Format::Types; });

    EconomyScaler scaler(server);
    for (const Source &source: std::as_const(sources)) {
        if (source.format == Format::Types) {
            const double previous = old->factorOf(source.folder);
            scaler.m_backup.previous.insert(source.folder, previous);
            scaler.m_backup.factors.insert(source.folder, factors.value(source.folder, previous));
        }
    }
    for (const Source &source: std::as_const(sources)) {
        if (const auto scaled = scaler.scale(source, *old); !scaled) {
            return std::unexpected(scaled.error());
        }
    }
    return scaler;
}

std::expected<void, QString> EconomyScaler::write() const {
    QJsonObject files;
    for (auto file = m_backup.files.cbegin(); file != m_backup.files.cend(); ++file) {
        QJsonObject entries;
        for (auto entry = file->cbegin(); entry != file->cend(); ++entry) {
            QJsonArray values;
            for (const int value: entry.value()) {
                values.append(value);
            }
            entries.insert(entry.key(), values);
        }
        files.insert(file.key(), entries);
    }
    const auto toJson = [](const QHash<QString, double> &factors) {
        QJsonObject object;
        for (auto factor = factors.cbegin(); factor != factors.cend(); ++factor) {
            object.insert(factor.key(), factor.value());
        }
        return object;
    };
    const QJsonObject backup{
        {"factors", toJson(m_backup.factors)}, {"previous", toJson(m_backup.previous)}, {"files", files}
    };
    const QString backupPath = QDir(m_server.rootPath()).filePath(BackupFileName);
    if (const auto saved = save(backupPath, QJsonDocument(backup).toJson(QJsonDocument::Compact)); !saved) {
        return saved;
    }

    for (const ScaledFile &file: m_files) {
        if (file.changes.isEmpty()) {
            continue;
        }
        if (const auto saved = save(file.path, file.content); !saved) {
            return saved;
        }
    }

    const bool restored = std::ranges::all_of(m_backup.factors, [](double factor) { return factor == 1.0; });
    if (restored && !QFile::remove(backupPath)) {
        return std::unexpected(tr("Cannot delete %1").arg(backupPath));
    }
    return {};
}

QHash<QString, double> EconomyScaler::factors() const {
    return m_backup.factors;
}

QHash<QString, double> EconomyScaler::previousFactors() const {
    return m_backup.previous;
}

bool EconomyScaler::hasChanges() const {
    return std::ranges::any_of(m_files, [](const ScaledFile &file) { return !file.changes.isEmpty(); });
}

QList<ScaledFile> EconomyScaler::files() const {
    return m_files;
}

EconomyScaler::EconomyScaler(const ServerDirectory &server) : m_server(server) {
}

std::expected<EconomyScaler::Backup, QString> EconomyScaler::loadBackup(const ServerDirectory &server) {
    Backup backup;
    QFile file(QDir(server.rootPath()).filePath(BackupFileName));
    if (!file.exists()) {
        return backup;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(tr("Cannot read %1: %2").arg(file.fileName(), file.errorString()));
    }
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    const auto readFactors = [&root](const QString &key) {
        QHash<QString, double> factors;
        const QJsonObject object = root.value(key).toObject();
        for (auto factor = object.constBegin(); factor != object.constEnd(); ++factor) {
            factors.insert(factor.key(), factor.value().toDouble());
        }
        return factors;
    };
    backup.factors = readFactors("factors");
    backup.previous = readFactors("previous");
    backup.fallback = root.value("factor").toDouble(1.0);
    const auto invalid = [](double factor) { return factor <= 0.0; };
    if ((!root.contains("factors") && !root.contains("factor")) || invalid(backup.fallback) ||
        std::ranges::any_of(backup.factors, invalid) || std::ranges::any_of(backup.previous, invalid)) {
        return std::unexpected(tr("%1 is damaged, the original values cannot be read").arg(file.fileName()));
    }
    const QJsonObject files = root.value("files").toObject();
    for (auto entries = files.constBegin(); entries != files.constEnd(); ++entries) {
        const QJsonObject object = entries.value().toObject();
        Originals &originals = backup.files[entries.key()];
        for (auto entry = object.constBegin(); entry != object.constEnd(); ++entry) {
            for (const QJsonValue &value: entry.value().toArray()) {
                originals[entry.key()].append(value.toInt());
            }
        }
    }
    return backup;
}

QList<EconomyScaler::Entry> EconomyScaler::parse(const QString &content, Format format) {
    static const auto dotAll = QRegularExpression::DotMatchesEverythingOption;
    static const QRegularExpression type(R"re(<!--.*?-->|<type\s+name\s*=\s*["']([^"']+)["'][^>]*>(.*?)</type>)re",
                                         dotAll);
    static const QRegularExpression amount(R"(<!--.*?-->|<(?:nominal|min)>\s*(-?\d+)\s*</)", dotAll);
    static const QRegularExpression marketItem(R"re(\{([^{}]*"ClassName"\s*:\s*"([^"]+)"[^{}]*)\})re");
    static const QRegularExpression threshold(R"re("(?:Max|Min)PriceThreshold"\s*:\s*(-?\d+))re");
    static const QRegularExpression variantList(R"re("Variants"\s*:\s*\[([^\]]*)\])re");
    static const QRegularExpression quoted(R"re("([^"]+)")re");
    static const QRegularExpression traderLine(
        R"(^[ \t]*([^\s,/<][^,/\r\n]*),[^,/\r\n]*,[ \t]*(-?\d+)[ \t]*,[ \t]*(-?\d+))",
        QRegularExpression::MultilineOption);
    static const QRegularExpression product(
        R"re("([^",]+),[^",]*,[^",]*,[^",]*,\s*(-?\d+)\s*,\s*(-?\d+)\s*(?=[,"]))re");

    const auto value = [](const QRegularExpressionMatch &match, int group, qsizetype offset = 0) {
        return Value{offset + match.capturedStart(group), match.capturedLength(group), match.captured(group).toInt()};
    };
    QList<Entry> entries;
    if (format == Format::Trader || format == Format::TraderPlus) {
        const QRegularExpression &line = format == Format::Trader ? traderLine : product;
        for (const QRegularExpressionMatch &match: line.globalMatch(content)) {
            entries.append({match.captured(1).trimmed(), {}, {value(match, 2), value(match, 3)}});
        }
        return entries;
    }

    const bool types = format == Format::Types;
    for (const QRegularExpressionMatch &match: (types ? type : marketItem).globalMatch(content)) {
        Entry entry{match.captured(types ? 1 : 2), {}, {}};
        if (entry.name.isEmpty()) {
            continue;
        }
        const int body = types ? 2 : 1;
        const QString block = match.captured(body);
        for (const QRegularExpressionMatch &number: (types ? amount : threshold).globalMatch(block)) {
            if (number.hasCaptured(1)) {
                entry.values.append(value(number, 1, match.capturedStart(body)));
            }
        }
        if (!types) {
            for (const QRegularExpressionMatch &name: quoted.globalMatch(variantList.match(block).captured(1))) {
                entry.variants.append(name.captured(1));
            }
        }
        entries.append(entry);
    }
    return entries;
}

std::expected<void, QString> EconomyScaler::scale(const Source &source, const Backup &old) {
    QFile input(source.path);
    if (!input.open(QIODevice::ReadOnly)) {
        return std::unexpected(tr("Cannot read %1: %2").arg(source.path, input.errorString()));
    }
    const QByteArray bytes = input.readAll();

    const bool prices = source.format != Format::Types;
    const auto scaled = prices ? scaledPrice : scaledAmount;
    const QString key = QDir(m_server.rootPath()).relativeFilePath(source.path);
    const Originals known = old.files.value(key);
    Originals &originals = m_backup.files[key];
    ScaledFile file{source.path, source.folder, prices, 0, {}, {}};
    QList<double> lastFactors{old.fallback, old.factorOf(source.folder), old.previous.value(source.folder, 1.0)};
    if (prices || !old.factors.contains(source.folder)) {
        lastFactors = old.factors.values() + old.previous.values() + QList{old.fallback, 1.0};
    }
    QHash<QString, int> occurrences;
    QList<std::pair<Value, int> > replacements;

    for (const Entry &entry: parse(QString::fromLatin1(bytes), source.format)) {
        const QString name = entry.name.toLower();
        if (!prices && std::ranges::any_of(entry.values, [](const Value &value) { return value.number > 0; })) {
            m_origins.insert(name, source.folder);
        }
        const int occurrence = ++occurrences[name];
        const QString id = occurrence == 1 ? name : QString("%1#%2").arg(name).arg(occurrence);
        const QString folder = prices ? originOf(entry) : source.folder;
        if (folder.isEmpty() && !known.contains(id)) {
            continue;
        }
        const double oldFactor = folder.isEmpty() ? 1.0 : old.factorOf(folder);
        const double newFactor = folder.isEmpty() ? 1.0 : m_backup.factors.value(folder, 1.0);
        ++file.total;

        const QList<int> stored = known.value(id);
        ScaledItem item{entry.name, {}, {}};
        for (qsizetype index = 0; index < entry.values.size(); ++index) {
            const Value &value = entry.values.at(index);
            int original = prices ? scaledPrice(value.number, 1.0 / oldFactor) : value.number;
            if (index < stored.size()) {
                const int candidate = stored.at(index);
                if (value.number == candidate || std::ranges::any_of(lastFactors, [&](double factor) {
                    return value.number == scaled(candidate, factor);
                })) {
                    original = candidate;
                }
            }
            originals[id].append(original);
            const int target = scaled(original, newFactor);
            item.before.append(value.number);
            item.after.append(target);
            if (target != value.number) {
                replacements.append({value, target});
            }
        }
        if (item.before != item.after) {
            file.changes.append(item);
        }
    }

    qsizetype position = 0;
    for (const auto &[value, target]: replacements) {
        file.content += bytes.sliced(position, value.start - position) + QByteArray::number(target);
        position = value.start + value.length;
    }
    file.content += bytes.sliced(position);
    m_files.append(file);
    return {};
}

QString EconomyScaler::originOf(const Entry &entry) const {
    for (const QString &name: QStringList(entry.name) + entry.variants) {
        if (const QString folder = m_origins.value(name.toLower()); !folder.isEmpty()) {
            return folder;
        }
    }
    return {};
}

int EconomyScaler::scaledAmount(int original, double factor) {
    if (original <= 0) {
        return original;
    }
    return std::max(1, static_cast<int>(std::lround(original * factor)));
}

int EconomyScaler::scaledPrice(int original, double factor) {
    if (original <= 0 || factor == 1.0) {
        return original;
    }
    const double price = original / std::sqrt(factor);
    return price >= 20.0
               ? static_cast<int>(std::lround(price / 5.0)) * 5
               : std::max(1, static_cast<int>(std::lround(price)));
}

std::expected<void, QString> EconomyScaler::save(const QString &path, const QByteArray &content) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(content) != content.size() || !file.commit()) {
        return std::unexpected(tr("Cannot write %1: %2").arg(path, file.errorString()));
    }
    return {};
}
