#include "panel.hpp"
#include <QApplication>
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    Panel window;
    window.show();
    return app.exec();
}
