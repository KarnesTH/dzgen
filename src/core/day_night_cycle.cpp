#include "day_night_cycle.h"

#include <QRegularExpression>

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
        return std::unexpected(QString("Time acceleration must be between 0.1 and 64, got %1").arg(timeAcceleration));
    }

    if (nightTimeAcceleration < MinAcceleration || nightTimeAcceleration > MaxAcceleration) {
        return std::unexpected(QString("Night time acceleration must be between 0.1 and 64, got %1").arg(nightTimeAcceleration));
    }

    return DayNightCycle(timeAcceleration, nightTimeAcceleration);
}

double DayNightCycle::timeAcceleration() const {
    return m_timeAcceleration;
}

double DayNightCycle::nightTimeAcceleration() const {
    return m_nightTimeAcceleration;
}

DayNightCycle::DayNightCycle(double timeAcceleration, double nightTimeAcceleration)
    : m_timeAcceleration(timeAcceleration), m_nightTimeAcceleration(nightTimeAcceleration) {
}

std::expected<double, QString> DayNightCycle::parseMinutes(const QString &input) {
    static const QRegularExpression format(R"(^\s*(\d+(\.\d+)?\s*(h|min)\s*)+$)");
    static const QRegularExpression part(R"((\d+(?:\.\d+)?)\s*(h|min))");

    if (!format.match(input).hasMatch()) {
        return std::unexpected(QString("Invalid duration \"%1\", expected e.g. 8h, 10min or 1h30min").arg(input));
    }

    double minutes = 0.0;
    for (const QRegularExpressionMatch &match : part.globalMatch(input)) {
        const double value = match.captured(1).toDouble();
        minutes += match.captured(2) == u"h" ? value * 60.0 : value;
    }

    if (minutes <= 0.0) {
        return std::unexpected(QString("Duration must be greater than zero, got \"%1\"").arg(input));
    }

    return minutes;
}
