#include "Window.h"
#include <QtWidgets>

using namespace cinema;

namespace {
QString text(const std::string& value) {
    return QString::fromStdString(value);
}

QString money(double amount) {
    return QLocale(QLocale::Russian).toString(amount, 'f', 2).remove(QRegularExpression(",00$")) + " ₽";
}

QString details(const Screening& show) {
    auto date = QDate::fromString(text(show.date()), Qt::ISODate);
    return QLocale(QLocale::Russian).toString(date, "d MMMM yyyy") + "  ·  "
        + text(show.time()) + "  ·  " + text(show.hall().name());
}

QString places(const std::vector<SeatPosition>& seats) {
    QStringList names;
    for (auto p : seats)
        names << QString("Ряд %1, место %2").arg(p.row).arg(p.number);
    return names.join("   ·   ");
}

QLabel* label(const QString& value, const QString& style = "") {
    auto result = new QLabel;
    result->setTextFormat(Qt::PlainText);
    result->setText(value);
    result->setObjectName(style);
    result->setWordWrap(true);
    if (style == "title" || style == "brand")
        result->setAlignment(Qt::AlignCenter);
    return result;
}

QPushButton* button(const QString& value, const QString& style = "") {
    auto result = new QPushButton(value);
    result->setObjectName(style);
    result->setCursor(Qt::PointingHandCursor);
    return result;
}

QString posterFile(int id) {
    return QString("data/poster-%1.txt").arg(id);
}

QPixmap poster(int id) {
    QFile file(posterFile(id));
    QPixmap image;
    if (file.open(QIODevice::ReadOnly)) {
        auto bytes = file.readAll();
        image.loadFromData(QByteArray::fromBase64(bytes.mid(bytes.indexOf(',') + 1)));
    }
    if (image.isNull())
        image.load(QString(":/%1.png").arg(qBound(0, id - 1, 2)));
    return image.scaled(100, 152, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation)
                .copy(0, 0, 100, 152);
}
}

Window::Window() {
    setWindowTitle("Кинотеатр «Звезда»");
    resize(460, qMin(880, screen()->availableGeometry().height() - 70));
    setMinimumSize(400, 460);
    QFile style(":/style.qss");
    if (style.open(QIODevice::ReadOnly))
        setStyleSheet(QString::fromUtf8(style.readAll()));
    store.load(cinema);
    board();
}

bool Window::save() {
    try {
        store.save(cinema);
        return true;
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка сохранения", QString::fromUtf8(e.what()));
        close();
        return false;
    }
}

QVBoxLayout* Window::page(const QString& title, int tab) {
    auto root = new QWidget;
    auto layout = new QVBoxLayout(root);
    auto scroll = new QScrollArea;
    auto body = new QWidget;
    body->setObjectName("page");
    auto content = new QVBoxLayout(body);
    content->setAlignment(Qt::AlignTop);
    content->setSpacing(13);
    content->addWidget(label(title, "title"));
    scroll->setWidgetResizable(true);
    scroll->setWidget(body);
    layout->addWidget(scroll);
    auto nav = new QHBoxLayout;
    auto movies = button("Афиша", tab == 0 ? "active" : "");
    auto bookings = button("Билеты", tab == 1 ? "active" : "");
    auto add = button("+  Сеанс", tab == 2 ? "active" : "");
    nav->addWidget(movies);
    nav->addWidget(bookings);
    nav->addWidget(add);
    connect(movies, &QPushButton::clicked, this, &Window::board);
    connect(bookings, &QPushButton::clicked, this, &Window::tickets);
    connect(add, &QPushButton::clicked, this, &Window::addShow);
    layout->addLayout(nav);
    setCentralWidget(root);
    return content;
}

