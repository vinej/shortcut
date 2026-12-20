// QTC-09: the interface in French or English, changed live; the choice kept.
#include "app/Language.h"

#include <QCoreApplication>
#include <QTemporaryDir>
#include <QTest>

class LanguageTest : public QObject {
    Q_OBJECT
private slots:
    void changedLiveAndKept() {
        QTemporaryDir dir;
        const QString settings = dir.path() + "/settings.ini";
        app::Language language(settings);
        QCOMPARE(language.chosen("en"), QString("en"));
        QVERIFY(language.apply("fr"));
        QCOMPARE(QCoreApplication::translate("ui::MainWindow", "&File"), QString("&Fichier"));
        QVERIFY(language.apply("en"));
        QCOMPARE(QCoreApplication::translate("ui::MainWindow", "&File"), QString("&File"));
        QVERIFY(!language.apply("xx"));
        QCOMPARE(app::Language(settings).chosen("fr"), QString("en"));
    }
};

QTEST_GUILESS_MAIN(LanguageTest)
#include "LanguageTest.moc"
