// QTC-01: the reader of the manifest's TOML: tables, strings, numbers, arrays on several lines, inline tables,
// comments; an error says its line.
#include "app/Toml.h"

#include <QTest>

class TomlTest : public QObject {
    Q_OBJECT
private slots:
    void readsWhatTheManifestUses() {
        QString error;
        const auto t = app::Toml::parse("top = 1\n# a comment\n[program]\nname = \"Sample # not a comment\" # one\n"
                                        "keep = 10\non = true\n[branches]\nrun = [\n  \"a\",\n  'b', # two\n]\n"
                                        "rows = [[\"x\", \"y\"]]\nprepare = [{ when = \"w\", run = \"r\" }]\n",
                                        &error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(t.value("", "top").toLongLong(), 1);
        QCOMPARE(t.text("program", "name"), QString("Sample # not a comment"));
        QCOMPARE(t.value("program", "keep").toLongLong(), 10);
        QCOMPARE(t.value("program", "on").toBool(), true);
        QCOMPARE(t.value("branches", "run").toStringList(), QStringList({"a", "b"}));
        QCOMPARE(t.value("branches", "rows").toList().first().toStringList(), QStringList({"x", "y"}));
        QCOMPARE(t.value("branches", "prepare").toList().first().toMap().value("run").toString(), QString("r"));
        QVERIFY(t.hasTable("branches") && !t.hasTable("other"));
    }

    void anErrorSaysItsLine() {
        QString error;
        app::Toml::parse("[program]\nname = \"open\n", &error);
        QVERIFY2(error.startsWith("line 2:"), qPrintable(error));
        app::Toml::parse("a = \"1\" b = 2\n", &error);
        QVERIFY2(error.contains("one key = value per line"), qPrintable(error));
    }
};

QTEST_GUILESS_MAIN(TomlTest)
#include "TomlTest.moc"
