#include "app/Toml.h"

#include <QVariantList>

namespace app {

// QTC-01 {
class TomlParser {
public:
    explicit TomlParser(const QString& text) : s_(text) {}

    bool run(Toml& out, QString* error) {
        QString table;
        while (skipBlank(true), i_ < s_.size()) {
            if (s_[i_] == '[') {
                ++i_;
                table = key();
                skipBlank(false);
                if (!take(']')) return fail(error, "a table's name ends with ]");
                out.tables_[table];
            } else {
                const QString k = key();
                if (k.isEmpty()) return fail(error, "a key is expected");
                skipBlank(false);
                if (!take('=')) return fail(error, QString("= is expected after %1").arg(k));
                QVariant v;
                if (!value(v)) return fail(error, QString("the value of %1 cannot be read").arg(k));
                out.tables_[table].insert(k, v);
            }
            skipBlank(false);
            if (i_ < s_.size() && s_[i_] != '\n') return fail(error, "one key = value per line");
        }
        return true;
    }

private:
    const QString& s_;
    qsizetype i_ = 0;

    bool fail(QString* error, const QString& what) const {
        if (error) *error = QString("line %1: %2").arg(s_.left(i_).count('\n') + 1).arg(what);
        return false;
    }
    bool take(QChar c) {
        if (i_ < s_.size() && s_[i_] == c) { ++i_; return true; }
        return false;
    }
    /// Spaces and comments; `lines`: the ends of lines too.
    void skipBlank(bool lines) {
        while (i_ < s_.size()) {
            const QChar c = s_[i_];
            if (c == '#') { while (i_ < s_.size() && s_[i_] != '\n') ++i_; }
            else if (c == ' ' || c == '\t' || c == '\r' || (lines && c == '\n')) ++i_;
            else return;
        }
    }
    QString key() {
        skipBlank(false);
        if (i_ < s_.size() && s_[i_] == '"') { QString k; return string(k) ? k : QString(); }
        const qsizetype from = i_;
        while (i_ < s_.size() && (s_[i_].isLetterOrNumber() || s_[i_] == '_' || s_[i_] == '-' || s_[i_] == '.')) ++i_;
        return s_.mid(from, i_ - from);
    }
    bool string(QString& out) {
        const QChar quote = s_[i_++];
        while (i_ < s_.size() && s_[i_] != quote && s_[i_] != '\n') {
            QChar c = s_[i_++];
            if (quote == '"' && c == '\\' && i_ < s_.size()) {
                const QChar e = s_[i_++];
                c = e == 'n' ? QChar('\n') : e == 't' ? QChar('\t') : e;
            }
            out += c;
        }
        return take(quote);
    }
    bool value(QVariant& out) {
        skipBlank(false);
        if (i_ >= s_.size()) return false;
        const QChar c = s_[i_];
        if (c == '"' || c == '\'') { QString t; if (!string(t)) return false; out = t; return true; }
        if (c == '[') return list(out);
        if (c == '{') return inlineTable(out);
        const qsizetype from = i_;
        while (i_ < s_.size() && !QString(",]}#\n").contains(s_[i_])) ++i_;
        const QString word = s_.mid(from, i_ - from).trimmed();
        if (word == "true" || word == "false") out = word == "true";
        else if (bool ok = false; word.toLongLong(&ok), ok) out = word.toLongLong();
        else if (bool ok = false; word.toDouble(&ok), ok) out = word.toDouble();
        else return false;
        return true;
    }
    bool list(QVariant& out) {
        ++i_;
        QVariantList items;
        for (;;) {
            skipBlank(true);
            if (take(']')) break;
            QVariant v;
            if (!value(v)) return false;
            items << v;
            skipBlank(true);
            if (take(']')) break;
            if (!take(',')) return false;
        }
        out = items;
        return true;
    }
    bool inlineTable(QVariant& out) {
        ++i_;
        QVariantMap map;
        for (;;) {
            skipBlank(false);
            if (take('}')) break;
            const QString k = key();
            skipBlank(false);
            QVariant v;
            if (k.isEmpty() || !take('=') || !value(v)) return false;
            map.insert(k, v);
            skipBlank(false);
            if (take('}')) break;
            if (!take(',')) return false;
        }
        out = map;
        return true;
    }
};

Toml Toml::parse(const QString& text, QString* error) {
    Toml t;
    if (!TomlParser(text).run(t, error)) return Toml();
    if (error) error->clear();
    return t;
}

QVariant Toml::value(const QString& table, const QString& key) const { return tables_.value(table).value(key); }

QString Toml::text(const QString& table, const QString& key) const { return value(table, key).toString(); }

bool Toml::hasTable(const QString& table) const { return tables_.contains(table); }
// } QTC-01

} // namespace app
