// QTC-08: before each save, a dated copy of the data file; the last ones kept.
#include "app/Backups.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

class BackupsTest : public QObject {
    Q_OBJECT
private slots:
    void theLastCopiesAreKept() {
        QTemporaryDir dir;
        const QString file = dir.path() + "/list.txt";
        QString error;
        QVERIFY(app::backups::keep(file, dir.path() + "/backups", 3, &error)); // nothing yet: nothing to copy
        QVERIFY(QDir(dir.path() + "/backups").entryList(QDir::Files).isEmpty());
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("one\n");
        f.close();
        for (int i = 0; i < 5; ++i) {
            QVERIFY2(app::backups::keep(file, dir.path() + "/backups", 3, &error), qPrintable(error));
            QThread::msleep(2);
        }
        const QStringList copies = QDir(dir.path() + "/backups").entryList(QDir::Files);
        QCOMPARE(copies.size(), 3);
        QVERIFY(copies.first().startsWith("list-") && copies.first().endsWith(".txt"));
    }
};

QTEST_GUILESS_MAIN(BackupsTest)
#include "BackupsTest.moc"
