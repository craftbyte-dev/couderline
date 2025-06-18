#include <string>

#include <catch2/catch_test_macros.hpp>

#include "cli_support.hpp"

using cli_test::run;

TEST_CASE("a tube for the six inch") {
    auto mirror = cli_test::scratch("tube.ini", cli_test::six_inch);
    auto r = run({"tube", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(
        r.out.starts_with("part                     millimetres\n"
                          "tube inside                    202.4\n"));
    CHECK(r.out.find("diagonal to focus              179.2\n") != std::string::npos);
    CHECK(r.out.find("diagonal 38.0 mm minor axis, 53.7 mm major") != std::string::npos);
    CHECK(r.out.find("blocks 25% of the diameter, 6.2% of the light") != std::string::npos);
}

TEST_CASE("a tube with the diagonal the file names") {
    std::string text = std::string(cli_test::six_inch) + "[tube]\ndiagonal = 44 mm\n";
    auto r = run({"tube", cli_test::scratch("tube2.ini", text)});
    CHECK(r.out.find("diagonal 44.0 mm minor axis") != std::string::npos);
    std::string small = std::string(cli_test::six_inch) + "[tube]\ndiagonal = 15 mm\n";
    auto s = run({"tube", cli_test::scratch("tube3.ini", small)});
    CHECK(s.status == cl::cli::failed);
    CHECK(s.err.find("a 15.0 mm diagonal is smaller than the 22.4 mm cone it must catch") !=
          std::string::npos);
}

TEST_CASE("a diagonal for a throw") {
    auto r = run({"diagonal", "--diameter", "6in", "--focal-ratio", "8", "--throw", "150mm",
                  "--field", "12mm"});
    CHECK(r.status == cl::cli::ok);
    CHECK(
        r.out.starts_with("29.3 mm lights the field asked for; the stock size:\n"
                          "diagonal 32.0 mm minor axis"));
    CHECK(run({"diagonal", "--diameter", "6in", "--focal-ratio", "8"}).status == cl::cli::usage);
    CHECK(run({"diagonal", "--diameter", "6in", "--focal-ratio", "8", "--throw", "900mm"}).status ==
          cl::cli::failed);
}

TEST_CASE("a Dall-Kirkham from an eight inch f/3") {
    auto r = run({"cassegrain", "--diameter", "200mm", "--focal-ratio", "3", "--system-ratio", "12",
                  "--back", "150mm", "--kind", "dall-kirkham"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("secondary magnification              4.00") != std::string::npos);
    CHECK(r.out.find("primary to secondary, mm            450.0") != std::string::npos);
    CHECK(r.out.find("secondary conic                     0.000") != std::string::npos);
    CHECK(r.out.find("primary conic                      -0.707") != std::string::npos);
    CHECK(
        r.out.ends_with("  couderline zones --diameter 200.0mm --focal 600.0mm --conic -0.707\n"));
    // the command it gives runs
    auto zones = run({"zones", "--diameter", "200.0mm", "--focal", "600.0mm", "--conic", "-0.707"});
    CHECK(zones.status == cl::cli::ok);
}

TEST_CASE("a Cassegrain asked wrongly") {
    CHECK(run({"cassegrain", "--diameter", "200mm", "--focal-ratio", "3"}).status ==
          cl::cli::usage);
    CHECK(run({"cassegrain", "--diameter", "200mm", "--focal-ratio", "3", "--system-ratio", "12",
               "--kind", "schmidt"})
              .status == cl::cli::failed);
    auto big =
        run({"cassegrain", "--diameter", "200mm", "--focal-ratio", "4", "--system-ratio", "6.5"});
    CHECK(big.status == cl::cli::findings);
}

TEST_CASE("a Cassegrain as JSON, with a field") {
    auto r = run({"cassegrain", "--diameter", "200mm", "--focal-ratio", "3", "--system-focal",
                  "2400mm", "--back", "150mm", "--field", "20mm", "--json"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("\"kind\": \"classical\",\n  \"magnification\": 4.0,") != std::string::npos);
    // the field's chief rays widen the secondary by 20 mm times 450 over 2400
    CHECK(r.out.find("\"secondaryDiameter\": 53.75,") != std::string::npos);
    CHECK(r.out.find("\"secondaryConic\": -2.777777778") != std::string::npos);
}

TEST_CASE("the tube as JSON") {
    auto mirror = cli_test::scratch("tubej.ini", cli_test::six_inch);
    auto r = run({"tube", mirror, "--json"});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("\"kind\": \"tube\",\n  \"inside\": 202.4,") != std::string::npos);
    CHECK(r.out.find("\"minor\": 38.0,") != std::string::npos);
}

TEST_CASE("a damp night and the heaters it wants") {
    auto r =
        run({"dew", "--air", "8C", "--humidity", "85%", "--diagonal", "38mm", "--finder", "50mm"});
    CHECK(r.status == cl::cli::findings);
    CHECK(r.out ==
          "dew point 5.6 C, 2.4 C below the air\n"
          "diagonal, 38.0 mm: 0.20 W, 17 mA at 12 V\n"
          "finder, 50.0 mm: 0.52 W, 43 mA at 12 V\n"
          "anything that sees the sky will dew tonight: give it a shield or a heater\n");
}

TEST_CASE("a dry night, a close one and a frosty one") {
    auto dry = run({"dew", "--air", "12C", "--humidity", "62", "--diagonal", "38mm"});
    CHECK(dry.status == cl::cli::ok);
    CHECK(dry.out.find("diagonal, 38.0 mm: stays clear unheated\n") != std::string::npos);
    auto close = run({"dew", "--air", "12C", "--humidity", "70%"});
    CHECK(close.out.find("close to dewing") != std::string::npos);
    auto frost = run({"dew", "--air", "-10C", "--humidity", "95%"});
    CHECK(frost.out.find("frost point -9.5 C, above the air: frost is forming\n") !=
          std::string::npos);
    auto five =
        run({"dew", "--air", "28F", "--humidity", "90%", "--finder", "30mm", "--volts", "5"});
    CHECK(five.out.find("finder, 30.0 mm: 0.28 W, 57 mA at 5 V\n") != std::string::npos);
}

TEST_CASE("dew wants the air and its humidity") {
    CHECK(run({"dew", "--air", "8C"}).status == cl::cli::usage);
    CHECK(run({"dew", "--air", "8C", "--humidity", "damp"}).status == cl::cli::usage);
    CHECK(run({"dew", "--air", "8C", "--humidity", "120%"}).status == cl::cli::failed);
    CHECK(run({"dew", "--air", "8C", "--humidity", "80%", "--volts", "0"}).status ==
          cl::cli::usage);
}

TEST_CASE("the dew point as JSON") {
    auto r = run({"dew", "--air", "8C", "--humidity", "85%", "--finder", "50mm", "--json"});
    CHECK(r.status == cl::cli::findings);
    CHECK(r.out.find("\"dewPoint\": 5.630143742,\n  \"frost\": false,\n  \"parts\": [\n    {\n"
                     "      \"part\": \"finder\",\n      \"size\": 50.0,") != std::string::npos);
}

TEST_CASE("the spider on the six inch") {
    auto mirror = cli_test::scratch("spider.ini", cli_test::six_inch);
    auto r = run({"spider", mirror});
    CHECK(r.status == cl::cli::ok);
    CHECK(r.out.find("4 straight vanes 0.5 mm wide block ") != std::string::npos);
    CHECK(r.out.find("4 spikes on a bright star, each reaching about 305 times the Airy disc's "
                     "radius\n") != std::string::npos);
}

TEST_CASE("curved vanes, and vanes too wide") {
    auto curved = run({"spider", "--diameter", "6in", "--focal-ratio", "8", "--vanes", "3",
                       "--curved", "--width", "1mm", "--obstruction", "0.25"});
    CHECK(curved.out.find("3 curved vanes 1.0 mm wide block 1.00% of the light\nno spikes") !=
          std::string::npos);
    CHECK(curved.out.find("the diagonal's shadow takes 6.2%") != std::string::npos);
    auto wide = run({"spider", "--diameter", "6in", "--focal-ratio", "8", "--width", "4mm"});
    CHECK(wide.status == cl::cli::findings);
    CHECK(wide.out.find("thinner vanes hold a diagonal as well") != std::string::npos);
    CHECK(run({"spider", "--diameter", "6in", "--focal-ratio", "8", "--vanes", "9"}).status ==
          cl::cli::usage);
}
