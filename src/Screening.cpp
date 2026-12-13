#include "cinema/Screening.h"

#include <regex>
#include <stdexcept>

namespace cinema {
namespace {

void checkDateTime(const std::string& date, const std::string& time) {
    const std::regex datePattern("\\d{4}-\\d{2}-\\d{2}");
    const std::regex timePattern("\\d{2}:\\d{2}");
    if (!std::regex_match(date, datePattern) || !std::regex_match(time, timePattern)) {
        throw std::invalid_argument("Дата задаётся как ГГГГ-ММ-ДД, время — как ЧЧ:ММ");
    }

    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    const int hour = std::stoi(time.substr(0, 2));
    const int minute = std::stoi(time.substr(3, 2));
    if (month < 1 || month > 12 || day < 1 || day > 31 ||
        hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        throw std::invalid_argument("Некорректная дата или время сеанса");
    }
}

} // namespace

Screening::Screening(int id, const Movie& movie, const Hall& hall,
                     const std::string& date, const std::string& time, double basePrice)
    : id_(id), movie_(movie), hall_(hall), date_(date), time_(time), basePrice_(basePrice) {
    if (id_ <= 0) {
        throw std::invalid_argument("Идентификатор сеанса должен быть положительным");
    }
    checkDateTime(date_, time_);
    if (basePrice_ <= 0) {
        throw std::invalid_argument("Цена билета должна быть положительной");
    }

    for (unsigned row = 1; row <= hall_.rows(); ++row) {
        for (unsigned number = 1; number <= hall_.seatsInRow(); ++number) {
            if (row == hall_.rows()) {
                seats_.push_back(std::make_unique<VipSeat>(row, number));
            } else {
                seats_.push_back(std::make_unique<StandardSeat>(row, number));
            }
        }
    }
}

int Screening::id() const { return id_; }
const Movie& Screening::movie() const { return movie_; }
const Hall& Screening::hall() const { return hall_; }
const std::string& Screening::date() const { return date_; }
const std::string& Screening::time() const { return time_; }
double Screening::basePrice() const { return basePrice_; }
const std::vector<std::unique_ptr<Seat>>& Screening::seats() const { return seats_; }
const std::set<SeatPosition>& Screening::occupiedSeats() const { return occupied_; }

const Seat& Screening::findSeat(const SeatPosition& position) const {
    if (position.row == 0 || position.row > hall_.rows() ||
        position.number == 0 || position.number > hall_.seatsInRow()) {
        throw std::out_of_range("Такого места нет в зале");
    }
    const size_t index = (position.row - 1) * hall_.seatsInRow() + position.number - 1;
    return *seats_[index];
}

bool Screening::isOccupied(const SeatPosition& position) const {
    findSeat(position);
    return occupied_.find(position) != occupied_.end();
}

size_t Screening::availableCount() const { return seats_.size() - occupied_.size(); }

double Screening::priceFor(const SeatPosition& position) const {
    return findSeat(position).price(basePrice_);
}

double Screening::reserve(const std::vector<SeatPosition>& positions) {
    if (positions.empty()) {
        throw std::invalid_argument("Нужно выбрать хотя бы одно место");
    }

    std::set<SeatPosition> checked;
    double total = 0.0;
    for (const SeatPosition& position : positions) {
        const Seat& seat = findSeat(position);
        if (!checked.insert(position).second) {
            throw std::invalid_argument("Одно место указано дважды");
        }
        if (occupied_.find(position) != occupied_.end()) {
            throw std::runtime_error("Место уже забронировано");
        }
        total += seat.price(basePrice_);
    }

    occupied_.insert(checked.begin(), checked.end());
    return total;
}

void Screening::release(const std::vector<SeatPosition>& positions) {
    for (const SeatPosition& position : positions) {
        occupied_.erase(position);
    }
}

} // namespace cinema
