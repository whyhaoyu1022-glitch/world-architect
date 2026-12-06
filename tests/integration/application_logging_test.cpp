#include "application.h"
#include "main_window.h"

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QMessageBox>
#include <QRegularExpression>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <string>

namespace {

using world_architect::app::reportRecoverableError;
using world_architect::app::runApplication;
using world_architect::logging::ApplicationLog;
using world_architect::logging::LogFileError;
using world_architect::ui::MainWindow;

struct ErrorPrompts {
    void dismissVisible() {
        if (auto *dialog = qobject_cast<QMessageBox *>(
                QApplication::activeModalWidget())) {
            parentWasVisible =
                dialog->parentWidget() && dialog->parentWidget()->isVisible();
            messages.append(dialog->text());
            dialog->done(QMessageBox::Ok);
        }
    }

    QStringList messages;
    bool parentWasVisible = false;
};

struct ApplicationResult {
    ErrorPrompts prompts;
    std::string debug;
    int exitCode = -1;
    bool windowClosed = false;
};

ApplicationResult runAndClose(const QString &logDirectory, bool expectPrompt) {
    ApplicationResult result;
    QElapsedTimer timeout;
    timeout.start();
    QElapsedTimer timeSincePrompt;

    QTimer poll;
    QObject::connect(&poll, &QTimer::timeout, [&] {
        if (timeout.hasExpired(5000)) {
            QApplication::exit(1);
            return;
        }
        if (QApplication::activeModalWidget()) {
            result.prompts.dismissVisible();
            timeSincePrompt.start();
            return;
        }
        if (expectPrompt &&
            (!timeSincePrompt.isValid() || !timeSincePrompt.hasExpired(100))) {
            return;
        }
        for (auto *widget : QApplication::topLevelWidgets()) {
            if (auto *window = dynamic_cast<MainWindow *>(widget);
                window && window->isVisible()) {
                result.windowClosed = window->close();
                return;
            }
        }
    });
    poll.start(10);

    result.exitCode =
        runApplication(logDirectory.toStdWString(), [&](std::string_view line) {
            result.debug.append(line);
        });
    return result;
}

} // namespace

class ApplicationLoggingTest final : public QObject {
    Q_OBJECT

  private slots:
    void recordsStartupAndNormalExit() {
        const QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString directory = root.filePath(QStringLiteral("日志"));
        const auto result = runAndClose(directory, false);
        QCOMPARE(result.exitCode, 0);
        QVERIFY(result.windowClosed);
        QVERIFY(result.prompts.messages.isEmpty());

        QFile file(
            QDir(directory).filePath(QStringLiteral("WorldArchitect.log")));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto fileContents = file.readAll();
        QCOMPARE(QByteArray::fromStdString(result.debug), fileContents);
        const auto lines =
            QString::fromUtf8(fileContents)
                .split(QRegularExpression(QStringLiteral("\\r?\\n")),
                       Qt::SkipEmptyParts);
        QCOMPARE(lines.size(), 2);
        const QRegularExpression infoPrefix(QStringLiteral(
            R"(^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}\.\d{3}[+-]\d{2}:\d{2} \[INFO\] \[app\] )"));
        QVERIFY(infoPrefix.match(lines.at(0)).hasMatch());
        QVERIFY(infoPrefix.match(lines.at(1)).hasMatch());
        QVERIFY(lines.at(0).endsWith(QStringLiteral("Application started")));
        QVERIFY(lines.at(1).endsWith(
            QStringLiteral("Application shut down normally")));
    }

    void reportsRecoverableErrorWithoutPrivateDetails() {
        const QTemporaryDir root;
        QVERIFY(root.isValid());
        const QStringList markers{QStringLiteral("FAKE_TOKEN_c89e"),
                                  QStringLiteral("FAKE_API_KEY_43bf"),
                                  QStringLiteral("PRIVATE_PATH_189e")};
        const QString blockedDirectory = root.filePath(markers.join('/'));
        QVERIFY(
            QDir().mkpath(QDir(blockedDirectory)
                              .filePath(QStringLiteral("WorldArchitect.log"))));

        std::string debug;
        const auto captureDebug = [&](std::string_view line) {
            debug.append(line);
        };
        ApplicationLog unavailableLog(blockedDirectory.toStdWString(),
                                      captureDebug);
        QVERIFY(unavailableLog.fileError() == LogFileError::openFile);
        const auto healthyDirectory = root.filePath(QStringLiteral("healthy"));
        ApplicationLog healthyLog(healthyDirectory.toStdWString(),
                                  captureDebug);
        QVERIFY(!healthyLog.fileError());

        MainWindow window;
        window.show();
        ErrorPrompts prompts;
        QTimer dismiss;
        connect(&dismiss, &QTimer::timeout, [&] { prompts.dismissVisible(); });
        dismiss.start(10);
        reportRecoverableError(healthyLog, window, *unavailableLog.fileError());
        dismiss.stop();
        healthyLog.applicationStopped();
        QVERIFY(window.close());

        QCOMPARE(prompts.messages.size(), 1);
        QVERIFY(prompts.parentWasVisible);
        QVERIFY(prompts.messages.first().contains(
            QStringLiteral("无法打开应用日志文件")));
        QVERIFY(prompts.messages.first().contains(QStringLiteral("继续使用")));
        QFile file(QDir(healthyDirectory)
                       .filePath(QStringLiteral("WorldArchitect.log")));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto fileContents = QString::fromUtf8(file.readAll());
        const auto debugContents = QString::fromStdString(debug);
        const QString expected = QStringLiteral(
            "[ERROR] [logging] operation=open_log_file outcome=failed");
        QVERIFY(fileContents.contains(expected));
        QVERIFY(debugContents.contains(expected));
        for (const auto &marker : markers) {
            QVERIFY(!fileContents.contains(marker));
            QVERIFY(!debugContents.contains(marker));
            QVERIFY(!prompts.messages.first().contains(marker));
        }
    }

    void continuesWithoutLogDirectory() {
        const QTemporaryDir root;
        QVERIFY(root.isValid());
        const auto directory =
            root.filePath(QStringLiteral("PRIVATE_DIRECTORY_280e"));
        {
            QFile blocker(directory);
            QVERIFY(blocker.open(QIODevice::WriteOnly));
        }

        const auto result = runAndClose(directory, true);
        QCOMPARE(result.exitCode, 0);
        QVERIFY(result.windowClosed);
        QCOMPARE(result.prompts.messages.size(), 1);
        QVERIFY(result.prompts.parentWasVisible);
        QVERIFY(result.prompts.messages.first().contains(
            QStringLiteral("无法创建应用日志目录")));
        QVERIFY(result.prompts.messages.first().contains(
            QStringLiteral("继续使用")));
        QVERIFY(!result.prompts.messages.first().contains(
            QStringLiteral("PRIVATE_DIRECTORY_280e")));
        const auto debug = QString::fromStdString(result.debug);
        const QString diagnostic = QStringLiteral(
            "[ERROR] [logging] operation=create_log_directory outcome=failed");
        QCOMPARE(debug.count(diagnostic), 1);
        QVERIFY(!debug.contains(QStringLiteral("PRIVATE_DIRECTORY_280e")));
        QVERIFY(debug.contains(
            QStringLiteral("[INFO] [app] Application shut down normally")));
        QVERIFY(!QFile::exists(
            QDir(directory).filePath(QStringLiteral("WorldArchitect.log"))));
    }
};

QTEST_MAIN(ApplicationLoggingTest)

#include "application_logging_test.moc"
