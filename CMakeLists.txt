cmake_minimum_required(VERSION 3.20)
project(lab_5_OOP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Enable AddressSanitizer" OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
    if(ENABLE_SANITIZERS)
        add_compile_options(/fsanitize=address)
        add_link_options(/INCREMENTAL:NO)
    endif()
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    if(ENABLE_SANITIZERS)
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
endif()

add_library(lab5_lib event.cpp selector.cpp selection.cpp event_tree.cpp)
target_include_directories(lab5_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(lab5 main.cpp)
target_link_libraries(lab5 PRIVATE lab5_lib)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(lab5_tests tests.cpp)
    target_link_libraries(lab5_tests PRIVATE lab5_lib GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(lab5_tests)
endif()
