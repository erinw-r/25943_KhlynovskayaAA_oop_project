#include "Window.h"
#include <QtWidgets>
#include "cinema/LocalStorage.h"

void check(bool ok, const char* message) {
    if (!ok) qFatal("%s", message);
}

void click(QWidget& window, const QString& caption) {
    for (auto b : window.findChildren<QPushButton*>()) {
        if (b->isVisible() && b->text() == caption && b->isEnabled()) {
            b->click();
            QApplication::processEvents();
            return;
        }
    }
    qFatal("Button missing: %s", qPrintable(caption));
}

void shot(QWidget& window, QString name) {
    QApplication::processEvents();
    auto folder = qEnvironmentVariable("CINEMA_SCREENSHOTS");
    if (!folder.isEmpty())
        check(window.grab().save(folder + "/" + name + ".png"), "Screenshot failed");
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QTemporaryDir profile;
    check(profile.isValid(), "Temporary folder failed");
    auto previous = QDir::currentPath();
    qputenv("LOCALAPPDATA", profile.path().toLocal8Bit());
    QDir::setCurrent(profile.path());
    cinema::Cinema demo("Тест");
    cinema::Hall room("Основной зал", 6, 8);
    demo.addScreening({1, "Тихий огонь", "драма", 104, 12}, room, "2026-12-15", "17:30", 300);
    demo.addScreening({2, "Северный ветер", "приключения", 118, 6}, room, "2026-12-15", "20:00", 350);
    demo.addScreening({3, "За линией горизонта", "фантастика", 126, 12}, room, "2026-12-16", "18:00", 400);
    cinema::DataStore("old").save(demo);
    cinema::useLocalStorage(std::filesystem::absolute("old"));
    {
        Window w;
        w.resize(460, 870);
        w.show();
        shot(w, "board");
        click(w, "Выбрать места");
        auto normal = w.findChildren<QPushButton*>("normal");
        auto vip = w.findChildren<QPushButton*>("vip");
        check(normal.size() == 40 && vip.size() == 8, "Unexpected layout");
        normal.first()->click();
        vip.first()->click();
        shot(w, "seats");
        QTimer::singleShot(50, [&] {
            auto dialog = QApplication::activeModalWidget();
            dialog->findChild<QLineEdit*>()->setText("Тест");
            shot(*dialog, "booking");
            click(*dialog, "Подтвердить");
        });
        click(w, "ЗАБРОНИРОВАТЬ");
        shot(w, "tickets");
    }
    cinema::Cinema loaded("Тест");
    cinema::DataStore("data").load(loaded);
    check(loaded.bookings().size() == 1 && loaded.bookings()[0].totalPrice() == 750, "Total");
    {
        Window w;
        w.resize(460, 870);
        w.show();
        click(w, "Выбрать места");
        shot(w, "occupied");
        int occupied = 0;
        for (auto b : w.findChildren<QPushButton*>())
            if (b->isVisible() && b->text() == "×" && !b->isEnabled()) ++occupied;
        check(occupied == 2, "Occupied after restart");
        click(w, "Билеты");
        QTimer::singleShot(50, [] {
            auto box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            box->button(QMessageBox::Yes)->click();
        });
        click(w, "Отменить");
        shot(w, "history");
        click(w, "+  Сеанс");
        auto body = w.centralWidget();
        body->findChild<QLineEdit*>()->setText("Звёздный рейс");
        auto inputs = body->findChildren<QComboBox*>();
        inputs[0]->setCurrentIndex(2);
        inputs[1]->setCurrentIndex(1);
        body->findChild<QSpinBox*>()->setValue(3);
        auto cover = body->findChild<QWidget*>("page")->findChild<QPushButton*>();
        cover->setProperty("poster", QPixmap(":/2.png"));
        shot(w, "add");
        click(w, "ДОБАВИТЬ В АФИШУ");
    }
    cinema::Cinema result("Тест");
    cinema::DataStore("data").load(result);
    check(!result.bookings()[0].active() && result.screeningById(1).availableCount() == 48, "Cancel");
    check(result.screenings().size() == 4 && result.screeningById(4).availableCount() == 24, "New hall");
    check(QFileInfo("data/poster-4.txt").size() > 100, "Poster");
    check(QFileInfo("../old/bookings.txt").size() == 0, "Original data changed");
    QDir::setCurrent(previous);
}
