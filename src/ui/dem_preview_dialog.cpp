#include "dem_preview_dialog.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>

namespace world_architect::ui {

bool confirmDemPreview(QWidget &parent, const DemPreview &preview) {
    QDialog dialog(&parent);
    dialog.setObjectName(QStringLiteral("demPreviewDialog"));
    dialog.setWindowTitle(QStringLiteral("DEM 导入预览"));
    QFormLayout form(&dialog);

    QLabel dimensions(QStringLiteral("%1 列 × %2 行，%3 个波段")
                          .arg(preview.columns)
                          .arg(preview.rows)
                          .arg(preview.bands),
                      &dialog);
    dimensions.setObjectName(QStringLiteral("demPreviewDimensions"));
    form.addRow(QStringLiteral("尺寸"), &dimensions);

    QPlainTextEdit crs(&dialog);
    crs.setObjectName(QStringLiteral("demPreviewCrs"));
    crs.setPlainText(preview.crsWkt.value_or(QString{}));
    crs.setReadOnly(preview.crsWkt.has_value());
    crs.setPlaceholderText(
        QStringLiteral("文件未声明坐标参考，请指定原始 WKT"));
    form.addRow(QStringLiteral("坐标参考"), &crs);

    QLabel unit(preview.sourceUnit.isEmpty() ? QStringLiteral("未声明")
                                             : preview.sourceUnit,
                &dialog);
    unit.setObjectName(QStringLiteral("demPreviewOriginalUnit"));
    unit.setTextFormat(Qt::PlainText);
    form.addRow(QStringLiteral("原始高程单位"), &unit);

    QComboBox unitChoice(&dialog);
    unitChoice.setObjectName(QStringLiteral("demPreviewUnitChoice"));
    unitChoice.addItems({QStringLiteral("请选择原始单位"), QStringLiteral("米"),
                         QStringLiteral("国际英尺"),
                         QStringLiteral("美国测量英尺")});
    if (!preview.metersPerUnit) {
        form.addRow(QStringLiteral("高程单位"), &unitChoice);
    } else {
        unitChoice.hide();
    }

    QLabel noData(preview.noData ? QString::number(*preview.noData, 'g', 17)
                                 : QStringLiteral("未声明"),
                  &dialog);
    noData.setObjectName(QStringLiteral("demPreviewNoData"));
    form.addRow(QStringLiteral("缺测值"), &noData);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                             &dialog);
    auto *confirm = buttons.button(QDialogButtonBox::Ok);
    confirm->setText(QStringLiteral("确认预览"));
    buttons.button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    form.addRow(&buttons);
    const auto updateConfirm = [&] {
        confirm->setEnabled(
            !crs.toPlainText().trimmed().isEmpty() &&
            (preview.metersPerUnit || unitChoice.currentIndex() > 0));
    };
    QObject::connect(&crs, &QPlainTextEdit::textChanged, &dialog,
                     updateConfirm);
    QObject::connect(&unitChoice, &QComboBox::currentIndexChanged, &dialog,
                     updateConfirm);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog,
                     &QDialog::accept);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog,
                     &QDialog::reject);
    updateConfirm();
    dialog.resize(580, 360);
    return dialog.exec() == QDialog::Accepted;
}

} // namespace world_architect::ui
