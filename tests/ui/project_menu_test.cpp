#include "main_window.h"
#include "project_menu.h"
#include "project_session.h"

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QInputDialog>
#include <QLineEdit>
#include <QLockFile>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

using namespace world_architect;

class ProjectMenuTest final : public QObject {
    Q_OBJECT

  private slots:
    void protectsUnsavedChanges_data() {
        QTest::addColumn<int>("choice");
        QTest::addColumn<bool>("blockedSave");
        QTest::newRow("save") << int(QMessageBox::Save) << false;
        QTest::newRow("discard") << int(QMessageBox::Discard) << false;
        QTest::newRow("cancel") << int(QMessageBox::Cancel) << false;
        QTest::newRow("save fails") << int(QMessageBox::Save) << true;
    }

    void protectsUnsavedChanges() {
        QFETCH(int, choice);
        QFETCH(bool, blockedSave);
        const QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        application::ProjectSession session;
        const auto previousName = QStringLiteral("已保存名称");
        const auto editedName = QStringLiteral("未保存名称");
        QVERIFY(!session.create(temporary.path(), previousName));
        const auto directory = session.current()->directory;
        const auto projectId = session.current()->manifest.id;
        QVERIFY(!session.rename(editedName));
        QVERIFY(session.hasUnsavedChanges());
        QLockFile lock(
            QDir(directory).filePath(QStringLiteral("project.json.lock")));
        if (blockedSave) {
            QVERIFY(lock.tryLock(0));
        }

        ui::MainWindow window;
        app::installProjectMenu(window, session);
        window.show();
        int choicePrompts = 0;
        bool saveErrorShown = false;
        QTimer responder;
        connect(&responder, &QTimer::timeout, [&] {
            auto *message =
                qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (!message) {
                return;
            }
            if (message->objectName() ==
                QStringLiteral("unsavedProjectDialog")) {
                ++choicePrompts;
                message
                    ->button(static_cast<QMessageBox::StandardButton>(choice))
                    ->click();
            } else {
                saveErrorShown =
                    message->text().contains(QStringLiteral("无法保存项目"));
                message->done(QMessageBox::Ok);
            }
        });
        responder.start(10);
        const bool closed = window.close();
        responder.stop();

        const bool staysOpen = choice == QMessageBox::Cancel || blockedSave;
        const bool saved = choice == QMessageBox::Save && !blockedSave;
        QCOMPARE(choicePrompts, 1);
        QCOMPARE(closed, !staysOpen);
        QCOMPARE(window.isVisible(), staysOpen);
        QCOMPARE(saveErrorShown, blockedSave);
        QCOMPARE(session.hasUnsavedChanges(), !saved);
        QCOMPARE(session.current()->manifest.name, editedName);
        if (staysOpen) {
            QVERIFY(window.windowTitle().contains(editedName));
        }
        const auto onDisk = storage::loadProjectManifest(directory);
        QVERIFY(std::holds_alternative<domain::ProjectManifest>(onDisk));
        QCOMPARE(std::get<domain::ProjectManifest>(onDisk).name,
                 saved ? editedName : previousName);
        QCOMPARE(std::get<domain::ProjectManifest>(onDisk).id, projectId);
    }

    void savesAndReopensRenamedProject() {
        const QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        application::ProjectSession session;
        QVERIFY(!session.create(temporary.path(), QStringLiteral("原项目"))
                     .has_value());
        const auto original = *session.current();
        ui::MainWindow window;
        app::installProjectMenu(window, session);
        window.show();
        auto *rename =
            window.findChild<QAction *>(QStringLiteral("renameProjectAction"));
        auto *save =
            window.findChild<QAction *>(QStringLiteral("saveProjectAction"));
        QVERIFY(rename && rename->isEnabled());
        QVERIFY(save && save->isEnabled());

        const QString renamed = QStringLiteral("更新后的项目");
        QTimer responder;
        connect(&responder, &QTimer::timeout, [&] {
            if (auto *dialog = qobject_cast<QInputDialog *>(
                    QApplication::activeModalWidget())) {
                dialog->setTextValue(renamed);
                dialog->accept();
            }
        });
        responder.start(10);
        rename->trigger();
        responder.stop();
        QCOMPARE(session.current()->manifest.name, renamed);
        const auto beforeSave =
            storage::loadProjectManifest(original.directory);
        QVERIFY(std::holds_alternative<domain::ProjectManifest>(beforeSave));
        QVERIFY(std::get<domain::ProjectManifest>(beforeSave) ==
                original.manifest);

        save->trigger();
        QVERIFY(window.close());
        application::ProjectSession reopened;
        QVERIFY(!reopened.open(original.directory).has_value());
        QCOMPARE(reopened.current()->manifest.name, renamed);
        QCOMPARE(reopened.current()->manifest.id, original.manifest.id);
        QVERIFY(reopened.current()->manifest.planet ==
                original.manifest.planet);
    }

    void opensUnicodeProjectAndKeepsItOnFailure() {
        const QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        application::ProjectSession seed;
        QVERIFY(!seed.create(temporary.path(), QStringLiteral("已知项目"))
                     .has_value());
        const auto previous = *seed.current();
        const auto invalid =
            temporary.filePath(QStringLiteral("损坏项目.wproj"));
        QVERIFY(QDir().mkpath(invalid));
        QFile broken(QDir(invalid).filePath(QStringLiteral("project.json")));
        QVERIFY(broken.open(QIODevice::WriteOnly));
        QCOMPARE(broken.write("{"), 1);
        broken.close();

        application::ProjectSession session;
        ui::MainWindow window;
        app::installProjectMenu(window, session);
        window.show();
        auto *open =
            window.findChild<QAction *>(QStringLiteral("openProjectAction"));
        QVERIFY(open);

        QString selected = previous.directory;
        QString errorText;
        QTimer responder;
        connect(&responder, &QTimer::timeout, [&] {
            auto *modal = QApplication::activeModalWidget();
            if (auto *message = qobject_cast<QMessageBox *>(modal)) {
                errorText = message->text();
                message->done(QMessageBox::Ok);
            } else if (auto *dialog = qobject_cast<QDialog *>(modal)) {
                auto *directory = dialog->findChild<QLineEdit *>(
                    QStringLiteral("openProjectDirectory"));
                if (directory) {
                    directory->setText(selected);
                    dialog->accept();
                } else {
                    dialog->reject();
                }
            }
        });
        responder.start(10);
        open->trigger();
        responder.stop();
        QVERIFY(session.current());
        QVERIFY(session.current()->manifest == previous.manifest);
        QVERIFY(window.windowTitle().contains(QStringLiteral("已知项目")));
        QVERIFY(errorText.isEmpty());
        const auto originalTitle = window.windowTitle();

        selected = invalid;
        responder.start(10);
        open->trigger();
        responder.stop();
        QVERIFY(session.current());
        QVERIFY(session.current()->manifest == previous.manifest);
        QCOMPARE(window.windowTitle(), originalTitle);
        QVERIFY(errorText.contains(QStringLiteral("无法打开项目")));
        QVERIFY(broken.open(QIODevice::ReadOnly));
        QCOMPARE(broken.readAll(), QByteArray("{"));
    }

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
