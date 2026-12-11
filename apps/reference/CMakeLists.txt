cmake_minimum_required(VERSION 3.20.0)

# Discover only modules explicitly supplied to this application.
list(APPEND ZEPHYR_MODULES "${CMAKE_CURRENT_LIST_DIR}/../../framework")
list(APPEND BOARD_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(new_framework_reference LANGUAGES C CXX)

target_sources(app PRIVATE src/main.cpp)
add_subdirectory(../../components/sim_sampler sim_sampler)
add_subdirectory(../../components/controller controller)
