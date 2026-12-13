#pragma once

#include "cinema/Booking.h"
#include "cinema/Screening.h"

#include <string>
#include <vector>

namespace cinema {

    // Central manager that owns all screenings and bookings
    class Cinema {
    public:
        explicit Cinema(std::string name);

        const std::string& name() const;
        const std::vector<Screening>& screenings() const;
        const std::vector<Booking>& bookings() const;

        // Throws std::out_of_range if the id does not exist
        Screening& screeningById(int id);
        const Screening& screeningById(int id) const;

        // Returns nullptr when the booking is not found
        Booking* findBooking(int id);
        const Booking* findBooking(int id) const;

        // Creates a new screening and returns a reference to it
        Screening& addScreening(const Movie& movie, const Hall& hall,
            const std::string& date, const std::string& time,
            double basePrice);

        // Reserves seats and creates a booking; rolls back seats on failure
        Booking& createBooking(int screeningId, const std::string& customerName,
            const std::vector<SeatPosition>& positions);

        // Frees the seats and marks the booking as cancelled
        void cancelBooking(int bookingId);

        // Used by DataStore when loading from files
        void restoreScreening(int id, const Movie& movie, const Hall& hall,
            const std::string& date, const std::string& time,
            double basePrice,
            const std::vector<SeatPosition>& occupied);
        void restoreBooking(int id, int screeningId, const std::string& customerName,
            const std::vector<SeatPosition>& positions,
            double totalPrice, bool active);

    private:
        std::string name_;
        std::vector<Screening> screenings_;
        std::vector<Booking> bookings_;
        int nextScreeningId_ = 1;
        int nextBookingId_ = 1;
    };

} // namespace cinema