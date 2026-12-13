#include "cinema/Cinema.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace cinema {

Cinema::Cinema(std::string name) : name_(std::move(name)) {
    if (name_.empty()) {
        throw std::invalid_argument("Название кинотеатра не может быть пустым");
    }
}

const std::string& Cinema::name() const { return name_; }
const std::vector<Screening>& Cinema::screenings() const { return screenings_; }
const std::vector<Booking>& Cinema::bookings() const { return bookings_; }

Screening& Cinema::screeningById(int id) {
    for (Screening& screening : screenings_) {
        if (screening.id() == id) {
            return screening;
        }
    }
    throw std::out_of_range("Сеанс с таким номером не найден");
}

const Screening& Cinema::screeningById(int id) const {
    for (const Screening& screening : screenings_) {
        if (screening.id() == id) {
            return screening;
        }
    }
    throw std::out_of_range("Сеанс с таким номером не найден");
}

Booking* Cinema::findBooking(int id) {
    for (Booking& booking : bookings_) {
        if (booking.id() == id) {
            return &booking;
        }
    }
    return nullptr;
}

const Booking* Cinema::findBooking(int id) const {
    for (const Booking& booking : bookings_) {
        if (booking.id() == id) {
            return &booking;
        }
    }
    return nullptr;
}

Screening& Cinema::addScreening(const Movie& movie, const Hall& hall,
                                const std::string& date, const std::string& time,
                                double basePrice) {
    screenings_.push_back(Screening(nextScreeningId_, movie, hall, date, time, basePrice));
    ++nextScreeningId_;
    return screenings_.back();
}

Booking& Cinema::createBooking(int screeningId, const std::string& customerName,
                               const std::vector<SeatPosition>& positions) {
    Screening& screening = screeningById(screeningId);
    const double totalPrice = screening.reserve(positions);
    try {
        bookings_.emplace_back(nextBookingId_, screeningId, customerName, positions, totalPrice);
    } catch (...) {
        screening.release(positions);
        throw;
    }
    ++nextBookingId_;
    return bookings_.back();
}

void Cinema::cancelBooking(int bookingId) {
    Booking* booking = findBooking(bookingId);
    if (booking == nullptr) {
        throw std::out_of_range("Бронь с таким номером не найдена");
    }
    if (!booking->active()) {
        throw std::runtime_error("Бронь уже отменена");
    }

    Screening& screening = screeningById(booking->screeningId());
    screening.release(booking->seats());
    booking->cancel();
}

void Cinema::restoreScreening(int id, const Movie& movie, const Hall& hall,
                              const std::string& date, const std::string& time,
                              double basePrice,
                              const std::vector<SeatPosition>& occupied) {
    Screening screening(id, movie, hall, date, time, basePrice);
    if (!occupied.empty()) {
        screening.reserve(occupied);
    }
    screenings_.push_back(std::move(screening));
    nextScreeningId_ = std::max(nextScreeningId_, id + 1);
}

void Cinema::restoreBooking(int id, int screeningId, const std::string& customerName,
                            const std::vector<SeatPosition>& positions,
                            double totalPrice, bool active) {
    screeningById(screeningId);
    bookings_.emplace_back(id, screeningId, customerName, positions, totalPrice, active);
    nextBookingId_ = std::max(nextBookingId_, id + 1);
}

} // namespace cinema
