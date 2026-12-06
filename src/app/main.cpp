#include "main_window.h"

#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication application(argc, argv);
    world_architect::ui::MainWindow window;
    window.show();
    return application.exec();
}
