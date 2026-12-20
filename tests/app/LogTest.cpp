// QTC-04: the log: UTC time, level, category; one file per day in the data folder; the old ones removed.
#include "app/Log.h"

#include <QFile>
#include <QLoggingCategory>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

Q_LOGGING_CATEGORY(sample, "sample.part")

class LogTest : public QObject {
    Q_OBJECT
private slots:
    void aLineHasItsTimeInUtcItsLevelAndItsCategory() {
        const QString l = app::log::line(QtWarningMsg, "sample.part", "it happened");
        QVERIFY2(QRegularExpression(R"(^\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d\.\d{3}Z WARN sample\.part it happened$)").match(l).hasMatch(), qPrintable(l));
    }

    void messagesGoToTodaysFileAndOldFilesAreRemoved() {
        QTemporaryDir dir;
        QFile old(dir.path() + "/smp-2001-01-01.log");
        QVERIFY(old.open(QIODevice::WriteOnly));
        old.close();
        app::log::install(dir.path(), "smp", 7);
        QVERIFY(!QFile::exists(old.fileName()));
        qCWarning(sample) << "an error leaves its trace";
        qInstallMessageHandler(nullptr);
        QFile f(app::log::file());
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.readAll().contains("WARN sample.part an error leaves its trace"));
    }
};

QTEST_GUILESS_MAIN(LogTest)
#include "LogTest.moc"
