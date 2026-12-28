#include "MainWindow.h"
#include "Theme.h"

#include <QApplication>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setApplicationName("RoboLang");
    theme::apply(app);

    MainWindow window;
    window.show();
    return app.exec();
}
