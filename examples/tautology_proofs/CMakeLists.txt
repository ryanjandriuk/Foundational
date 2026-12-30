cmake_minimum_required(VERSION 3.20)

if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(FoundationalTautologyProofs LANGUAGES CXX)
    find_package(Foundational 0.1 CONFIG REQUIRED)
endif()

add_executable(FoundationalTautologyProofs main.cpp)
target_compile_features(FoundationalTautologyProofs PRIVATE cxx_std_20)
target_link_libraries(FoundationalTautologyProofs PRIVATE Foundational::Foundational)
