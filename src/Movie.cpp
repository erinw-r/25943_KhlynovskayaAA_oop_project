#include "cinema/Movie.h"

#include <stdexcept>
#include <utility>

namespace cinema {

Movie::Movie(int id, std::string title, std::string genre,
             unsigned duration, unsigned ageLimit)
    : id_(id), title_(std::move(title)), genre_(std::move(genre)),
      duration_(duration), ageLimit_(ageLimit) {
    if (id_ < 0) {
        throw std::invalid_argument("Идентификатор фильма не может быть отрицательным");
    }
    if (title_.empty() || title_.find('|') != std::string::npos) {
        throw std::invalid_argument("Некорректное название фильма");
    }
    if (genre_.empty() || genre_.find('|') != std::string::npos) {
        throw std::invalid_argument("Некорректный жанр фильма");
    }
    if (duration_ == 0 || duration_ > 600) {
        throw std::invalid_argument("Длительность должна быть от 1 до 600 минут");
    }
    if (ageLimit_ > 21) {
        throw std::invalid_argument("Некорректное возрастное ограничение");
    }
}

int Movie::id() const { return id_; }
const std::string& Movie::title() const { return title_; }
const std::string& Movie::genre() const { return genre_; }
unsigned Movie::duration() const { return duration_; }
unsigned Movie::ageLimit() const { return ageLimit_; }

std::ostream& operator<<(std::ostream& out, const Movie& movie) {
    out << movie.title() << " (" << movie.genre() << ", "
        << movie.duration() << " мин, " << movie.ageLimit() << "+)";
    return out;
}

} // namespace cinema
