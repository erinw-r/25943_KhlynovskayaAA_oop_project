#include "cinema/Cinema.h"
#include "cinema/DataStore.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <vector>

using cinema::Booking;
using cinema::Cinema;
using cinema::DataStore;
using cinema::Hall;
using cinema::Movie;
using cinema::Screening;
using cinema::SeatPosition;
using cinema::StandardSeat;
using cinema::VipSeat;

namespace {

Screening makeScreening() {
    return Screening(1, Movie(1, "Тихий огонь", "драма", 104, 12),
                     Hall("Основной зал", 6, 8), "2026-12-15", "17:30", 300.0);
}

TEST(SeatTest, CategoriesHaveDifferentPrices) {
    const StandardSeat standard(1, 1);
    const VipSeat vip(6, 8);
    EXPECT_DOUBLE_EQ(300.0, standard.price(300.0));
    EXPECT_DOUBLE_EQ(450.0, vip.price(300.0));
    EXPECT_EQ('O', standard.symbol());
    EXPECT_EQ('V', vip.symbol());
}

TEST(HallTest, RejectsWrongSize) {
    EXPECT_THROW(Hall("Пустой", 0, 8), std::invalid_argument);
    EXPECT_THROW(Hall("Широкий", 6, 100), std::invalid_argument);
}

TEST(ScreeningTest, CalculatesPriceForSeveralSeats) {
    Screening screening = makeScreening();
    const std::vector<SeatPosition> positions{{1, 1}, {6, 8}};
    EXPECT_DOUBLE_EQ(750.0, screening.reserve(positions));
    EXPECT_EQ(46, screening.availableCount());
    EXPECT_TRUE(screening.isOccupied(SeatPosition{1, 1}));
}

TEST(ScreeningTest, DoesNotReserveSeatTwice) {
    Screening screening = makeScreening();
    screening.reserve(std::vector<SeatPosition>{{2, 3}});
    EXPECT_THROW(screening.reserve(std::vector<SeatPosition>{{2, 3}}), std::runtime_error);
    EXPECT_EQ(47, screening.availableCount());
}

TEST(ScreeningTest, FailedGroupRequestDoesNotChangeHall) {
    Screening screening = makeScreening();
    const std::vector<SeatPosition> positions{{1, 1}, {1, 1}};
    EXPECT_THROW(screening.reserve(positions), std::invalid_argument);
    EXPECT_EQ(48, screening.availableCount());
}

TEST(ScreeningTest, RejectsSeatOutsideHall) {
    Screening screening = makeScreening();
    EXPECT_THROW(screening.reserve(std::vector<SeatPosition>{{7, 1}}), std::out_of_range);
    EXPECT_THROW(screening.priceFor(SeatPosition{1, 9}), std::out_of_range);
}

TEST(CinemaTest, CreatesAndCancelsBooking) {
    Cinema cinema("Малый зал");
    cinema.addScreening(Movie(1, "Тихий огонь", "драма", 104, 12),
                        Hall("Основной зал", 6, 8), "2026-12-15", "17:30", 300.0);
    const Booking& booking = cinema.createBooking(1, "Иван Петров", {{2, 4}, {2, 5}});
    EXPECT_EQ(1, booking.id());
    EXPECT_DOUBLE_EQ(600.0, booking.totalPrice());
    EXPECT_EQ(46, cinema.screeningById(1).availableCount());

    cinema.cancelBooking(1);
    EXPECT_EQ(48, cinema.screeningById(1).availableCount());
    EXPECT_FALSE(cinema.findBooking(1)->active());
    EXPECT_THROW(cinema.cancelBooking(1), std::runtime_error);
}

TEST(CinemaTest, RejectsUnknownIds) {
    Cinema cinema("Малый зал");
    EXPECT_THROW(cinema.screeningById(10), std::out_of_range);
    EXPECT_THROW(cinema.cancelBooking(10), std::out_of_range);
}

TEST(DataStoreTest, SavesAndRestoresState) {
    const std::filesystem::path directory =
        std::filesystem::temp_directory_path() / "cinema_coursework_test_data";
    std::filesystem::remove_all(directory);

    Cinema cinema("Малый зал");
    cinema.addScreening(Movie(1, "Тихий огонь", "драма", 104, 12),
                        Hall("Основной зал", 6, 8), "2026-12-15", "17:30", 300.0);
    cinema.createBooking(1, "Иван Петров", {{1, 1}, {6, 8}});
    cinema.createBooking(1, "Анна Смирнова", {{2, 2}});
    cinema.cancelBooking(2);

    const DataStore store(directory.string());
    store.save(cinema);

    Cinema restored("Малый зал");
    store.load(restored);
    ASSERT_EQ(1, restored.screenings().size());
    ASSERT_EQ(2, restored.bookings().size());
    EXPECT_EQ(46, restored.screeningById(1).availableCount());
    EXPECT_TRUE(restored.findBooking(1)->active());
    EXPECT_FALSE(restored.findBooking(2)->active());
    EXPECT_DOUBLE_EQ(750.0, restored.findBooking(1)->totalPrice());

    const Booking& newBooking = restored.createBooking(1, "Новый посетитель", {{3, 3}});
    EXPECT_EQ(3, newBooking.id());
    std::filesystem::remove_all(directory);
}

TEST(MovieTest, ValidatesFields) {
    EXPECT_THROW(Movie(1, "", "драма", 100, 12), std::invalid_argument);
    EXPECT_THROW(Movie(1, "Фильм", "драма", 0, 12), std::invalid_argument);
    EXPECT_THROW(Movie(1, "Фильм", "драма", 100, 30), std::invalid_argument);
}

} // namespace
