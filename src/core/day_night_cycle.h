#pragma once

#include <QString>
#include <expected>

class DayNightCycle {
public:
    /// Parses both durations into minutes, divides 720 in-game minutes by them and checks that both accelerations are between 0.1 and 64.
    static std::expected<DayNightCycle, QString> fromDurations(const QString &day, const QString &night);

    double timeAcceleration() const;
    double nightTimeAcceleration() const;

private:
    DayNightCycle(double timeAcceleration, double nightTimeAcceleration);

    /// Sums all "<number>h" and "<number>min" parts of the input and returns the total in minutes.
    static std::expected<double, QString> parseMinutes(const QString &input);

    double m_timeAcceleration;
    double m_nightTimeAcceleration;
};
