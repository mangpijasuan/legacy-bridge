cmake_minimum_required(VERSION 3.20)
project(legacybridge_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LEGACYBRIDGE_ENABLE_SANITIZERS "Enable ASan and UBSan for debug/test builds" ON)
option(LEGACYBRIDGE_BUILD_TESTS "Build Catch2 unit and boundary tests" ON)

add_library(legacybridge_core STATIC
    src/overpunch.cpp
)

target_include_directories(legacybridge_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(legacybridge_core
    PUBLIC
        -Wall
        -Wextra
        -Wpedantic
        -Werror
        -Wconversion
        -Wsign-conversion
        -Wshadow
        -Wnon-virtual-dtor
)

if(LEGACYBRIDGE_ENABLE_SANITIZERS)
    target_compile_options(legacybridge_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(legacybridge_core PUBLIC -fsanitize=address,undefined)
endif()

if(LEGACYBRIDGE_BUILD_TESTS)
    enable_testing()
    find_package(Catch2 3 REQUIRED)

    add_executable(legacybridge_tests
        tests/test_overpunch.cpp
    )

    target_link_libraries(legacybridge_tests
        PRIVATE
            legacybridge_core
            Catch2::Catch2WithMain
    )

    include(CTest)
    include(Catch)
    catch_discover_tests(legacybridge_tests)
endif()
