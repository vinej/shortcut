// QTC-03: the code in small files: beyond 300 lines a file fails, unless the manifest lists it with its reason; an
// exception no longer needed fails too.
#include "app/Manifest.h"

#include <QDirIterator>
#include <QFile>
#include <QTest>

class FileSizeTest : public QObject {
    Q_OBJECT
private slots:
    void everyCodeFileIsSmall() {
        const QString root = SOURCE_DIR;
        QString error;
        const auto m = app::Manifest::read(root + "/program.toml", &error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QStringList excepted;
        for (const auto& e : m.sizeExceptions) excepted << e.first;
        QStringList problems;
        for (const QString folder : {"src", "tests"}) {
            QDirIterator it(root + "/" + folder, {"*.cpp", "*.h"}, QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                QFile f(it.next());
                QVERIFY(f.open(QIODevice::ReadOnly));
                const qsizetype lines = f.readAll().count('\n');
                const QString path = f.fileName().mid(root.size() + 1);
                if (lines > 300 && !excepted.contains(path)) problems << QString("%1: %2 lines").arg(path).arg(lines);
                if (lines <= 300 && excepted.contains(path)) problems << QString("%1: an exception no longer needed").arg(path);
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join("; ")));
    }
};

QTEST_GUILESS_MAIN(FileSizeTest)
#include "FileSizeTest.moc"
