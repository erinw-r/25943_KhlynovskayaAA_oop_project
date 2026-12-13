#pragma once

#include <ostream>
#include <string>

namespace cinema {

class Movie {
public:
    Movie() = default;
    Movie(int id, std::string title, std::string genre,
          unsigned duration, unsigned ageLimit);

    int id() const;
    const std::string& title() const;
    const std::string& genre() const;
    unsigned duration() const;
    unsigned ageLimit() const;

private:
    int id_ = 0;
    std::string title_;
    std::string genre_;
    unsigned duration_ = 0;
    unsigned ageLimit_ = 0;
};

std::ostream& operator<<(std::ostream& out, const Movie& movie);

} // namespace cinema
