// The window: every action in a menu with its shortcut (QTC-10); the About box gives the versions (QTC-06); the
// language changed live (QTC-09); a change not saved never lost without asking (QTC-11); an error shown never
// closes the window (QTC-05); a shortcut file opened shows its lines in their order (REQ-04); a new file starts with
// its description as comment lines (REQ-03); the file open saved as read, with a copy, never over a change made on
// the disk without asking (REQ-10); closing it empties the window, asking first when changes are not saved (REQ-11).
#include "app/Errors.h"
#include "app/Language.h"
#include "ui/MainWindow.h"

#include <QAction>
#include <QDir>
#include <QFile>
#include <QMenuBar>
#include <QMessageBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>

namespace {
app::Manifest sample() {
    app::Manifest m;
    m.name = "Sample";
    m.version = "1.2.3";
    m.templateName = "qt-cpp";
    m.templateVersion = "0.1.0";
    return m;
}
} // namespace

class MainWindowTest : public QObject {
    Q_OBJECT
private slots:
    void everyActionIsInAMenuWithItsShortcut() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        const auto actions = w.menuBar()->findChildren<QAction*>();
        int found = 0;
        for (QAction* a : actions) {
            if (a->menu() || a->isSeparator() || a->objectName().isEmpty()) continue;
            ++found;
            QVERIFY2(!a->shortcut().isEmpty(), qPrintable(a->objectName()));
        }
        QVERIFY(found >= 4);
    }

    void theAboutBoxGivesTheVersions() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        w.findChild<QAction*>("about")->trigger();
        auto* box = w.findChild<QMessageBox*>("about_box");
        QVERIFY(box);
        QVERIFY(box->text().contains("Sample 1.2.3 (template qt-cpp 0.1.0)"));
    }

    void theLanguageChangesLive() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        w.findChild<QAction*>("language_fr")->trigger();
        QTRY_COMPARE(w.menuBar()->actions().first()->text(), QString("&Fichier")); // Qt posts the change to the windows
        w.findChild<QAction*>("language_en")->trigger();
        QTRY_COMPARE(w.menuBar()->actions().first()->text(), QString("&File"));
    }

    void aChangeNotSavedIsNeverLostWithoutAsking() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        int asked = 0;
        bool answer = false;
        w.setAskDiscard([&] { ++asked; return answer; });
        w.show();
        QVERIFY(w.close()); // nothing to lose: not asked
        w.show();
        w.setModified(true);
        QCOMPARE(w.windowTitle(), QString("Sample *"));
        QVERIFY(!w.close());
        QVERIFY(w.isVisible());
        answer = true;
        QVERIFY(w.close());
        QCOMPARE(asked, 2);
    }

    void anErrorShownNeverClosesTheWindow() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        w.show();
        qInstallMessageHandler([](QtMsgType, const QMessageLogContext&, const QString&) {});
        app::showError(&w, "The list cannot be read.", "/x/list.txt: denied");
        qInstallMessageHandler(nullptr);
        auto* box = w.findChild<QMessageBox*>("error");
        QVERIFY(box && box->isVisible());
        QCOMPARE(box->detailedText(), QString("/x/list.txt: denied"));
        QVERIFY(w.isVisible());
    }

    // REQ-04 {
    void openingAFileShowsItsShortcutsAndCommentsInItsOrder() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        const QString path = writeFile(dir, "# my keys\nterm = alacritty\n\n# web = firefox\nmail=thunderbird\n");
        ui::MainWindow w(sample(), &language);
        w.setAskOpenPath([&] { return path; });
        w.findChild<QAction*>("open")->trigger();
        auto* table = w.findChild<QTableWidget*>("lines");
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 5);
        QCOMPARE(table->item(0, 0)->text(), QString("# my keys"));
        QCOMPARE(table->columnSpan(0, 0), 2);
        QCOMPARE(table->item(1, 0)->text(), QString("term"));
        QCOMPARE(table->item(1, 1)->text(), QString("alacritty"));
        QCOMPARE(table->item(3, 0)->text(), QString("# web = firefox")); // a comment, even when it looks like a shortcut
        QCOMPARE(table->columnSpan(3, 0), 2);
        QCOMPARE(table->item(4, 0)->text(), QString("mail"));
        QCOMPARE(table->item(4, 1)->text(), QString("thunderbird"));
        QVERIFY(!w.isModified());
    }

    void aFileThatCannotBeOpenedKeepsWhatWasOpen() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term = alacritty\n")));
        qInstallMessageHandler([](QtMsgType, const QMessageLogContext&, const QString&) {});
        QVERIFY(!w.openFile(dir.path() + "/missing.txt"));
        qInstallMessageHandler(nullptr);
        QVERIFY(w.findChild<QMessageBox*>("error"));
        auto* table = w.findChild<QTableWidget*>("lines");
        QCOMPARE(table->rowCount(), 1);
        QCOMPARE(table->item(0, 0)->text(), QString("term"));
    }

    void openingAsksBeforeLosingChanges() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        const QString path = writeFile(dir, "term = alacritty\n");
        int asked = 0, chosen = 0;
        w.setAskDiscard([&] { ++asked; return false; });
        w.setAskOpenPath([&] { ++chosen; return path; });
        w.setModified(true);
        w.findChild<QAction*>("open")->trigger();
        QCOMPARE(asked, 1);
        QCOMPARE(chosen, 0); // refused: nothing opened
        QCOMPARE(w.findChild<QTableWidget*>("lines")->rowCount(), 0);
    }
    // } REQ-04

    // REQ-03 {
    void newWritesTheDescriptionAsCommentsAndShowsTheFile() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        const QString path = dir.path() + "/new.conf";
        w.setAskDescription([] { return std::optional<QString>("My keys\nfor the desktop"); });
        w.setAskNewPath([&] { return path; });
        w.findChild<QAction*>("new")->trigger();
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(f.readAll()), QString("# My keys\n# for the desktop\n"));
        auto* table = w.findChild<QTableWidget*>("lines");
        QCOMPARE(table->rowCount(), 2);
        QCOMPARE(table->item(0, 0)->text(), QString("# My keys"));
        QCOMPARE(table->columnSpan(0, 0), 2);
        QVERIFY(!w.isModified());
    }

    void aCancelledDescriptionOrPathCreatesNothing() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        const QString path = dir.path() + "/new.conf";
        int chosen = 0;
        w.setAskDescription([] { return std::optional<QString>(); });
        w.setAskNewPath([&] { ++chosen; return path; });
        w.findChild<QAction*>("new")->trigger();
        QCOMPARE(chosen, 0);
        w.setAskDescription([] { return std::optional<QString>("My keys"); });
        w.setAskNewPath([] { return QString(); });
        w.findChild<QAction*>("new")->trigger();
        QVERIFY(!QFile::exists(path));
        QCOMPARE(w.findChild<QTableWidget*>("lines")->rowCount(), 0);
    }

    void newAsksBeforeLosingChanges() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        int asked = 0, described = 0;
        w.setAskDiscard([&] { ++asked; return false; });
        w.setAskDescription([&] { ++described; return std::optional<QString>("My keys"); });
        w.setModified(true);
        w.findChild<QAction*>("new")->trigger();
        QCOMPARE(asked, 1);
        QCOMPARE(described, 0); // refused: nothing made
        QVERIFY(w.isModified());
    }
    // } REQ-03

    // REQ-10 {
    void savingWritesTheFileAsReadKeepsACopyAndClearsTheMark() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(!w.findChild<QAction*>("save")->isEnabled()); // no file open: nothing to save
        const QByteArray text = "# my keys\nterm = alacritty\n\n# web = firefox\nmail=thunderbird";
        const QString path = writeFile(dir, text);
        w.setBackups(dir.path() + "/backups", 10);
        QVERIFY(w.openFile(path));
        QVERIFY(w.findChild<QAction*>("save")->isEnabled());
        w.setModified(true);
        w.findChild<QAction*>("save")->trigger();
        QCOMPARE(readFile(path), text); // comments, empty lines, order and the missing last newline kept
        QVERIFY(!w.isModified());
        QCOMPARE(QDir(dir.path() + "/backups").entryList(QDir::Files).size(), 1); // QTC-08
    }

    void aFileChangedOnTheDiskIsNotOverwrittenWithoutAsking() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        const QString path = writeFile(dir, "term = alacritty\n");
        QVERIFY(w.openFile(path));
        writeFile(dir, "term = kitty\n"); // changed by another program
        w.setModified(true);
        int asked = 0;
        w.setAskOverwrite([&] { ++asked; return false; });
        QVERIFY(!w.save());
        QCOMPARE(readFile(path), QByteArray("term = kitty\n"));
        QVERIFY(w.isModified());
        w.setAskOverwrite([&] { ++asked; return true; });
        QVERIFY(w.save());
        QCOMPARE(readFile(path), QByteArray("term = alacritty\n"));
        QVERIFY(!w.isModified());
        QCOMPARE(asked, 2);
    }
    // } REQ-10

    // REQ-11 {
    void closingEmptiesTheWindow() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(!w.findChild<QAction*>("close")->isEnabled()); // no file open: nothing to close
        QVERIFY(w.openFile(writeFile(dir, "term = alacritty\n")));
        QVERIFY(w.findChild<QAction*>("close")->isEnabled());
        w.findChild<QAction*>("close")->trigger();
        QCOMPARE(w.findChild<QTableWidget*>("lines")->rowCount(), 0);
        QVERIFY(w.shortcuts().lines().isEmpty());
        QVERIFY(!w.findChild<QAction*>("save")->isEnabled());
        QVERIFY(!w.findChild<QAction*>("close")->isEnabled());
    }

    void closingAsksBeforeLosingChanges() {
        QTemporaryDir dir;
        app::Language language(dir.path() + "/settings.ini");
        ui::MainWindow w(sample(), &language);
        QVERIFY(w.openFile(writeFile(dir, "term = alacritty\n")));
        w.setModified(true);
        int asked = 0;
        w.setAskDiscard([&] { ++asked; return false; });
        QVERIFY(!w.closeFile()); // refused: the file and its changes stay
        QCOMPARE(w.findChild<QTableWidget*>("lines")->rowCount(), 1);
        QVERIFY(w.isModified());
        w.setAskDiscard([&] { ++asked; return true; });
        QVERIFY(w.closeFile());
        QCOMPARE(w.findChild<QTableWidget*>("lines")->rowCount(), 0);
        QVERIFY(!w.isModified());
        QCOMPARE(asked, 2);
    }
    // } REQ-11

private:
    static QByteArray readFile(const QString& path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    static QString writeFile(const QTemporaryDir& dir, const QByteArray& text) {
        const QString path = dir.path() + "/keys.conf";
        QFile f(path);
        if (f.open(QIODevice::WriteOnly)) f.write(text);
        return path;
    }
};

QTEST_MAIN(MainWindowTest)
#include "MainWindowTest.moc"
