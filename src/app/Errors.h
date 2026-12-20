// QTC-05 { every error is shown the same way: a message for the user, in the display language, and its detail in the
// log; showing it never closes the window. } QTC-05
#pragma once

#include <QString>

class QWidget;

namespace app {

/// Writes `detail` in the log and opens a message box over `parent` (it does not wait: the window stays usable).
void showError(QWidget* parent, const QString& message, const QString& detail);

} // namespace app
