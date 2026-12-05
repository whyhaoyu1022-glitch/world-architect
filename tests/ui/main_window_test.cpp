#include "main_window.h"

#include <QApplication>
#include <QTest>
#include <QTimer>

class MainWindowTest final : public QObject {
    Q_OBJECT

  private slots:
    void showsAndExitsWhenClosed() {
        world_architect::ui::MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window, 5000));
        QVERIFY(window.isVisible());

        QTimer watchdog;
        watchdog.setSingleShot(true);
        connect(&watchdog, &QTimer::timeout, [] { QApplication::exit(1); });
        watchdog.start(5000);

        QTimer::singleShot(0, &window, [&window] { window.close(); });
        QCOMPARE(QApplication::exec(), 0);
        QVERIFY(!window.isVisible());
    }
};

QTEST_MAIN(MainWindowTest)

#include "main_window_test.moc"