void Window::board() {
    auto list = page("К И Н О Т Е А Т Р", 0);
    list->addWidget(label("★  З В Е З Д А  ★", "brand"));
    list->addWidget(label("◆   СЕЙЧАС В ПРОКАТЕ   ◆", "title"));
    for (const auto& show : cinema.screenings()) {
        auto card = new QFrame;
        card->setObjectName("card");
        auto row = new QHBoxLayout(card);
        auto cover = new QLabel;
        cover->setPixmap(poster(show.id()));
        row->addWidget(cover);
        auto info = new QVBoxLayout;
        const auto& film = show.movie();
        info->addWidget(label(text(film.title()).toUpper(), "movie"));
        info->addWidget(label(QString("%1, %2 мин, %3+").arg(text(film.genre()))
                              .arg(film.duration()).arg(film.ageLimit()), "muted"));
        info->addWidget(label(details(show), "muted"));
        auto actions = new QHBoxLayout;
        actions->addWidget(label("от " + money(show.priceFor({1, 1})), "gold"));
        auto choose = button("Выбрать места", "primary");
        connect(choose, &QPushButton::clicked, this, [this, id = show.id()] { hall(id); });
        actions->addWidget(choose);
        info->addLayout(actions);
        row->addLayout(info, 1);
        list->addWidget(card);
    }
    if (cinema.screenings().empty())
        list->addWidget(label("Добавьте первый сеанс в разделе «Сеанс»."));
}

void Window::hall(int id) {
    const auto& show = cinema.screeningById(id);
    auto layout = page(text(show.movie().title()).toUpper(), 0);
    layout->addWidget(label(details(show), "muted"));
    layout->addWidget(label("─────   Э К Р А Н   ─────", "title"));
    auto grid = new QGridLayout;
    grid->setSpacing(5);
    grid->setAlignment(Qt::AlignCenter);
    layout->addLayout(grid);
    auto summary = label("", "gold");
    auto reserve = button("ЗАБРОНИРОВАТЬ", "primary");
    reserve->setEnabled(false);
    QList<QPushButton*> buttons;
    for (const auto& seat : show.seats()) {
        auto p = seat->position();
        if (p.number == 1)
            grid->addWidget(label(QString::number(p.row), "muted"), p.row, 0);
        bool taken = show.isOccupied(p);
        auto b = button(taken ? "×" : QString::number(p.number), seat->symbol() == 'V' ? "vip" : "normal");
        b->setFixedSize(38, 34);
        b->setEnabled(!taken);
        b->setCheckable(true);
        b->setToolTip(places({p}) + "  ·  " + (taken ? "Занято" : money(show.priceFor(p))));
        buttons.append(b);
        grid->addWidget(b, p.row, p.number);
    }
    auto selected = [buttons, &show] {
        std::vector<SeatPosition> seats;
        for (int i = 0; i < buttons.size(); ++i) {
            if (buttons[i]->isChecked()) seats.push_back(show.seats()[i]->position());
        }
        return seats;
    };
    auto total = [&show](const std::vector<SeatPosition>& seats) {
        double sum = 0;
        for (auto p : seats) sum += show.priceFor(p);
        return sum;
    };
    for (auto b : buttons) {
        connect(b, &QPushButton::toggled, this, [=] {
            auto seats = selected();
            reserve->setEnabled(!seats.empty());
            summary->setText(seats.empty() ? "" : places(seats) + "\nИтого   " + money(total(seats)));
        });
    }
    layout->addWidget(label("×  Занято      Золотой цвет — ваш выбор", "muted"));
    QString prices = "VIP (последний ряд) — " + money(show.priceFor({show.hall().rows(), 1}));
    if (show.hall().rows() > 1)
        prices.prepend("Обычное — " + money(show.basePrice()) + "\n");
    layout->addWidget(label(prices));
    layout->addWidget(label(QString("Свободно %1 из %2").arg(show.availableCount()).arg(show.hall().capacity()), "muted"));
    layout->addWidget(summary);
    layout->addWidget(reserve);
    connect(reserve, &QPushButton::clicked, this, [this, selected, total, id] {
        auto seats = selected();
        book(id, seats, total(seats));
    });
}

