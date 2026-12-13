#pragma once

#include <string>

namespace cinema {

struct SeatPosition {
    unsigned row;
    unsigned number;

    bool operator<(const SeatPosition& other) const;
    bool operator==(const SeatPosition& other) const;
};

class Seat {
public:
    Seat(unsigned row, unsigned number);
    virtual ~Seat() = default;

    unsigned row() const;
    unsigned number() const;
    SeatPosition position() const;

    virtual double price(double basePrice) const = 0;
    virtual char symbol() const = 0;
    virtual std::string category() const = 0;

private:
    unsigned row_;
    unsigned number_;
};

class StandardSeat final : public Seat {
public:
    using Seat::Seat;

    double price(double basePrice) const override;
    char symbol() const override;
    std::string category() const override;
};

class VipSeat final : public Seat {
public:
    using Seat::Seat;

    double price(double basePrice) const override;
    char symbol() const override;
    std::string category() const override;
};

} // namespace cinema
