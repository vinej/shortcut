// QTC-09 { the display language: the texts of the interface translated with Qt's tools, French and English at least;
// changed live, the user's choice kept. The data are never translated. } QTC-09
#pragma once

#include <QObject>
#include <QStringList>
#include <QTranslator>

namespace app {

class Language : public QObject {
    Q_OBJECT
public:
    /// `settingsFile`: where the choice is kept.
    explicit Language(QString settingsFile, QObject* parent = nullptr);

    /// The languages offered: their codes, English first (the texts of the code are in English).
    static QStringList available();
    /// The language chosen, or `fallback` when none was.
    QString chosen(const QString& fallback) const;
    /// Shows the interface in `code` now (the widgets receive QEvent::LanguageChange) and keeps the choice.
    bool apply(const QString& code);
    QString current() const { return current_; }

private:
    QString settingsFile_;
    QString current_ = "en";
    QTranslator translator_;
};

} // namespace app
