include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(cinema_tests cinema_tests.cpp)
target_link_libraries(cinema_tests PRIVATE cinema_lib GTest::gtest_main)

if(MSVC)
    target_compile_options(cinema_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(cinema_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(GoogleTest)
gtest_discover_tests(cinema_tests)
