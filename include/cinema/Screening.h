#pragma once

#include "cinema/Hall.h"
#include "cinema/Movie.h"
#include "cinema/Seat.h"

#include <memory>
#include <set>
#include <vector>

namespace cinema {

class Screening {
public:
    Screening(int id, const Movie& movie, const Hall& hall,
              const std::string& date, const std::string& time, double basePrice);

    Screening(const Screening&) = delete;
    Screening& operator=(const Screening&) = delete;
    Screening(Screening&&) noexcept = default;
    Screening& operator=(Screening&&) noexcept = default;

    int id() const;
    const Movie& movie() const;
    const Hall& hall() const;
    const std::string& date() const;
    const std::string& time() const;
    double basePrice() const;
    const std::vector<std::unique_ptr<Seat>>& seats() const;
    const std::set<SeatPosition>& occupiedSeats() const;

    bool isOccupied(const SeatPosition& position) const;
    size_t availableCount() const;
    double priceFor(const SeatPosition& position) const;
    double reserve(const std::vector<SeatPosition>& positions);
    void release(const std::vector<SeatPosition>& positions);

private:
    const Seat& findSeat(const SeatPosition& position) const;

    int id_;
    Movie movie_;
    Hall hall_;
    std::string date_;
    std::string time_;
    double basePrice_;
    std::vector<std::unique_ptr<Seat>> seats_;
    std::set<SeatPosition> occupied_;
};

} // namespace cinema
