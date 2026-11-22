#pragma once

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>
#include <expected>

class InstalledMod {
    Q_DECLARE_TR_FUNCTIONS(InstalledMod)

public:
    /// Lists every mod folder in the root path: folders named only by ASCII digits (workshop ids) or starting with
    /// `@`, that contain an `addons` folder (any case). Reads name and type from mod.cpp and name and published id
    /// from meta.cpp. Sorted by folder name.
    static std::expected<QList<InstalledMod>, QString> scan(const QString &rootPath);

    /// Reads one mod folder as `scan` does, without checking the folder name.
    static InstalledMod read(const QString &folderPath);

    QString folder() const;

    /// Name from mod.cpp, otherwise from meta.cpp, otherwise the folder name.
    QString name() const;

    /// Name from meta.cpp (the workshop item name), empty when missing.
    QString workshopName() const;

    /// Published id from meta.cpp, otherwise the folder name when it consists of digits, otherwise empty.
    QString workshopId() const;

    /// True when mod.cpp declares `type = "servermod";`.
    bool serverMod() const;

    /// True when the wildcard pattern (* and ?, case-insensitive) matches the folder, the name, the workshop name or
    /// the workshop id as a whole.
    bool matches(const QString &pattern) const;

private:
    InstalledMod() = default;

    /// Returns the quoted or plain value of the first uncommented `key = value;` line, empty when missing.
    static QString value(const QString &content, const QString &key);

    QString m_folder;
    QString m_name;
    QString m_workshopName;
    QString m_workshopId;
    bool m_serverMod = false;
};
