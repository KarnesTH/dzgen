#pragma once

#include <QCoreApplication>
#include <QString>
#include <expected>

class DayNightCycle {
    Q_DECLARE_TR_FUNCTIONS(DayNightCycle)

public:
    /// Parses both durations into minutes, divides 720 in-game minutes by them and checks that both accelerations are between 0.1 and 64.
    static std::expected<DayNightCycle, QString> fromDurations(const QString &day, const QString &night);

    double timeAcceleration() const;

    double nightTimeAcceleration() const;

    /// Replaces the values of serverTimeAcceleration and serverNightTimeAcceleration in the given config file, appends missing entries at the end and saves the file atomically.
    std::expected<void, QString> writeTo(const QString &configPath) const;

private:
    DayNightCycle(double timeAcceleration, double nightTimeAcceleration);

    /// Sums all "<number>h" and "<number>min" parts of the input and returns the total in minutes.
    static std::expected<double, QString> parseMinutes(const QString &input);

    /// Replaces the value of an uncommented "key = value;" line and keeps indentation, spacing and trailing comments. Appends the entry if no such line exists.
    static void setValue(QString &content, const QString &key, double value);

    double m_timeAcceleration;
    double m_nightTimeAcceleration;
};
