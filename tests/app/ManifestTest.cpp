// QTC-01: the manifest checked, an error names the file and the field; QTC-06: the version line; QTC-03: the size
// exceptions read.
#include "app/Manifest.h"

#include <QTest>

namespace {
const QString good = "[program]\nname = \"Sample\"\nprefix = \"SMP\"\nversion = \"1.2.3\"\ndata_language = \"fr\"\n"
                     "[template]\nname = \"qt-cpp\"\nversion = \"0.1.0\"\nprefix = \"QTC\"\n"
                     "[small_files]\nexceptions = [[\"src/big.cpp\", \"a table\"]]\n";
}

class ManifestTest : public QObject {
    Q_OBJECT
private slots:
    void aGoodManifestReads() {
        QString error;
        const auto m = app::Manifest::fromText(good, "program.toml", &error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(m.prefix, QString("SMP"));
        QCOMPARE(m.dataLanguage, QString("fr"));
        QCOMPARE(m.versionLine(), QString("Sample 1.2.3 (template qt-cpp 0.1.0)"));
        QCOMPARE(m.sizeExceptions.size(), 1);
        QCOMPARE(m.sizeExceptions.first().first, QString("src/big.cpp"));
    }

    void aFaultyManifestNamesTheFileAndTheField() {
        QString error;
        app::Manifest::fromText(QString(good).replace("\"SMP\"", "\"smp-1\""), "program.toml", &error);
        QVERIFY2(error.startsWith("program.toml: [program] prefix"), qPrintable(error));
        app::Manifest::fromText(QString(good).replace("1.2.3", "one"), "program.toml", &error);
        QVERIFY2(error.contains("[program] version"), qPrintable(error));
        app::Manifest::read("/nowhere/program.toml", &error);
        QVERIFY2(error.startsWith("/nowhere/program.toml"), qPrintable(error));
    }

    void theManifestOfTheProgramIsBuiltIn() {
        QString error;
        const auto m = app::Manifest::read(":/program.toml", &error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(m.templateName, QString("qt-cpp"));
    }
};

QTEST_GUILESS_MAIN(ManifestTest)
#include "ManifestTest.moc"
