#include "app/Log.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <cstdio>

namespace app::log {

// QTC-04 {
namespace {
QMutex mutex;
QString current;

const char* levelOf(QtMsgType type) {
    switch (type) {
    case QtDebugMsg: return "DEBUG";
    case QtInfoMsg: return "INFO";
    case QtWarningMsg: return "WARN";
    case QtCriticalMsg: return "ERROR";
    case QtFatalMsg: return "FATAL";
    }
    return "?";
}

void handler(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    const QString text = line(type, context.category ? context.category : "default", message);
    QMutexLocker lock(&mutex);
    std::fprintf(stderr, "%s\n", qPrintable(text));
    QFile f(current);
    if (f.open(QIODevice::Append | QIODevice::Text)) f.write((text + "\n").toUtf8());
}
} // namespace

QString line(QtMsgType type, const QString& category, const QString& message) {
    const QString at = QDateTime::currentDateTimeUtc().toString("yyyy-MM-ddTHH:mm:ss.zzzZ");
    return QString("%1 %2 %3 %4").arg(at, levelOf(type), category, message);
}

void install(const QString& folder, const QString& stem, int keepDays) {
    QDir dir(folder);
    dir.mkpath(".");
    const QDate today = QDateTime::currentDateTimeUtc().date();
    for (const QFileInfo& old : dir.entryInfoList({stem + "-*.log"}, QDir::Files)) {
        const QDate day = QDate::fromString(old.completeBaseName().mid(stem.size() + 1), "yyyy-MM-dd");
        if (day.isValid() && day.daysTo(today) >= keepDays) QFile::remove(old.filePath());
    }
    {
        QMutexLocker lock(&mutex);
        current = dir.filePath(QString("%1-%2.log").arg(stem, today.toString("yyyy-MM-dd")));
    }
    qInstallMessageHandler(handler);
}

QString file() {
    QMutexLocker lock(&mutex);
    return current;
}
// } QTC-04

} // namespace app::log
