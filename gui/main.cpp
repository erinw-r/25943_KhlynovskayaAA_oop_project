#include "Window.h"
#include <QApplication>
#include <QMessageBox>
#include "cinema/LocalStorage.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    try {
        auto folder = std::filesystem::path(app.applicationDirPath().toStdWString());
        cinema::useLocalStorage(folder / "data");
        Window window;
        window.show();
        return app.exec();
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Ошибка загрузки", QString::fromUtf8(e.what()));
        return 1;
    }
}
