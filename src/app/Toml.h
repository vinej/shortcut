// QTC-01 { a reader of the TOML the manifest is written in: [tables], key = value, where a value is a string, a
// number, true or false, an array (on several lines too) or an inline table; # starts a comment. Each table is a
// QVariantMap; a string is a QString, an array a QVariantList. } QTC-01
#pragma once

#include <QString>
#include <QVariantMap>

namespace app {

class Toml {
public:
    /// Reads `text`; on an error, `error` says where (its line) and what.
    static Toml parse(const QString& text, QString* error);

    /// The value of `key` in `[table]` (an empty table: the keys before the first table), or an invalid QVariant.
    QVariant value(const QString& table, const QString& key) const;
    QString text(const QString& table, const QString& key) const;
    bool hasTable(const QString& table) const;

private:
    QMap<QString, QVariantMap> tables_;
    friend class TomlParser;
};

} // namespace app
