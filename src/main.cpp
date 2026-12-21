// The start: the manifest read and checked first (QTC-01); --version (QTC-06); the log (QTC-04), the language
// (QTC-09) and the data folder of the level (QTC-13); then the window.
#include "app/Language.h"
#include "app/Log.h"
#include "app/Manifest.h"
#include "app/Paths.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QMessageBox>
#include <cstdio>
#include <cstring>

int main(int argc, char* argv[]) {
    // QTC-01 {
    // an error in the manifest: a clear message, on the error output and in a dialog, then a clean stop
    QString error;
    const app::Manifest manifest = app::Manifest::read(":/program.toml", &error);
    // } QTC-01
    // QTC-06 {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--version") == 0) {
            std::printf("%s\n", qPrintable(error.isEmpty() ? manifest.versionLine() : error));
            return error.isEmpty() ? 0 : 1;
        }
    }
    // } QTC-06
    QApplication application(argc, argv);
    // QTC-01 {
    if (!error.isEmpty()) {
        std::fprintf(stderr, "%s\n", qPrintable(error));
        QMessageBox::critical(nullptr, "program.toml", error);
        return 1;
    }
    // } QTC-01
    QApplication::setApplicationName(manifest.name);
    QApplication::setApplicationVersion(manifest.version);
    app::log::install(app::paths::dataFolder() + "/logs", manifest.prefix.toLower()); // QTC-04, QTC-13
    qInfo().noquote() << "starting" << manifest.versionLine() << "level" << (app::paths::level().isEmpty() ? "production" : app::paths::level());

    app::Language language(app::paths::settingsFile()); // QTC-09 { the user's choice, or the data language }
    language.apply(language.chosen(manifest.dataLanguage)); // } QTC-09
    ui::MainWindow window(manifest, &language);
    window.setBackups(app::paths::dataFolder() + "/backups", 10); // REQ-10, QTC-08: before each save, a dated copy
    window.show();
    return QApplication::exec();
}
