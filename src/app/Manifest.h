// QTC-01 { the program's manifest (program.toml), read and checked at startup: an error names the file and the
// field. } QTC-01
#pragma once

#include <QList>
#include <QPair>
#include <QString>

namespace app {

struct Manifest {
    QString name;
    QString prefix;
    QString description;
    QString version;
    QString dataLanguage;
    QString templateName;
    QString templateVersion;
    QString templatePrefix;
    /// QTC-03: the code files allowed beyond 300 lines, each with its reason.
    QList<QPair<QString, QString>> sizeExceptions;

    /// Reads and checks the manifest `text` of `path`; on an error, `error` names the file and what is wrong.
    static Manifest fromText(const QString& text, const QString& path, QString* error);
    static Manifest read(const QString& path, QString* error);

    /// QTC-06: "Name 1.2.3 (template qt-cpp 0.1.0)".
    QString versionLine() const;
};

} // namespace app
