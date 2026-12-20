#include "app/Errors.h"

#include <QLoggingCategory>
#include <QMessageBox>

namespace app {

// QTC-05 {
Q_LOGGING_CATEGORY(errors, "program.error")

void showError(QWidget* parent, const QString& message, const QString& detail) {
    qCCritical(errors).noquote() << message << "|" << detail;
    auto* box = new QMessageBox(QMessageBox::Warning, QObject::tr("Error"), message, QMessageBox::Ok, parent);
    box->setObjectName("error");
    box->setDetailedText(detail);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
}
// } QTC-05

} // namespace app
