#pragma once

#include <string>

namespace cinema {

    // Describes a cinema hall
    class Hall {
    public:
        // Needed for storing halls in containers
        Hall() = default;

        // Creates a hall with the given dimensions
        Hall(std::string name, unsigned rows, unsigned seatsInRow);

        const std::string& name() const;
        unsigned rows() const;
        unsigned seatsInRow() const;

        // Total number of seats in the hall
        unsigned capacity() const;

    private:
        std::string name_;
        unsigned rows_ = 0;
        unsigned seatsInRow_ = 0;
    };

} // namespace cinema