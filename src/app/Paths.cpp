#include "app/Paths.h"

#include <QDir>
#include <QStandardPaths>

namespace app::paths {

// QTC-13 {
QString level() { return qEnvironmentVariable("RICA_LEVEL"); }

QString dataFolder() {
    QString folder = qEnvironmentVariable("RICA_LEVEL_DATA_DIR");
    if (folder.isEmpty()) folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(folder);
    return folder;
}

QString settingsFile() {
    if (!qEnvironmentVariable("RICA_LEVEL_DATA_DIR").isEmpty()) return dataFolder() + "/settings.ini";
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(folder);
    return folder + "/settings.ini";
}
// } QTC-13

} // namespace app::paths
