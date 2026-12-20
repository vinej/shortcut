#include "app/SafeFile.h"

#include "app/Backups.h"

#include <QCryptographicHash>
#include <QFile>
#include <QSaveFile>

namespace app {

// QTC-07 {
namespace {
QByteArray stampOf(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QByteArray("missing");
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}
} // namespace

SafeFile::SafeFile(QString path) : path_(std::move(path)) {}

void SafeFile::keepCopies(const QString& folder, int keep) {
    copies_ = folder;
    keep_ = keep;
}

bool SafeFile::read(QString* text, QString* error) {
    QFile f(path_);
    if (!f.exists()) {
        text->clear();
        known_ = stampOf(path_);
        return true;
    }
    if (!f.open(QIODevice::ReadOnly)) {
        if (error) *error = QString("%1: %2").arg(path_, f.errorString());
        return false;
    }
    const QByteArray bytes = f.readAll();
    *text = QString::fromUtf8(bytes);
    known_ = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256);
    return true;
}

bool SafeFile::changedOnDisk() const { return stampOf(path_) != known_; }

SafeFile::Written SafeFile::write(const QString& text, QString* error, bool force) {
    // Never read: only a file that does not exist yet is written without asking.
    const bool changed = known_.isEmpty() ? QFile::exists(path_) : changedOnDisk();
    if (!force && changed) return Written::ChangedOnDisk;
    if (!copies_.isEmpty() && !backups::keep(path_, copies_, keep_, error)) return Written::Failed; // QTC-08
    QSaveFile f(path_);
    const QByteArray bytes = text.toUtf8();
    if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size() || !f.commit()) {
        if (error) *error = QString("%1: %2").arg(path_, f.errorString());
        return Written::Failed;
    }
    known_ = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256);
    return Written::Done;
}
// } QTC-07

} // namespace app
