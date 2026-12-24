#include "Gui.hpp"
#include <QApplication>

int main(int argc, char* argv[]) {
    //сначала создаём приложение, потом окно
    QApplication app(argc, argv);
    app.setStyle("Fusion");

    Presenter presenter;
    presenter.run();

    //теперь Qt обрабатывает клики и сигналы таймеров
    return app.exec();
}
