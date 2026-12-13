#pragma once

#include "cinema/Cinema.h"

#include <string>

namespace cinema {

    // Handles persistence: saves and loads cinema state from text files
    class DataStore {
    public:
        // directory is the path to the folder containing data files
        explicit DataStore(std::string directory);

        // Reads screenings.txt and bookings.txt into the cinema object
        void load(Cinema& cinema) const;

        // Writes the current cinema state to the data directory
        void save(const Cinema& cinema) const;

    private:
        std::string directory_;
    };

} // namespace cinema