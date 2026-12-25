cmake_minimum_required(VERSION 3.20...3.24)

project(smart_ptr_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(smart_ptr_tests tests.cpp)
target_link_libraries(smart_ptr_tests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(smart_ptr_tests)
