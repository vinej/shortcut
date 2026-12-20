// QTC-08 { before each save, a dated copy of the data file in the data folder; the last ones are kept. } QTC-08
#pragma once

#include <QString>

namespace app::backups {

/// Copies `file` into `folder` as <name>-<UTC date and time>.<ext>; keeps the last `keep` copies of that file.
/// Nothing to copy when the file does not exist yet. False, with `error`, when the copy failed.
bool keep(const QString& file, const QString& folder, int keep, QString* error);

} // namespace app::backups
