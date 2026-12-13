#include "cinema/Booking.h"

#include <iomanip>
#include <stdexcept>
#include <utility>

namespace cinema {

Booking::Booking(int id, int screeningId, std::string customerName,
                 const std::vector<SeatPosition>& seats, double totalPrice, bool active)
    : id_(id), screeningId_(screeningId), customerName_(std::move(customerName)),
      seats_(seats), totalPrice_(totalPrice), active_(active) {
    if (id_ <= 0 || screeningId_ <= 0) {
        throw std::invalid_argument("Некорректный идентификатор брони или сеанса");
    }
    if (customerName_.empty() || customerName_.size() > 60 ||
        customerName_.find('|') != std::string::npos) {
        throw std::invalid_argument("Некорректное имя посетителя");
    }
    if (seats_.empty() || totalPrice_ <= 0) {
        throw std::invalid_argument("В брони должно быть хотя бы одно оплаченное место");
    }
}

int Booking::id() const { return id_; }
int Booking::screeningId() const { return screeningId_; }
const std::string& Booking::customerName() const { return customerName_; }
const std::vector<SeatPosition>& Booking::seats() const { return seats_; }
double Booking::totalPrice() const { return totalPrice_; }
bool Booking::active() const { return active_; }

void Booking::cancel() {
    if (!active_) {
        throw std::runtime_error("Бронь уже отменена");
    }
    active_ = false;
}

std::ostream& operator<<(std::ostream& out, const Booking& booking) {
    out << "Бронь №" << booking.id() << ", сеанс №" << booking.screeningId()
        << ", " << booking.customerName() << ", места: ";
    for (size_t i = 0; i < booking.seats().size(); ++i) {
        if (i != 0) {
            out << ", ";
        }
        out << booking.seats()[i].row << ":" << booking.seats()[i].number;
    }
    out << ", сумма " << std::fixed << std::setprecision(2) << booking.totalPrice()
        << " руб., " << (booking.active() ? "действует" : "отменена");
    return out;
}

} // namespace cinema
