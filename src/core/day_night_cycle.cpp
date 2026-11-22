#include "day_night_cycle.h"

#include <QFile>
#include <QRegularExpression>
#include <QSaveFile>

namespace {
    constexpr double PhaseMinutes = 720.0;
    constexpr double MinAcceleration = 0.1;
    constexpr double MaxAcceleration = 64.0;
}

std::expected<DayNightCycle, QString> DayNightCycle::fromDurations(const QString &day, const QString &night) {
    const auto dayMinutes = parseMinutes(day);
    if (!dayMinutes) {
        return std::unexpected(dayMinutes.error());
    }

    const auto nightMinutes = parseMinutes(night);
    if (!nightMinutes) {
        return std::unexpected(nightMinutes.error());
    }

    const double timeAcceleration = PhaseMinutes / *dayMinutes;
    const double nightTimeAcceleration = (PhaseMinutes / *nightMinutes) / timeAcceleration;

    if (timeAcceleration < MinAcceleration || timeAcceleration > MaxAcceleration) {
        return std::unexpected(tr("Time acceleration must be between 0.1 and 64, got %1").arg(timeAcceleration));
    }

    if (nightTimeAcceleration < MinAcceleration || nightTimeAcceleration > MaxAcceleration) {
        return std::unexpected(
            tr("Night time acceleration must be between 0.1 and 64, got %1").arg(nightTimeAcceleration));
    }

    return DayNightCycle(timeAcceleration, nightTimeAcceleration);
}

double DayNightCycle::timeAcceleration() const {
    return m_timeAcceleration;
}

double DayNightCycle::nightTimeAcceleration() const {
    return m_nightTimeAcceleration;
}

std::expected<void, QString> DayNightCycle::writeTo(const QString &configPath) const {
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(tr("Cannot read %1: %2").arg(configPath, file.errorString()));
    }
    QString content = QString::fromUtf8(file.readAll());
    file.close();

    setValue(content, "serverTimeAcceleration", m_timeAcceleration);
    setValue(content, "serverNightTimeAcceleration", m_nightTimeAcceleration);

    QSaveFile output(configPath);
    if (!output.open(QIODevice::WriteOnly)) {
        return std::unexpected(tr("Cannot write %1: %2").arg(configPath, output.errorString()));
    }
    output.write(content.toUtf8());
    if (!output.commit()) {
        return std::unexpected(tr("Cannot save %1: %2").arg(configPath, output.errorString()));
    }

    return {};
}

std::optional<double> DayNightCycle::currentValue(const QString &configPath, const QString &key) {
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }
    const QRegularExpression line(
        QString(R"(^[ \t]*%1[ \t]*=[ \t]*([0-9.]+)[ \t]*;)").arg(QRegularExpression::escape(key)),
        QRegularExpression::MultilineOption);
    const QRegularExpressionMatch match = line.match(QString::fromUtf8(file.readAll()));
    bool valid = false;
    const double value = match.hasMatch() ? match.captured(1).toDouble(&valid) : 0.0;
    return valid ? std::optional<double>(value) : std::nullopt;
}

DayNightCycle::DayNightCycle(double timeAcceleration, double nightTimeAcceleration)
    : m_timeAcceleration(timeAcceleration), m_nightTimeAcceleration(nightTimeAcceleration) {
}

std::expected<double, QString> DayNightCycle::parseMinutes(const QString &input) {
    static const QRegularExpression format(R"(^\s*(\d+(\.\d+)?\s*(h|min)\s*)+$)");
    static const QRegularExpression part(R"((\d+(?:\.\d+)?)\s*(h|min))");

    if (!format.match(input).hasMatch()) {
        return std::unexpected(tr("Invalid duration \"%1\", expected e.g. 8h, 10min or 1h30min").arg(input));
    }

    double minutes = 0.0;
    for (const QRegularExpressionMatch &match: part.globalMatch(input)) {
        const double value = match.captured(1).toDouble();
        minutes += match.captured(2) == u"h" ? value * 60.0 : value;
    }

    if (minutes <= 0.0) {
        return std::unexpected(tr("Duration must be greater than zero, got \"%1\"").arg(input));
    }

    return minutes;
}

void DayNightCycle::setValue(QString &content, const QString &key, double value) {
    const QRegularExpression line(
        QString(R"(^([ \t]*%1[ \t]*=[ \t]*)[^;\r\n]*;)").arg(key),
        QRegularExpression::MultilineOption);

    const QString number = QString::number(value);

    if (line.match(content).hasMatch()) {
        content.replace(line, QString(R"(\1%1;)").arg(number));
        return;
    }

    const QString newline = content.contains("\r\n") ? "\r\n" : "\n";
    if (!content.isEmpty() && !content.endsWith('\n')) {
        content += newline;
    }
    content += QString("%1 = %2;").arg(key, number) + newline;
}
