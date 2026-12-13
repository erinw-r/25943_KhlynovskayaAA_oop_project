#include "cinema/DataStore.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace cinema {
namespace {

std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> parts;
    std::stringstream stream(line);
    std::string part;
    while (std::getline(stream, part, delimiter)) {
        parts.push_back(part);
    }
    if (!line.empty() && line.back() == delimiter) {
        parts.emplace_back();
    }
    return parts;
}

int toInt(const std::string& text) {
    size_t used = 0;
    const int value = std::stoi(text, &used);
    if (used != text.size()) {
        throw std::invalid_argument("Лишние символы в целом числе");
    }
    return value;
}

unsigned toUnsigned(const std::string& text) {
    const int value = toInt(text);
    if (value < 0) {
        throw std::invalid_argument("Ожидалось неотрицательное число");
    }
    return static_cast<unsigned>(value);
}

double toDouble(const std::string& text) {
    size_t used = 0;
    const double value = std::stod(text, &used);
    if (used != text.size()) {
        throw std::invalid_argument("Лишние символы в вещественном числе");
    }
    return value;
}

std::vector<SeatPosition> parseSeats(const std::string& text) {
    std::vector<SeatPosition> positions;
    if (text.empty()) {
        return positions;
    }
    const std::vector<std::string> items = split(text, ',');
    for (const std::string& item : items) {
        const std::vector<std::string> coordinates = split(item, ':');
        if (coordinates.size() != 2) {
            throw std::invalid_argument("Некорректная запись места");
        }
        positions.push_back(SeatPosition{toUnsigned(coordinates[0]), toUnsigned(coordinates[1])});
    }
    return positions;
}

std::string seatsToString(const std::vector<SeatPosition>& positions) {
    std::ostringstream out;
    for (size_t i = 0; i < positions.size(); ++i) {
        if (i != 0) {
            out << ',';
        }
        out << positions[i].row << ':' << positions[i].number;
    }
    return out.str();
}

std::string setToString(const std::set<SeatPosition>& positions) {
    std::ostringstream out;
    bool first = true;
    for (const SeatPosition& position : positions) {
        if (!first) {
            out << ',';
        }
        first = false;
        out << position.row << ':' << position.number;
    }
    return out.str();
}

void createDemoData(Cinema& cinema) {
    const Hall hall("Основной зал", 6, 8);
    cinema.addScreening(Movie(1, "Тихий огонь", "драма", 104, 12),
                        hall, "2026-12-15", "17:30", 300.0);
    cinema.addScreening(Movie(2, "Северный ветер", "приключения", 118, 6),
                        hall, "2026-12-15", "20:00", 350.0);
    cinema.addScreening(Movie(3, "За линией горизонта", "фантастика", 126, 12),
                        hall, "2026-12-16", "18:00", 400.0);
}

} // namespace

DataStore::DataStore(std::string directory) : directory_(std::move(directory)) {}

