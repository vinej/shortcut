#include "app/Manifest.h"

#include "app/Toml.h"

#include <QFile>
#include <QRegularExpression>

namespace app {

// QTC-01 {
namespace {

bool isVersion(const QString& v) { return QRegularExpression(R"(^\d+\.\d+\.\d+$)").match(v).hasMatch(); }
bool isPrefix(const QString& p) { return QRegularExpression("^[A-Z]{2,8}$").match(p).hasMatch(); }

QString check(const Manifest& m) {
    if (m.name.trimmed().isEmpty()) return "[program] name is empty";
    if (!isPrefix(m.prefix)) return QString("[program] prefix \"%1\": 2 to 8 uppercase letters").arg(m.prefix);
    if (!isVersion(m.version)) return QString("[program] version \"%1\": x.y.z").arg(m.version);
    if (m.templateName.isEmpty()) return "[template] name is empty";
    if (!isVersion(m.templateVersion)) return QString("[template] version \"%1\": x.y.z").arg(m.templateVersion);
    if (!isPrefix(m.templatePrefix)) return QString("[template] prefix \"%1\": 2 to 8 uppercase letters").arg(m.templatePrefix);
    return {};
}

} // namespace

Manifest Manifest::fromText(const QString& text, const QString& path, QString* error) {
    QString why;
    const Toml t = Toml::parse(text, &why);
    Manifest m;
    if (why.isEmpty()) {
        m.name = t.text("program", "name");
        m.prefix = t.text("program", "prefix");
        m.description = t.text("program", "description");
        m.version = t.text("program", "version");
        m.dataLanguage = t.text("program", "data_language");
        m.templateName = t.text("template", "name");
        m.templateVersion = t.text("template", "version");
        m.templatePrefix = t.text("template", "prefix");
        for (const QVariant& row : t.value("small_files", "exceptions").toList()) {
            const QVariantList pair = row.toList();
            if (pair.size() != 2) { why = "[small_files] exceptions: [\"path\", \"reason\"] each"; break; }
            m.sizeExceptions << qMakePair(pair[0].toString(), pair[1].toString());
        }
        if (why.isEmpty()) why = check(m);
    }
    if (error) *error = why.isEmpty() ? QString() : QString("%1: %2").arg(path, why);
    return why.isEmpty() ? m : Manifest();
}

Manifest Manifest::read(const QString& path, QString* error) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error) *error = QString("%1: %2").arg(path, f.errorString());
        return {};
    }
    return fromText(QString::fromUtf8(f.readAll()), path, error);
}
// } QTC-01

// QTC-06 {
QString Manifest::versionLine() const {
    return QString("%1 %2 (template %3 %4)").arg(name, version, templateName, templateVersion);
}
// } QTC-06

} // namespace app
