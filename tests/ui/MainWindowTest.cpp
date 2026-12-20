// The window: every action in a menu with its shortcut (QTC-10); the About box gives the versions (QTC-06); the
// language changed live (QTC-09); a change not saved never lost without asking (QTC-11); an error shown never
// closes the window (QTC-05).
#include "app/Errors.h"
#include "app/Language.h"
#include "ui/MainWindow.h"

#include <QAction>
#include <QMenuBar>
#include <QMessageBox>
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
};

QTEST_MAIN(MainWindowTest)
#include "MainWindowTest.moc"
