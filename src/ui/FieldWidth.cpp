#include "ui/FieldWidth.h"

#include <QFontMetrics>
#include <QLineEdit>

namespace ui {

// BUG-01 {
// the size hint already holds the frame and the margins of the style: the 40 characters are added to it
void widenField(QLineEdit* field) {
    const int characters = field->fontMetrics().horizontalAdvance(QString(40, QLatin1Char('n')));
    field->setMinimumWidth(field->sizeHint().width() + characters);
}
// } BUG-01

} // namespace ui
