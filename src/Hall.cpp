#include "cinema/Hall.h"

#include <stdexcept>
#include <utility>

namespace cinema {

Hall::Hall(std::string name, unsigned rows, unsigned seatsInRow)
    : name_(std::move(name)), rows_(rows), seatsInRow_(seatsInRow) {
    if (name_.empty() || name_.find('|') != std::string::npos) {
        throw std::invalid_argument("Некорректное название зала");
    }
    if (rows_ == 0 || rows_ > 30 || seatsInRow_ == 0 || seatsInRow_ > 50) {
        throw std::invalid_argument("Размер зала должен быть не больше 30 x 50");
    }
}

const std::string& Hall::name() const { return name_; }
unsigned Hall::rows() const { return rows_; }
unsigned Hall::seatsInRow() const { return seatsInRow_; }
unsigned Hall::capacity() const { return rows_ * seatsInRow_; }

} // namespace cinema
