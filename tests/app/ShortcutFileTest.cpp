// REQ-02: a shortcut file is read line by line (shortcut, comment, empty line) and saved with its comments, its
// empty lines and the order of its lines kept. REQ-03: a new file starts with its description as comment lines.
// REQ-07: a comment line added where asked, its # written by the program. REQ-06: a shortcut added once it follows
// the JYVUX rules. REQ-09: a shortcut removed, the other lines kept. REQ-05: the first line of a file breaking the
// JYVUX rules, with its number.
#include "app/ShortcutFile.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using app::ShortcutFile;

class ShortcutFileTest : public QObject {
    Q_OBJECT
private slots:
    // REQ-02 {
    void readsShortcutsCommentsAndEmptyLines() {
        const auto file = ShortcutFile::parse("# my keys\n\nterm = alacritty\n  browser   =  firefox --new  \n");
        const auto& lines = file.lines();
        QCOMPARE(lines.size(), 4);
        QCOMPARE(lines[0].kind, ShortcutFile::Kind::Comment);
        QCOMPARE(lines[1].kind, ShortcutFile::Kind::Empty);
        QCOMPARE(lines[2].kind, ShortcutFile::Kind::Shortcut);
        QCOMPARE(lines[2].name, QString("term"));
        QCOMPARE(lines[2].action, QString("alacritty"));
        QCOMPARE(lines[3].name, QString("browser"));
        QCOMPARE(lines[3].action, QString("firefox --new"));
    }

    void aLineStartingWithHashIsACommentEvenWhenItLooksLikeAShortcut() {
        const auto file = ShortcutFile::parse("#term = alacritty\n# a = b\n");
        QCOMPARE(file.lines()[0].kind, ShortcutFile::Kind::Comment);
        QCOMPARE(file.lines()[1].kind, ShortcutFile::Kind::Comment);
        QVERIFY(file.lines()[0].name.isEmpty());
    }

    void anActionMayHoldAnEqualSign() {
        const auto file = ShortcutFile::parse("run = env A=1 prog");
        QCOMPARE(file.lines()[0].name, QString("run"));
        QCOMPARE(file.lines()[0].action, QString("env A=1 prog"));
    }

    void savingKeepsCommentsEmptyLinesAndOrder() {
        const QString text = "# head\n\nb = two\n# a = one\n\n   \na = one\nnot a shortcut\n";
        QCOMPARE(ShortcutFile::parse(text).text(), text);
        QCOMPARE(ShortcutFile::parse("x = y").text(), QString("x = y")); // no end of line kept as is
        QCOMPARE(ShortcutFile::parse("").text(), QString());
    }

    void anEditedShortcutIsWrittenNameEqualsAction() {
        auto file = ShortcutFile::parse("# c\n  a=1\n\nb = 2\n");
        file.setShortcut(1, " a ", " 10 ");
        QCOMPARE(file.text(), QString("# c\na = 10\n\nb = 2\n"));
    }

