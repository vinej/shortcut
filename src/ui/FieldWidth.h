// The width of the fields where the user enters one line of text (BUG-01).
#pragma once

class QLineEdit;

namespace ui {

// BUG-01 {
/// Makes `field` wide enough to show about 40 characters of its font without scrolling. It is a minimum: a layout can
/// still give it more.
void widenField(QLineEdit* field);
// } BUG-01

} // namespace ui
