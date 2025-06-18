include(FetchContent)

FetchContent_Declare(Catch2
  URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.8.0.tar.gz
  URL_HASH SHA256=1ab2de20460d4641553addfdfe6acd4109d871d5531f8f519a52ea4926303087
  SYSTEM)
FetchContent_MakeAvailable(Catch2)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

add_executable(couderline_tests
  astigmatism_test.cpp
  balance_test.cpp
  cassegrain_test.cpp
  cell_test.cpp
  check_test.cpp
  cli_balance_test.cpp
  cli_cell_test.cpp
  cli_observing_test.cpp
  cli_reduce_test.cpp
  cli_reference_test.cpp
  cli_shop_test.cpp
  cli_telescope_test.cpp
  cli_test.cpp
  cli_test_commands_test.cpp
  cli_tolerance_test.cpp
  coating_test.cpp
  dew_test.cpp
  diagonal_test.cpp
  drawing_test.cpp
  examples_test.cpp
  eyepiece_test.cpp
  field_test.cpp
  foucault_test.cpp
  grinding_test.cpp
  ini_test.cpp
  json_test.cpp
  lap_test.cpp
  library_test.cpp
  mask_test.cpp
  measure_test.cpp
  mirror_test.cpp
  mtf_test.cpp
  performance_test.cpp
  profile_test.cpp
  progress_test.cpp
  project_test.cpp
  properties_test.cpp
  readings_test.cpp
  readme_test.cpp
  reduction_test.cpp
  report_test.cpp
  rocker_test.cpp
  ronchi_test.cpp
  sag_test.cpp
  spherometer_test.cpp
  spider_test.cpp
  startest_test.cpp
  text_test.cpp
  thermal_test.cpp
  tolerance_test.cpp
  tube_test.cpp
  units_test.cpp
  worksheet_test.cpp)
target_link_libraries(couderline_tests PRIVATE couderline::cli Catch2::Catch2WithMain)
target_include_directories(couderline_tests PRIVATE ${PROJECT_SOURCE_DIR}/src/cli)
target_compile_definitions(couderline_tests PRIVATE
  COUDERLINE_EXAMPLES="${PROJECT_SOURCE_DIR}/examples")
couderline_warnings(couderline_tests)
couderline_coverage(couderline_tests)
couderline_sanitize(couderline_tests)

catch_discover_tests(couderline_tests)