void DataStore::load(Cinema& cinema) const {
    const std::filesystem::path screeningsPath =
        std::filesystem::path(directory_) / "screenings.txt";
    const std::filesystem::path bookingsPath =
        std::filesystem::path(directory_) / "bookings.txt";

    if (!std::filesystem::exists(screeningsPath)) {
        createDemoData(cinema);
        save(cinema);
        return;
    }

    std::ifstream screeningsFile(screeningsPath);
    if (!screeningsFile) {
        throw std::runtime_error("Не удалось открыть файл сеансов");
    }

    std::string line;
    size_t lineNumber = 0;
    while (std::getline(screeningsFile, line)) {
        ++lineNumber;
        if (line.empty()) {
            continue;
        }
        try {
            const std::vector<std::string> fields = split(line, '|');
            if (fields.size() != 13) {
                throw std::invalid_argument("Ожидалось 13 полей");
            }
            const Movie movie(toInt(fields[1]), fields[2], fields[3],
                              toUnsigned(fields[4]), toUnsigned(fields[5]));
            const Hall hall(fields[6], toUnsigned(fields[7]), toUnsigned(fields[8]));
            cinema.restoreScreening(toInt(fields[0]), movie, hall, fields[9], fields[10],
                                    toDouble(fields[11]), parseSeats(fields[12]));
        } catch (const std::exception& error) {
            throw std::runtime_error("Ошибка в screenings.txt, строка " +
                                     std::to_string(lineNumber) + ": " + error.what());
        }
    }

    std::ifstream bookingsFile(bookingsPath);
    if (!bookingsFile) {
        if (std::filesystem::exists(bookingsPath)) {
            throw std::runtime_error("Не удалось открыть файл броней");
        }
        return;
    }

    lineNumber = 0;
    while (std::getline(bookingsFile, line)) {
        ++lineNumber;
        if (line.empty()) {
            continue;
        }
        try {
            const std::vector<std::string> fields = split(line, '|');
            if (fields.size() != 6) {
                throw std::invalid_argument("Ожидалось 6 полей");
            }
            const int screeningId = toInt(fields[1]);
            const std::vector<SeatPosition> positions = parseSeats(fields[5]);
            const int active = toInt(fields[3]);
            if (active != 0 && active != 1) {
                throw std::invalid_argument("Признак активности должен быть 0 или 1");
            }
            if (active == 1) {
                const Screening& screening = cinema.screeningById(screeningId);
                for (const SeatPosition& position : positions) {
                    if (!screening.isOccupied(position)) {
                        throw std::runtime_error("Активная бронь не совпадает со схемой зала");
                    }
                }
            }
            cinema.restoreBooking(toInt(fields[0]), screeningId, fields[2], positions,
                                  toDouble(fields[4]), active == 1);
        } catch (const std::exception& error) {
            throw std::runtime_error("Ошибка в bookings.txt, строка " +
                                     std::to_string(lineNumber) + ": " + error.what());
        }
    }
}

void DataStore::save(const Cinema& cinema) const {
    std::filesystem::create_directories(directory_);
    const std::filesystem::path screeningsPath =
        std::filesystem::path(directory_) / "screenings.txt";
    const std::filesystem::path bookingsPath =
        std::filesystem::path(directory_) / "bookings.txt";

    std::ofstream screeningsFile(screeningsPath, std::ios::trunc);
    if (!screeningsFile) {
        throw std::runtime_error("Не удалось сохранить файл сеансов");
    }
    screeningsFile << std::fixed << std::setprecision(2);
    for (const Screening& screening : cinema.screenings()) {
        screeningsFile << screening.id() << '|'
                       << screening.movie().id() << '|'
                       << screening.movie().title() << '|'
                       << screening.movie().genre() << '|'
                       << screening.movie().duration() << '|'
                       << screening.movie().ageLimit() << '|'
                       << screening.hall().name() << '|'
                       << screening.hall().rows() << '|'
                       << screening.hall().seatsInRow() << '|'
                       << screening.date() << '|'
                       << screening.time() << '|'
                       << screening.basePrice() << '|'
                       << setToString(screening.occupiedSeats()) << '\n';
    }
    if (!screeningsFile) {
        throw std::runtime_error("Ошибка при записи файла сеансов");
    }

    std::ofstream bookingsFile(bookingsPath, std::ios::trunc);
    if (!bookingsFile) {
        throw std::runtime_error("Не удалось сохранить файл броней");
    }
    bookingsFile << std::fixed << std::setprecision(2);
    for (const Booking& booking : cinema.bookings()) {
        bookingsFile << booking.id() << '|'
                     << booking.screeningId() << '|'
                     << booking.customerName() << '|'
                     << (booking.active() ? 1 : 0) << '|'
                     << booking.totalPrice() << '|'
                     << seatsToString(booking.seats()) << '\n';
    }
    if (!bookingsFile) {
        throw std::runtime_error("Ошибка при записи файла броней");
    }
}

} // namespace cinema
