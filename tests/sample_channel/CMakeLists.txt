cmake_minimum_required(VERSION 3.20.0)

list(APPEND ZEPHYR_MODULES "${CMAKE_CURRENT_LIST_DIR}/../../framework")

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(new_framework_sample_channel_test LANGUAGES C CXX)

target_sources(app PRIVATE src/main.cpp)
