cmake_minimum_required(VERSION 3.24)

project(lab04_containers VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

find_package(Boost 1.74 CONFIG QUIET)
if(Boost_FOUND)
    message(STATUS "Using system Boost ${Boost_VERSION}")
    set(LAB_BOOST_TARGET Boost::headers)
else()
    message(STATUS "System Boost not found - downloading Boost 1.87.0 (container_hash)")
    set(BOOST_INCLUDE_LIBRARIES container_hash)
    set(BOOST_ENABLE_CMAKE ON)
    FetchContent_Declare(
        Boost
        URL https://github.com/boostorg/boost/releases/download/boost-1.87.0/boost-1.87.0-cmake.tar.xz
        URL_HASH SHA256=7da75f171837577a52bbf217e17f8ea576c7c246e4594d617bfde7fafd408be5
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(Boost)
    set(LAB_BOOST_TARGET Boost::container_hash)
endif()

if(MSVC)
    set(LAB_WARNINGS /W4 /permissive- /utf-8)
else()
    set(LAB_WARNINGS -Wall -Wextra -Wpedantic)
endif()

option(ENABLE_SANITIZERS "Build with AddressSanitizer and UBSan (GCC/Clang)" OFF)
if(ENABLE_SANITIZERS AND NOT MSVC)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(containers INTERFACE)
target_include_directories(containers INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_link_libraries(containers INTERFACE ${LAB_BOOST_TARGET})

add_executable(containers_demo src/main.cpp)
target_link_libraries(containers_demo PRIVATE containers)
target_compile_options(containers_demo PRIVATE ${LAB_WARNINGS})

option(BUILD_TESTS "Build unit tests" ON)
if(BUILD_TESTS)
    enable_testing()

    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(containers_tests tests/test_list.cpp tests/test_hash_map.cpp)
    target_link_libraries(containers_tests PRIVATE containers GTest::gtest_main)
    target_compile_options(containers_tests PRIVATE ${LAB_WARNINGS})

    include(GoogleTest)
    gtest_discover_tests(containers_tests)
endif()

install(TARGETS containers_demo RUNTIME DESTINATION bin)
install(DIRECTORY include/ DESTINATION include)
