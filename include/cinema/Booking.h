#pragma once

#include "cinema/Seat.h"

#include <ostream>
#include <string>
#include <vector>

namespace cinema {

// Represents a seat reservation for a specific screening
class Booking {
public:
    // Creates a booking; active is true by default
    Booking(int id, int screeningId, std::string customerName,
            const std::vector<SeatPosition>& seats, double totalPrice,
            bool active = true);

    int id() const;
    int screeningId() const;
    const std::string& customerName() const;
    const std::vector<SeatPosition>& seats() const;
    double totalPrice() const;
    bool active() const;

    // Marks this booking as cancelled
    void cancel();

private:
    int id_;
    int screeningId_;
    std::string customerName_;
    std::vector<SeatPosition> seats_;
    double totalPrice_;
    bool active_;
};

// Prints booking details to the output stream
std::ostream& operator<<(std::ostream& out, const Booking& booking);

} // namespace cinema
