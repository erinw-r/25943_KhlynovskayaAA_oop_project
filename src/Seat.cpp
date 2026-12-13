#include "cinema/Seat.h"

#include <stdexcept>

namespace cinema {

bool SeatPosition::operator<(const SeatPosition& other) const {
    if (row != other.row) {
        return row < other.row;
    }
    return number < other.number;
}

bool SeatPosition::operator==(const SeatPosition& other) const {
    return row == other.row && number == other.number;
}

Seat::Seat(unsigned row, unsigned number) : row_(row), number_(number) {
    if (row_ == 0 || number_ == 0) {
        throw std::invalid_argument("Ряд и место нумеруются с единицы");
    }
}

unsigned Seat::row() const { return row_; }
unsigned Seat::number() const { return number_; }
SeatPosition Seat::position() const { return SeatPosition{row_, number_}; }

double StandardSeat::price(double basePrice) const { return basePrice; }
char StandardSeat::symbol() const { return 'O'; }
std::string StandardSeat::category() const { return "обычное"; }

double VipSeat::price(double basePrice) const { return basePrice * 1.5; }
char VipSeat::symbol() const { return 'V'; }
std::string VipSeat::category() const { return "VIP"; }

} // namespace cinema
