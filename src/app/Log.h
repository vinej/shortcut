// QTC-04 { the program's log: each line with its time in UTC, its level and its category (Qt's message handler),
// in a file of its data folder, one per day, kept for a few days; on the error output too. } QTC-04
#pragma once

#include <QString>

namespace app::log {

/// From now on, Qt's messages go to `folder`/`stem`-YYYY-MM-DD.log; the files older than `keepDays` are removed.
void install(const QString& folder, const QString& stem, int keepDays = 7);
/// The file of today, once installed.
QString file();
/// One line as the log writes it.
QString line(QtMsgType type, const QString& category, const QString& message);

} // namespace app::log
