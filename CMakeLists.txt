cmake_minimum_required(VERSION 3.25)

project(couderline
  VERSION 0.2.0
  DESCRIPTION "Telescope mirror making: figuring, the Foucault test, and the telescope around it"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(COUDERLINE_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
option(COUDERLINE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

include(cmake/Warnings.cmake)
include(cmake/Coverage.cmake)
include(cmake/Sanitizers.cmake)
include(GNUInstallDirs)

add_library(couderline_core
  src/astigmatism.cpp
  src/balance.cpp
  src/cassegrain.cpp
  src/cell.cpp
  src/check.cpp
  src/coating.cpp
  src/dew.cpp
  src/diagonal.cpp
  src/drawing.cpp
  src/eyepiece.cpp
  src/field.cpp
  src/foucault.cpp
  src/grinding.cpp
  src/ini.cpp
  src/json.cpp
  src/lap.cpp
  src/library.cpp
  src/mask.cpp
  src/measure.cpp
  src/mirror.cpp
  src/mtf.cpp
  src/performance.cpp
  src/profile.cpp
  src/progress.cpp
  src/project.cpp
  src/readings.cpp
  src/reduction.cpp
  src/report.cpp
  src/rocker.cpp
  src/ronchi.cpp
  src/sag.cpp
  src/spherometer.cpp
  src/spider.cpp
  src/startest.cpp
  src/text.cpp
  src/thermal.cpp
  src/tolerance.cpp
  src/tube.cpp
  src/units.cpp
  src/worksheet.cpp)
add_library(couderline::core ALIAS couderline_core)
configure_file(cmake/templates/version.hpp.in
  ${PROJECT_BINARY_DIR}/generated/couderline/version.hpp @ONLY)
target_include_directories(couderline_core PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/generated>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(couderline_core PUBLIC cxx_std_20)
couderline_warnings(couderline_core)
couderline_coverage(couderline_core)
couderline_sanitize(couderline_core)

add_library(couderline_cli
  src/cli/args.cpp
  src/cli/cli.cpp
  src/cli/common.cpp
  src/cli/mirror_commands.cpp
  src/cli/observing_commands.cpp
  src/cli/reduce_commands.cpp
  src/cli/reference_commands.cpp
  src/cli/shop_commands.cpp
  src/cli/telescope_commands.cpp
  src/cli/test_commands.cpp)
add_library(couderline::cli ALIAS couderline_cli)
target_link_libraries(couderline_cli PUBLIC couderline::core)
couderline_warnings(couderline_cli)
couderline_coverage(couderline_cli)
couderline_sanitize(couderline_cli)

add_executable(couderline src/cli/main.cpp)
target_link_libraries(couderline PRIVATE couderline::cli)
couderline_warnings(couderline)
couderline_coverage(couderline)
couderline_sanitize(couderline)

install(TARGETS couderline RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS couderline_core EXPORT couderlineTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/couderline DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES ${PROJECT_BINARY_DIR}/generated/couderline/version.hpp
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/couderline)
install(EXPORT couderlineTargets NAMESPACE couderline::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/couderline)
install(FILES cmake/couderlineConfig.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/couderline)

if(COUDERLINE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
