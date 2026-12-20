// QTC-07: a file written all at once; a file changed on the disk since it was read is not overwritten without
// asking. QTC-08: a copy before each write.
#include "app/SafeFile.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

namespace {
void put(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(bytes);
}
} // namespace

class SafeFileTest : public QObject {
    Q_OBJECT
private slots:
    void writesAndReadsAgain() {
        QTemporaryDir dir;
        app::SafeFile f(dir.path() + "/list.txt");
        f.keepCopies(dir.path() + "/backups", 10);
        QString text, error;
        QVERIFY(f.read(&text, &error) && text.isEmpty()); // missing: empty
        QCOMPARE(f.write("été = summer\n", &error), app::SafeFile::Written::Done);
        QVERIFY(f.read(&text, &error));
        QCOMPARE(text, QString("été = summer\n"));
        QCOMPARE(f.write("two\n", &error), app::SafeFile::Written::Done);
        QCOMPARE(QDir(dir.path() + "/backups").entryList(QDir::Files).size(), 1);
    }

    void aFileChangedOnTheDiskIsNotOverwrittenWithoutAsking() {
        QTemporaryDir dir;
        const QString path = dir.path() + "/list.txt";
        put(path, "first\n");
        app::SafeFile f(path);
        QString text, error;
        QVERIFY(f.read(&text, &error));
        put(path, "changed by hand\n");
        QVERIFY(f.changedOnDisk());
        QCOMPARE(f.write("mine\n", &error), app::SafeFile::Written::ChangedOnDisk);
        QVERIFY(f.read(&text, &error));
        QCOMPARE(text, QString("changed by hand\n"));
        QCOMPARE(f.write("mine\n", &error, true), app::SafeFile::Written::Done);
    }

    void aFileNeverReadIsNotOverwrittenWithoutAsking() {
        QTemporaryDir dir;
        put(dir.path() + "/list.txt", "already there\n");
        app::SafeFile f(dir.path() + "/list.txt");
        QString error;
        QCOMPARE(f.write("mine\n", &error), app::SafeFile::Written::ChangedOnDisk);
    }

    void aFileThatCannotBeWrittenSaysWhy() {
        app::SafeFile f("/nowhere/at/all/list.txt");
        QString error;
        QCOMPARE(f.write("x", &error), app::SafeFile::Written::Failed);
        QVERIFY2(error.startsWith("/nowhere/at/all/list.txt"), qPrintable(error));
    }
};

QTEST_GUILESS_MAIN(SafeFileTest)
#include "SafeFileTest.moc"