void Window::book(int id, const std::vector<SeatPosition>& seats, double total) {
    const auto& show = cinema.screeningById(id);
    QDialog dialog(this);
    dialog.setWindowTitle("Оформление брони");
    dialog.setFixedWidth(365);
    QVBoxLayout form(&dialog);
    form.addWidget(label("ОФОРМЛЕНИЕ БРОНИ", "title"));
    form.addWidget(label(text(show.movie().title()), "movie"));
    form.addWidget(label(details(show), "muted"));
    auto selection = label(places(seats));
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(selection);
    scroll->setFixedHeight(75);
    form.addWidget(scroll);
    form.addWidget(label("Итого   " + money(total), "gold"));
    auto name = new QLineEdit;
    name->setPlaceholderText("Имя зрителя");
    form.addWidget(name);
    auto actions = new QHBoxLayout;
    auto back = button("Отмена");
    auto ok = button("Подтвердить", "primary");
    actions->addWidget(back);
    actions->addWidget(ok);
    form.addLayout(actions);
    connect(back, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(ok, &QPushButton::clicked, &dialog, [&] {
        try {
            cinema.createBooking(id, name->text().trimmed().toStdString(), seats);
            dialog.accept();
        } catch (const std::exception& e) {
            QMessageBox::warning(&dialog, "Ошибка", QString::fromUtf8(e.what()));
        }
    });
    if (dialog.exec() && save()) tickets();
}

void Window::tickets() {
    auto list = page("МОИ БИЛЕТЫ", 1);
    const auto& all = cinema.bookings();
    if (all.empty()) list->addWidget(label("У вас пока нет билетов."));
    for (bool active : {true, false}) {
        bool first = true;
        for (auto it = all.rbegin(); it != all.rend(); ++it) {
            const auto& booking = *it;
            if (booking.active() != active) continue;
            if (!active && first) list->addWidget(label("ИСТОРИЯ", "title"));
            first = false;
            const auto& show = cinema.screeningById(booking.screeningId());
            auto card = new QFrame;
            card->setObjectName("ticket");
            auto info = new QVBoxLayout(card);
            info->addWidget(label(text(show.movie().title()).toUpper(), "movie"));
            info->addWidget(label(details(show)));
            info->addWidget(label(places(booking.seats())));
            info->addWidget(label(QString("№ %1   ·   %2   ·   %3").arg(booking.id())
                                  .arg(text(booking.customerName()), money(booking.totalPrice())), "gold"));
            if (active) {
                auto cancel = button("Отменить", "danger");
                info->addWidget(cancel, 0, Qt::AlignRight);
                connect(cancel, &QPushButton::clicked, this, [this, id = booking.id()] {
                    if (QMessageBox::question(this, "Отмена брони",
                        QString("Отменить бронь № %1 и освободить места?").arg(id)) == QMessageBox::Yes) {
                        cinema.cancelBooking(id);
                        if (save()) tickets();
                    }
                });
            } else {
                info->addWidget(label("ОТМЕНЕНА", "gold"));
            }
            list->addWidget(card);
        }
    }
}

void Window::addShow() {
    auto layout = page("НОВЫЙ СЕАНС", 2);
    auto cover = button("Выбрать постер");
    cover->setIcon(QIcon(":/2.png"));
    cover->setIconSize(QSize(50, 70));
    layout->addWidget(cover);
    connect(cover, &QPushButton::clicked, this, [this, cover] {
        auto path = QFileDialog::getOpenFileName(this, "Постер", "", "Изображения (*.jpg *.jpeg *.png)");
        if (path.isEmpty()) return;
        QPixmap image(path);
        if (image.isNull()) {
            QMessageBox::warning(this, "Постер", "Не удалось открыть изображение");
            return;
        }
        cover->setIcon(QIcon(image));
        cover->setProperty("poster", image.scaled(384, 592, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    });

    auto form = new QFormLayout;
    form->setVerticalSpacing(8);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    layout->addLayout(form);
    auto title = new QLineEdit;
    auto genre = new QComboBox;
    genre->setEditable(true);
    genre->addItems({"Нуар", "Мелодрама", "Фантастика", "Комедия", "Хоррор", "Мюзикл"});
    auto date = new QDateEdit(QDate::currentDate());
    date->setCalendarPopup(true);
    date->setDisplayFormat("dd.MM.yyyy");
    auto time = new QTimeEdit(QTime(19, 30));
    time->setDisplayFormat("HH:mm");
    form->addRow("Название", title);
    form->addRow("Жанр", genre);
    form->addRow("Дата", date);
    form->addRow("Время", time);

    auto room = new QComboBox;
    auto name = new QLineEdit;
    auto rows = new QSpinBox;
    auto cols = new QSpinBox;
    rows->setRange(1, 30);
    cols->setRange(1, 50);
    for (const auto& show : cinema.screenings()) {
        const auto& h = show.hall();
        auto caption = QString("%1 (%2 × %3)").arg(text(h.name())).arg(h.rows()).arg(h.seatsInRow());
        if (room->findText(caption) < 0) room->addItem(caption, show.id());
    }
    room->addItem("Новый зал", 0);
    form->addRow("Зал", room);
    form->addRow("Название зала", name);
    form->addRow("Рядов", rows);
    form->addRow("Мест в ряду", cols);
    auto updateRoom = [this, room, name, rows, cols] {
        int id = room->currentData().toInt();
        name->setEnabled(!id);
        rows->setEnabled(!id);
        cols->setEnabled(!id);
        if (id) {
            const auto& h = cinema.screeningById(id).hall();
            name->setText(text(h.name()));
            rows->setValue(h.rows());
            cols->setValue(h.seatsInRow());
        } else {
            name->setText("Зал " + QString::number(room->count()));
            rows->setValue(6);
            cols->setValue(8);
        }
    };
    connect(room, &QComboBox::currentIndexChanged, this, updateRoom);
    updateRoom();
    auto minutes = new QSpinBox;
    minutes->setRange(1, 600);
    minutes->setValue(120);
    auto price = new QDoubleSpinBox;
    price->setRange(0.01, 99999999);
    price->setValue(300);
    auto vip = label("", "gold");
    auto updatePrice = [vip, price] { vip->setText(money(VipSeat(1, 1).price(price->value()))); };
    connect(price, &QDoubleSpinBox::valueChanged, this, updatePrice);
    updatePrice();
    auto age = new QComboBox;
    age->addItems({"0+", "6+", "12+", "16+", "18+"});
    form->addRow("Длительность, мин", minutes);
    form->addRow("Цена, ₽", price);
    form->addRow("Цена VIP", vip);
    form->addRow("Возраст", age);
    auto submit = button("ДОБАВИТЬ В АФИШУ", "primary");
    layout->addWidget(submit);
    connect(submit, &QPushButton::clicked, this, [=] {
        try {
            Movie movie(int(cinema.screenings().size()) + 1, title->text().trimmed().toStdString(),
                        genre->currentText().trimmed().toStdString(), minutes->value(),
                        age->currentText().chopped(1).toInt());
            Hall roomInfo(name->text().trimmed().toStdString(), rows->value(), cols->value());
            const auto& show = cinema.addScreening(movie, roomInfo,
                date->date().toString(Qt::ISODate).toStdString(),
                time->time().toString("HH:mm").toStdString(), price->value());
            if (!save()) return;
            auto image = cover->property("poster").value<QPixmap>();
            if (!image.isNull()) {
                QBuffer buffer;
                buffer.open(QIODevice::WriteOnly);
                QSaveFile file(posterFile(show.id()));
                if (!image.save(&buffer, "JPEG") || !file.open(QIODevice::WriteOnly)
                    || file.write("data:image/jpeg;base64," + buffer.data().toBase64()) < 0 || !file.commit())
                    QMessageBox::warning(this, "Постер", "Сеанс добавлен, но постер сохранить не удалось.");
            }
            board();
        } catch (const std::exception& e) {
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(e.what()));
        }
    });
}
