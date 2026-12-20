// QTC-13: a level RICA launches works in the data folder it is given, its settings there too; production in the
// user's standard places.
#include "app/Paths.h"

#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class PathsTest : public QObject {
    Q_OBJECT
private slots:
    void aLevelWorksInItsOwnFolder() {
        QTemporaryDir dir;
        qputenv("RICA_LEVEL", "one");
        qputenv("RICA_LEVEL_DATA_DIR", (dir.path() + "/levels/one").toUtf8());
        QCOMPARE(app::paths::level(), QString("one"));
        QCOMPARE(app::paths::dataFolder(), dir.path() + "/levels/one");
        QVERIFY(QFileInfo(dir.path() + "/levels/one").isDir());
        QCOMPARE(app::paths::settingsFile(), dir.path() + "/levels/one/settings.ini");
    }

    void productionUsesTheStandardPlaces() {
        qunsetenv("RICA_LEVEL");
        qunsetenv("RICA_LEVEL_DATA_DIR");
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(app::paths::level().isEmpty());
        QCOMPARE(app::paths::dataFolder(), QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
        QVERIFY(app::paths::settingsFile().startsWith(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)));
    }
};

QTEST_GUILESS_MAIN(PathsTest)
#include "PathsTest.moc"
