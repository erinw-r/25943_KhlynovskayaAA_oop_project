cmake_minimum_required(VERSION 3.14 FATAL_ERROR)
project(cinema_coursework VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(cinema_lib STATIC
    src/Movie.cpp
    src/Seat.cpp
    src/Hall.cpp
    src/Screening.cpp
    src/Booking.cpp
    src/Cinema.cpp
    src/DataStore.cpp
)
target_include_directories(cinema_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(cinema src/main.cpp)
target_link_libraries(cinema PRIVATE cinema_lib)

if(MSVC)
    target_compile_options(cinema_lib PRIVATE /W4 /utf-8)
    target_compile_options(cinema PRIVATE /W4 /utf-8)
else()
    target_compile_options(cinema_lib PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(cinema PRIVATE -Wall -Wextra -Wpedantic)
endif()

option(BUILD_GUI "Build Qt Widgets application" ON)
option(BUILD_TESTING "Build tests" OFF)
include(CTest)
if(BUILD_GUI)
    add_subdirectory(gui)
endif()
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
