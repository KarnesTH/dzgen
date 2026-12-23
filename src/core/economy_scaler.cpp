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
#include <optional>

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

std::expected<double, QString> EconomyScaler::currentFactor(const ServerDirectory &server) {
    return loadBackup(server).transform([](const Backup &backup) { return backup.factor; });
}

std::expected<EconomyScaler, QString> EconomyScaler::create(const ServerDirectory &server, double factor) {
    const auto old = loadBackup(server);
    if (!old) {
        return std::unexpected(old.error());
    }
    const auto core = EconomyCore::load(server.missionPath());
    if (!core) {
        return std::unexpected(core.error());
    }

    QList<std::pair<QString, Format> > sources;
    for (const TypesSource &source: core->typesSources()) {
        const std::pair entry{QDir::cleanPath(source.path), Format::Types};
        if (!sources.contains(entry)) {
            sources.append(entry);
        }
    }
    for (const TradeTarget target: TraderPlan::targets(server)) {
        if (target == TradeTarget::Expansion) {
            const QDir market(TraderPlan::marketPath(server));
            for (const QString &name: market.entryList({"*.json"}, QDir::Files, QDir::Name)) {
                sources.append({market.filePath(name), Format::Expansion});
            }
        } else if (target == TradeTarget::Trader) {
            const auto config = TraderConfig::load(TraderPlan::traderPath(server));
            if (!config) {
                return std::unexpected(config.error());
            }
            for (const QString &path: config->filePaths()) {
                sources.append({path, Format::Trader});
            }
        } else if (const QString path = QDir(TraderPlan::traderPlusPath(server)).filePath(
            TraderPlusConfig::PriceFileName); QFile::exists(path)) {
            sources.append({path, Format::TraderPlus});
        }
    }

    const QDir root(server.rootPath());
    for (const QString &key: old->files.keys()) {
        const QString path = root.filePath(key);
        const Format format = key.endsWith(".xml")
                                  ? Format::Types
                                  : key.endsWith(".txt")
                                        ? Format::Trader
                                        : key.endsWith(TraderPlusConfig::PriceFileName)
                                              ? Format::TraderPlus
                                              : Format::Expansion;
        if (!key.startsWith("..") && QFile::exists(path) && !sources.contains(std::pair{path, format})) {
            sources.append({path, format});
        }
    }
    std::ranges::stable_partition(sources, [](const auto &source) { return source.second == Format::Types; });

    EconomyScaler scaler(server);
    scaler.m_backup.factor = factor;
    scaler.m_backup.previous = old->factor;
    for (const auto &[path, format]: sources) {
        if (const auto scaled = scaler.scale(path, format, *old); !scaled) {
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
    const QJsonObject backup{{"factor", m_backup.factor}, {"previous", m_backup.previous}, {"files", files}};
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

    if (m_backup.factor == 1.0 && !QFile::remove(backupPath)) {
        return std::unexpected(tr("Cannot delete %1").arg(backupPath));
    }
    return {};
}

double EconomyScaler::factor() const {
    return m_backup.factor;
}

double EconomyScaler::previousFactor() const {
    return m_backup.previous;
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
    backup.factor = root.value("factor").toDouble();
    backup.previous = root.value("previous").toDouble();
    if (backup.factor <= 0.0 || backup.previous <= 0.0) {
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

std::expected<void, QString> EconomyScaler::scale(const QString &path, Format format, const Backup &old) {
    QFile input(path);
    if (!input.open(QIODevice::ReadOnly)) {
        return std::unexpected(tr("Cannot read %1: %2").arg(path, input.errorString()));
    }
    const QByteArray bytes = input.readAll();

    const bool prices = format != Format::Types;
    const auto scaled = prices ? scaledPrice : scaledAmount;
    const QString key = QDir(m_server.rootPath()).relativeFilePath(path);
    const Originals known = old.files.value(key);
    Originals &originals = m_backup.files[key];
    ScaledFile file{path, prices, 0, {}, {}};
    QHash<QString, int> occurrences;
    QList<std::pair<Value, int> > replacements;

    for (const Entry &entry: parse(QString::fromLatin1(bytes), format)) {
        const QString name = entry.name.toLower();
        if (!prices && std::ranges::any_of(entry.values, [](const Value &value) { return value.number > 0; })) {
            m_spawning.insert(name);
        }
        const int occurrence = ++occurrences[name];
        const QString id = occurrence == 1 ? name : QString("%1#%2").arg(name).arg(occurrence);
        if (prices && !known.contains(id) && !m_spawning.contains(name) && std::ranges::none_of(
                entry.variants, [this](const QString &variant) { return m_spawning.contains(variant.toLower()); })) {
            continue;
        }
        ++file.total;

        const QList<int> stored = known.value(id);
        ScaledItem item{entry.name, {}, {}};
        for (qsizetype index = 0; index < entry.values.size(); ++index) {
            const Value &value = entry.values.at(index);
            const std::optional<int> candidate = index < stored.size()
                                                     ? std::optional(stored.at(index))
                                                     : std::nullopt;
            int original = value.number;
            if (candidate && (value.number == *candidate || value.number == scaled(*candidate, old.factor) ||
                              value.number == scaled(*candidate, old.previous))) {
                original = *candidate;
            } else if (prices) {
                original = scaledPrice(value.number, 1.0 / old.factor);
            }
            originals[id].append(original);
            const int target = scaled(original, m_backup.factor);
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