    void readsAndWritesUtf8ThroughSafeFile() {
        QTemporaryDir dir;
        const QString path = dir.path() + "/shortcuts.conf";
        {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QString("# clés\nété = ouvrir « été »\n").toUtf8());
        }
        app::SafeFile safe(path);
        ShortcutFile file;
        QString error;
        QVERIFY(file.read(safe, &error));
        QCOMPARE(file.lines()[1].name, QString("été"));
        QCOMPARE(file.lines()[1].action, QString("ouvrir « été »"));
        file.setShortcut(1, "été", "fermer");
        QCOMPARE(file.write(safe, &error), app::SafeFile::Written::Done);
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(f.readAll()), QString("# clés\nété = fermer\n"));
    }
    // } REQ-02

    // REQ-03 {
    void aNewFileStartsWithItsDescriptionAsCommentLines() {
        const auto file = ShortcutFile::withDescription("My keys\n\nfor the desktop = all\r\n");
        QCOMPARE(file.text(), QString("# My keys\n#\n# for the desktop = all\n"));
        QCOMPARE(file.lines().size(), 3);
        for (const auto& line : file.lines()) QCOMPARE(line.kind, ShortcutFile::Kind::Comment);
    }

    void anEmptyDescriptionGivesAnEmptyFile() {
        QVERIFY(ShortcutFile::withDescription("  \n").lines().isEmpty());
        QCOMPARE(ShortcutFile::withDescription("").text(), QString());
    }
    // } REQ-03

    // REQ-07 {
    void aCommentIsInsertedWithItsHash() {
        auto file = ShortcutFile::parse("term = alacritty\nmail = thunderbird");
        file.insertComment(1, "my mail");
        file.insertComment(3, "");
        file.insertComment(0, "two\r\nlines");
        QCOMPARE(file.text(), QString("# two lines\nterm = alacritty\n# my mail\nmail = thunderbird\n#"));
        QCOMPARE(file.lines()[2].kind, ShortcutFile::Kind::Comment);
    }

    void aCommentInAnEmptyFileEndsWithANewline() {
        ShortcutFile file;
        file.insertComment(0, "my keys");
        QCOMPARE(file.text(), QString("# my keys\n"));
    }
    // } REQ-07

    // REQ-06 {
    void checkRefusesWhatBreaksTheRules() {
        using P = ShortcutFile::Problem;
        QCOMPARE(ShortcutFile::check("term", "alacritty"), P::None);
        QCOMPARE(ShortcutFile::check("calc", "echo 1+1=2"), P::None); // an action may hold =
        QCOMPARE(ShortcutFile::check("  ", "alacritty"), P::EmptyName);
        QCOMPARE(ShortcutFile::check(" #term", "alacritty"), P::NameStartsWithHash);
        QCOMPARE(ShortcutFile::check("a=b", "alacritty"), P::NameHasEqualSign);
        QCOMPARE(ShortcutFile::check("term", "  "), P::EmptyAction);
        QCOMPARE(ShortcutFile::check("term", "one\ntwo"), P::LineBreak);
        QCOMPARE(ShortcutFile::check("te\rrm", "alacritty"), P::LineBreak);
        QCOMPARE(ShortcutFile::check("my term", "alacritty"), P::NameHasSpace); // REQ-05
        QCOMPARE(ShortcutFile::check("term", "a\tb"), P::HasTab);              // REQ-05
    }

    void aShortcutIsInsertedAndReadsBackTheSame() {
        auto file = ShortcutFile::parse("# keys\nterm = alacritty");
        file.insertShortcut(1, " mail ", " thunderbird ");
        file.insertShortcut(9, "calc", "echo 1+1=2");
        QCOMPARE(file.text(), QString("# keys\nmail = thunderbird\nterm = alacritty\ncalc = echo 1+1=2"));
        const auto back = ShortcutFile::parse(file.text());
        QCOMPARE(back.lines()[1].kind, ShortcutFile::Kind::Shortcut);
        QCOMPARE(back.lines()[1].name, QString("mail"));
        QCOMPARE(back.lines()[3].action, QString("echo 1+1=2"));
        ShortcutFile empty;
        empty.insertShortcut(0, "term", "alacritty");
        QCOMPARE(empty.text(), QString("term = alacritty\n"));
    }
    // } REQ-06

    // REQ-09 {
    void aShortcutIsRemovedTheOtherLinesKept() {
        app::ShortcutFile file = app::ShortcutFile::parse("# keys\nterm = xterm\n\nmail=thunderbird\n");
        QVERIFY(!file.removeShortcut(0)); // a comment
        QVERIFY(!file.removeShortcut(2)); // an empty line
        QVERIFY(!file.removeShortcut(4));
        QVERIFY(!file.removeShortcut(-1));
        QVERIFY(file.removeShortcut(1));
        QCOMPARE(file.text(), QString("# keys\n\nmail=thunderbird\n"));
    }

    void theLastShortcutRemovedLeavesAnEmptyFile() {
        app::ShortcutFile file = app::ShortcutFile::parse("term = xterm\n");
        QVERIFY(file.removeShortcut(0));
        QVERIFY(file.lines().isEmpty());
        QCOMPARE(file.text(), QString());
    }
    // } REQ-09

    // REQ-12 {
    void aCommentOrAShortcutIsRemovedTheOtherLinesKept() {
        app::ShortcutFile file = app::ShortcutFile::parse("# keys\nterm = xterm\n\nmail=thunderbird\n");
        QVERIFY(!file.removeLine(2)); // an empty line
        QVERIFY(!file.removeLine(4));
        QVERIFY(!file.removeLine(-1));
        QVERIFY(file.removeLine(0)); // a comment
        QCOMPARE(file.text(), QString("term = xterm\n\nmail=thunderbird\n"));
        QVERIFY(file.removeLine(0)); // a shortcut
        QCOMPARE(file.text(), QString("\nmail=thunderbird\n"));
        app::ShortcutFile alone = app::ShortcutFile::parse("# only\n");
        QVERIFY(alone.removeLine(0));
        QCOMPARE(alone.text(), QString());
    }
    // } REQ-12

    // REQ-05 {
    void aFileFollowingTheRulesHasNoError() {
        const auto file = ShortcutFile::parse("# my keys\n\n   \nterm = alacritty\nmail=thunderbird\n  calc =  echo 1+1=2  \n"
                                              "#not a = rule\n");
        QCOMPARE(file.firstError().line, qsizetype(0));
        QCOMPARE(file.firstError().problem, ShortcutFile::Problem::None);
        QCOMPARE(ShortcutFile().firstError().problem, ShortcutFile::Problem::None);
    }

    void theFirstLineBreakingTheRulesIsGivenWithItsNumber() {
        using P = ShortcutFile::Problem;
        const auto error = [](const char* text) { return ShortcutFile::parse(text).firstError(); };
        QCOMPARE(error("# keys\nterm = alacritty\nnot a shortcut\nx\n").line, qsizetype(3));
        QCOMPARE(error("# keys\nterm = alacritty\nnot a shortcut\n").problem, P::NoEqualSign);
        QCOMPARE(error("a = b\n = alacritty\n").problem, P::EmptyName);
        QCOMPARE(error("a = b\n = alacritty\n").line, qsizetype(2));
        QCOMPARE(error("my term = alacritty\n").problem, P::NameHasSpace);
        QCOMPARE(error("term =   \n").problem, P::EmptyAction);
        QCOMPARE(error("term = a\tb\n").problem, P::HasTab);
        QCOMPARE(error("term = ab\t\n").problem, P::HasTab);
        QCOMPARE(error("term = alacritty\r\n").problem, P::LineBreak);
        QCOMPARE(error(" #term = alacritty\n").problem, P::NameStartsWithHash);
        QCOMPARE(error("a = 1\na = 2\n").problem, P::None); // a name given twice is no rule broken
    }
    // } REQ-05
};

QTEST_GUILESS_MAIN(ShortcutFileTest)
#include "ShortcutFileTest.moc"
