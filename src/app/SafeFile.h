// QTC-07 { a data file written all at once (QSaveFile), never half written; a file changed on the disk since it was
// read is not overwritten without asking. } QTC-07
#pragma once

#include <QByteArray>
#include <QString>

namespace app {

class SafeFile {
public:
    enum class Written { Done, ChangedOnDisk, Failed };

    explicit SafeFile(QString path);
    /// QTC-08: before each write, a dated copy in `folder`, the last `keep` kept.
    void keepCopies(const QString& folder, int keep);

    /// Reads the file (a missing file reads empty) and remembers what it held.
    bool read(QString* text, QString* error);
    /// Writes `text` all at once; refused (ChangedOnDisk) when the file changed since it was read, unless `force`.
    Written write(const QString& text, QString* error, bool force = false);
    /// Whether the file on the disk is no longer what was last read or written.
    bool changedOnDisk() const;
    QString path() const { return path_; }

private:
    QString path_;
    QString copies_;
    int keep_ = 0;
    QByteArray known_;
};

} // namespace app
