#include "app/Language.h"

#include <QCoreApplication>
#include <QSettings>

namespace app {

// QTC-09 {
Language::Language(QString settingsFile, QObject* parent) : QObject(parent), settingsFile_(std::move(settingsFile)) {}

QStringList Language::available() { return {"en", "fr"}; }

QString Language::chosen(const QString& fallback) const {
    const QString code = QSettings(settingsFile_, QSettings::IniFormat).value("display_language").toString();
    return available().contains(code) ? code : fallback;
}

bool Language::apply(const QString& code) {
    if (!available().contains(code)) return false;
    QCoreApplication::removeTranslator(&translator_);
    if (code != "en") {
        if (!translator_.load(QString(":/i18n/app_%1.qm").arg(code))) return false;
        QCoreApplication::installTranslator(&translator_);
    }
    current_ = code;
    QSettings(settingsFile_, QSettings::IniFormat).setValue("display_language", code);
    return true;
}
// } QTC-09

} // namespace app
