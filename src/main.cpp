#include "cinema/Cinema.h"
#include "cinema/DataStore.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include "cinema/LocalStorage.h"
#endif

using cinema::Booking;
using cinema::Cinema;
using cinema::DataStore;
using cinema::Hall;
using cinema::Movie;
using cinema::Screening;
using cinema::Seat;
using cinema::SeatPosition;

namespace {

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

template<typename T>
T readNumber(const std::string& prompt) {
    while (true) {
        const std::string line = readLine(prompt);
        std::stringstream stream(line);
        T value;
        char extra;
        if ((stream >> value) && !(stream >> extra)) {
            return value;
        }
        std::cout << "Введите одно число.\n";
    }
}

void showSchedule(const Cinema& cinema) {
    std::cout << "\nАфиша\n";
    if (cinema.screenings().empty()) {
        std::cout << "Сеансов пока нет.\n";
        return;
    }
    for (const Screening& screening : cinema.screenings()) {
        std::cout << "№" << screening.id() << "  " << screening.date() << " "
                  << screening.time() << "  " << screening.movie()
                  << ", зал: " << screening.hall().name()
                  << ", свободно " << screening.availableCount() << " из "
                  << screening.hall().capacity() << ", от "
                  << screening.basePrice() << " руб.\n";
    }
}

void showHall(const Screening& screening) {
    std::cout << "\n" << screening.movie().title() << ", "
              << screening.date() << " " << screening.time() << '\n';
    std::cout << "O — обычное, V — VIP, X — занято\n\n";
    std::cout << "                 ЭКРАН\n\n";
    std::cout << "     ";
    for (unsigned number = 1; number <= screening.hall().seatsInRow(); ++number) {
        std::cout << std::setw(4) << number;
    }
    std::cout << '\n';

    unsigned currentRow = 0;
    for (const std::unique_ptr<Seat>& seat : screening.seats()) {
        if (seat->row() != currentRow) {
            currentRow = seat->row();
            std::cout << "Ряд " << std::setw(2) << currentRow << " ";
        }
        const char symbol = screening.isOccupied(seat->position()) ? 'X' : seat->symbol();
        std::cout << std::setw(4) << symbol;
        if (seat->number() == screening.hall().seatsInRow()) {
            std::cout << '\n';
        }
    }
}

void showBookings(const Cinema& cinema) {
    std::cout << "\nСписок броней\n";
    if (cinema.bookings().empty()) {
        std::cout << "Броней пока нет.\n";
        return;
    }
    for (const Booking& booking : cinema.bookings()) {
        std::cout << booking << '\n';
    }
}

void makeBooking(Cinema& cinema, const DataStore& store) {
    showSchedule(cinema);
    const int screeningId = readNumber<int>("Номер сеанса: ");
    Screening& screening = cinema.screeningById(screeningId);
    showHall(screening);

    const std::string customer = readLine("Имя посетителя: ");
    const int count = readNumber<int>("Сколько мест забронировать: ");
    if (count <= 0 || static_cast<size_t>(count) > screening.availableCount()) {
        throw std::invalid_argument("Некорректное количество мест");
    }

    std::vector<SeatPosition> positions;
    for (int i = 0; i < count; ++i) {
        const unsigned row = readNumber<unsigned>("Ряд: ");
        const unsigned number = readNumber<unsigned>("Место: ");
        positions.push_back(SeatPosition{row, number});
    }

    const Booking& booking = cinema.createBooking(screeningId, customer, positions);
    store.save(cinema);
    std::cout << "Готово. Номер брони: " << booking.id() << ". К оплате: "
              << std::fixed << std::setprecision(2) << booking.totalPrice() << " руб.\n";
}

void cancelBooking(Cinema& cinema, const DataStore& store) {
    showBookings(cinema);
    const int id = readNumber<int>("Номер брони для отмены: ");
    cinema.cancelBooking(id);
    store.save(cinema);
    std::cout << "Бронь отменена, места снова доступны.\n";
}

void addScreening(Cinema& cinema, const DataStore& store) {
    const std::string title = readLine("Название фильма: ");
    const std::string genre = readLine("Жанр: ");
    const unsigned duration = readNumber<unsigned>("Длительность, мин: ");
    const unsigned ageLimit = readNumber<unsigned>("Возрастное ограничение: ");
    const std::string hallName = readLine("Название зала: ");
    const unsigned rows = readNumber<unsigned>("Количество рядов: ");
    const unsigned seats = readNumber<unsigned>("Мест в ряду: ");
    const std::string date = readLine("Дата (ГГГГ-ММ-ДД): ");
    const std::string time = readLine("Время (ЧЧ:ММ): ");
    const double price = readNumber<double>("Базовая цена билета: ");

    const int movieId = static_cast<int>(cinema.screenings().size()) + 1;
    const Movie movie(movieId, title, genre, duration, ageLimit);
    const Hall hall(hallName, rows, seats);
    const Screening& screening = cinema.addScreening(movie, hall, date, time, price);
    store.save(cinema);
    std::cout << "Добавлен сеанс №" << screening.id() << ".\n";
}

void printMenu() {
    std::cout << "\n1. Афиша\n"
              << "2. Схема зала\n"
              << "3. Забронировать места\n"
              << "4. Отменить бронь\n"
              << "5. Список броней\n"
              << "6. Добавить сеанс\n"
              << "0. Выход\n";
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    try {
#ifdef _WIN32
        cinema::useLocalStorage(std::filesystem::absolute("data"));
#endif
        Cinema cinema("Малый зал");
        DataStore store("data");
        store.load(cinema);

        std::cout << "Система бронирования кинотеатра «" << cinema.name() << "»";
        bool running = true;
        while (running) {
            printMenu();
            const int choice = readNumber<int>("Выберите действие: ");
            try {
                switch (choice) {
                    case 1:
                        showSchedule(cinema);
                        break;
                    case 2: {
                        const int id = readNumber<int>("Номер сеанса: ");
                        showHall(cinema.screeningById(id));
                        break;
                    }
                    case 3:
                        makeBooking(cinema, store);
                        break;
                    case 4:
                        cancelBooking(cinema, store);
                        break;
                    case 5:
                        showBookings(cinema);
                        break;
                    case 6:
                        addScreening(cinema, store);
                        break;
                    case 0:
                        store.save(cinema);
                        running = false;
                        break;
                    default:
                        std::cout << "Такого пункта меню нет.\n";
                }
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << '\n';
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "Не удалось запустить программу: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
