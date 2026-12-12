#include "main_window.h"
#include "project_menu.h"
#include "project_session.h"

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

using namespace world_architect;

class ProjectMenuTest final : public QObject {
    Q_OBJECT

  private slots:
    void createsNamedProjectFromMenu() {
        const QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        application::ProjectSession session;
        ui::MainWindow window;
        app::installProjectMenu(window, session);
        window.show();

        auto *create =
            window.findChild<QAction *>(QStringLiteral("newProjectAction"));
        QVERIFY(create);
        const QString requestedName = QStringLiteral("群岛测绘");
        bool dialogSubmitted = false;
        QTimer responder;
        connect(&responder, &QTimer::timeout, [&] {
            auto *dialog =
                qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!dialog) {
                return;
            }
            if (dialog->objectName() != QStringLiteral("newProjectDialog")) {
                dialog->reject();
                return;
            }
            auto *name = dialog->findChild<QLineEdit *>(
                QStringLiteral("newProjectName"));
            auto *directory = dialog->findChild<QLineEdit *>(
                QStringLiteral("newProjectParentDirectory"));
            auto *buttons = dialog->findChild<QDialogButtonBox *>();
            if (!name || !directory || !buttons) {
                dialog->reject();
                return;
            }
            name->setText(requestedName);
            directory->setText(temporary.path());
            dialogSubmitted = true;
            buttons->button(QDialogButtonBox::Ok)->click();
        });
        responder.start(10);
        create->trigger();
        responder.stop();

        QVERIFY(dialogSubmitted);
        QVERIFY(session.current().has_value());
        const auto container =
            temporary.filePath(QStringLiteral("群岛测绘.wproj"));
        const auto manifest = storage::loadProjectManifest(container);
        QVERIFY(std::holds_alternative<domain::ProjectManifest>(manifest));
        const auto &world = std::get<domain::ProjectManifest>(manifest);
        QCOMPARE(world.name, requestedName);
        QCOMPARE(world.schemaVersion, 1);
        QVERIFY(!world.id.isNull());
        QVERIFY(world.id != world.planet.id);
        QCOMPARE(world.planet.semiMajorAxisMeters, 6378137.0);
        QCOMPARE(world.planet.inverseFlattening, 298.257223563);
        QVERIFY(world == session.current()->manifest);
        QVERIFY(window.windowTitle().contains(requestedName));
    }
};

QTEST_MAIN(ProjectMenuTest)

#include "project_menu_test.moc"
