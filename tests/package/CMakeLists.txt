# A project that uses an installed couderline, as CI builds it to check the package works.
cmake_minimum_required(VERSION 3.25)
project(couderline_consumer LANGUAGES CXX)

find_package(couderline REQUIRED)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE couderline::couderline_core)
