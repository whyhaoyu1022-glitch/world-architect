#include "error_dialog.h"

#include <QMessageBox>

namespace world_architect::ui {

void showErrorDialog(QWidget &parent, const QString &message) {
    QMessageBox::warning(&parent, QStringLiteral("应用错误"), message);
}

} // namespace world_architect::ui
