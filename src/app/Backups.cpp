#include "app/Backups.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace app::backups {

// QTC-08 {
bool keep(const QString& file, const QString& folder, int keep, QString* error) {
    const QFileInfo source(file);
    if (!source.exists()) return true;
    QDir dir(folder);
    dir.mkpath(".");
    const QString stamp = QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmsszzz");
    const QString suffix = source.suffix().isEmpty() ? QString() : "." + source.suffix();
    const QString copy = dir.filePath(QString("%1-%2%3").arg(source.completeBaseName(), stamp, suffix));
    if (!QFile::copy(file, copy)) {
        if (error) *error = QString("the copy of %1 in %2 failed").arg(file, folder);
        return false;
    }
    QStringList copies = dir.entryList({source.completeBaseName() + "-*" + suffix}, QDir::Files, QDir::Name);
    while (copies.size() > keep) QFile::remove(dir.filePath(copies.takeFirst()));
    return true;
}
// } QTC-08

} // namespace app::backups
