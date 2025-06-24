#pragma once

#include <istream>
#include <ostream>
#include <string_view>

#include "args.hpp"
#include "couderline/json.hpp"
#include "couderline/project.hpp"
#include "couderline/readings.hpp"

namespace cl::cli {

/// The streams a command reads from and writes to.
struct Streams {
    std::istream& in;
    std::ostream& out;
};

/// A command of the couderline program.
struct Command {
    std::string_view name;
    std::string_view summary;
    std::string_view usage;
    /// What it prints and what its options do, shown by --help.
    std::string_view details;
    int (*run)(Args&, Streams&);
};

/// The mirror a command works on: from a mirror file named on the command line, or from
/// --diameter with --focal or --focal-ratio, and --conic, --thickness and --glass.
Project load(Args& args);

/// A JSON object that says what wrote it, for every document a command prints.
json::Value document(const std::string& kind);

/// Writes a file as given, an InputError naming it if it cannot be written.
void save(const std::string& path, const std::string& text);

/// Changes a project's screen and tester by --zones, --hole, --source, --wavelength and
/// --read-at.
void tester_options(Args& args, Project& p);

/// The mirror a command works on, with its screen and tester changed by the options above. The
/// tester's options are taken as written and applied once the mirror is known, so their checks
/// see what was given.
Project load_tested(Args& args);

/// A night from a sheet of readings: the one labelled `label`, or the last when none is named.
const foucault::Session& pick_session(const std::vector<foucault::Session>& sessions,
                                      const std::optional<std::string>& label,
                                      const std::string& sheet);

int astigmatism_command(Args& args, Streams& io);
int balance_command(Args& args, Streams& io);
int cassegrain_command(Args& args, Streams& io);
int cell_command(Args& args, Streams& io);
int check_command(Args& args, Streams& io);
int compare_command(Args& args, Streams& io);
int convert_command(Args& args, Streams& io);
int cool_command(Args& args, Streams& io);
int design_command(Args& args, Streams& io);
int dew_command(Args& args, Streams& io);
int diagonal_command(Args& args, Streams& io);
int eyepiece_command(Args& args, Streams& io);
int field_command(Args& args, Streams& io);
int glasses_command(Args& args, Streams& io);
int grind_command(Args& args, Streams& io);
int lap_command(Args& args, Streams& io);
int library_command(Args& args, Streams& io);
int mask_command(Args& args, Streams& io);
int measure_command(Args& args, Streams& io);
int mirror_command(Args& args, Streams& io);
int mtf_command(Args& args, Streams& io);
int profile_command(Args& args, Streams& io);
int reduce_command(Args& args, Streams& io);
int rocker_command(Args& args, Streams& io);
int ronchi_command(Args& args, Streams& io);
int sag_command(Args& args, Streams& io);
int sky_command(Args& args, Streams& io);
int spherometer_command(Args& args, Streams& io);
int spider_command(Args& args, Streams& io);
int startest_command(Args& args, Streams& io);
int tolerance_command(Args& args, Streams& io);
int tube_command(Args& args, Streams& io);
int worksheet_command(Args& args, Streams& io);
int zones_command(Args& args, Streams& io);

}  // namespace cl::cli
