#include "couderline/cli.hpp"

#include <array>
#include <string>

#include "commands.hpp"
#include "couderline/error.hpp"
#include "couderline/units.hpp"
#include "couderline/version.hpp"

namespace cl::cli {
namespace {

constexpr std::array<Command, 34> commands{{
    {"astigmatism", "astigmatism from the null on two diameters, and whose it is",
     "FILE --difference LEN [--turned LEN] [--json]",
     "Works out the astigmatism from the --difference in where the knife nulls one diameter of the "
     "mirror and the diameter across it, read with the tester's source. Read it again with the "
     "mirror turned a quarter turn on its stand and give that as --turned: the mirror's own "
     "astigmatism turns with it and the stand's or the tester's does not, so the two are told "
     "apart. Exits 3 past a quarter wave.",
     astigmatism_command},
    {"balance", "where a Dobsonian's tube balances, and the bearings that hold it",
     "FILE [--heavier KG]",
     "Weighs the tube from the mirror file's [balance] section, the usual parts placed by the "
     "tube's\n"
     "layout unless a place is given, and prints where the altitude bearings' centre should be. "
     "With\n"
     "the heaviest eyepiece's extra weight, from the file or --heavier, prints how far it moves "
     "the\n"
     "balance and the bearing radius whose friction holds it.",
     balance_command},
    {"cassegrain", "a two mirror Cassegrain laid out from its primary",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) (--system-focal F | --system-ratio N) "
     "[--back MM] [--kind classical|dall-kirkham|pressman-camichel] [--field MM] [--json]",
     "Lays out the secondary for the system focal length wanted, the focus --back behind the "
     "primary,\n"
     "a tenth of its focal length unless given: the spacing, the secondary's curvature and size, "
     "the\n"
     "obstruction and the conics of both mirrors, with the command that gives the primary's "
     "Foucault\n"
     "zones. Exits 3 when the secondary blocks more than four tenths of the aperture.",
     cassegrain_command},
    {"cell", "the cell a mirror wants and where its points go",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--points 3|9|18|27] [--out FILE.svg]",
     "Prints how far the mirror would sag on a ring at its edge, the points it usually wants, and "
     "where\n"
     "they go; --points asks for another count and --out draws them under the mirror's outline.",
     cell_command},
    {"check", "what a mirror maker would query in a design",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--strict] [--json]",
     "Prints warnings, worth changing before the glass is cut, and notes, worth knowing: a mirror "
     "too\n"
     "fast to test easily, a blank too thin for its cell, zones too few or too narrow, a diagonal "
     "too\n"
     "small or one that blocks too much, a long cooling time. Exits 3 on a warning, and on a note "
     "too\n"
     "with --strict.",
     check_command},
    {"compare", "two to four mirror designs side by side", "FILE FILE [FILE FILE] [--json]",
     "Reads two to four mirror files and sets their figures side by side: size and focal ratio, "
     "how hard each is to figure and to test, the tube, the blank's weight and cooling, and what "
     "each shows on the sky.",
     compare_command},
    {"convert", "a quantity from one unit into another",
     "AMOUNT UNIT UNIT, such as 6 in mm or 2 lb kg",
     "Converts lengths, masses, angles, wavelengths and temperatures between the units mirror "
     "files\n"
     "take.",
     convert_command},
    {"cool", "how long a mirror takes to settle to the night air",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) --warmer KELVIN [--within KELVIN] "
     "[--fan]",
     "Prints the mirror's time constant in still air, or with a --fan on its back, the minutes to "
     "come\n"
     "within --within of the air, half a degree unless given, and how far the focus moves "
     "meanwhile.\n"
     "Differences of temperature take C, K or F.",
     cool_command},
    {"design", "the whole telescope in one Markdown report",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--out FILE.md]",
     "Writes everything the other commands work out, for the mirror and the telescope around it: "
     "the\n"
     "grinding, the screen and its tolerances, the tube and diagonal, the cell and cooling, the\n"
     "eyepieces and what it will show.",
     design_command},
    {"dew", "the night's dew point, and the heat that keeps the optics clear",
     "--air TEMP --humidity PERCENT [--diagonal LEN] [--finder LEN] [--eyepiece LEN] [--margin "
     "DIFF] [--volts V] [--json]",
     "Works out the dew point from the air's temperature and relative humidity, the frost point "
     "below freezing, and whether an optic that sees the sky, or one deep in the tube, will run "
     "down to it on a clear night. For a --diagonal of a minor axis, a --finder objective or an "
     "--eyepiece's eye lens of a diameter, gives the watts a heater needs to hold it --margin "
     "above the dew point, 2 C unless given, and the current at --volts, 12 unless given. Exits 3 "
     "when something will dew.",
     dew_command},
    {"diagonal", "the diagonal that lights a field fully",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) --throw MM [--field MM]",
     "Sizes the diagonal for a --throw from its centre to the focus and a --field to light fully "
     "at\n"
     "the focus, nothing unless given; prints the exact size and the stock one, with its offset "
     "and\n"
     "the obstruction.",
     diagonal_command},
    {"eyepiece", "what an eyepiece shows, or a set to start with",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--eyepiece MM [--apparent DEGREES] "
     "[--stop MM] [--barlow N]]",
     "With --eyepiece, prints its power, exit pupil and true field, from the --stop when given; "
     "exits 3\n"
     "past the highest useful power or an exit pupil wider than the eye's. Without, prints "
     "what each\n"
     "eyepiece of the file's [eyepieces] does, or else the useful powers and a set chosen by "
     "exit pupil.",
     eyepiece_command},
    {"field", "the coma free field, collimation tolerance and depth of focus",
     "(FILE | --diameter D (--focal F | --focal-ratio N))",
     "Prints the field coma leaves sharp, how closely to collimate, the depth of focus, and how "
     "much of\n"
     "the field stays sharp on a flat camera sensor.",
     field_command},
    {"glasses", "the glasses a blank may be, and what matters of each", "",
     "Lists each glass with its density, expansion, thermal diffusivity, stiffness, Poisson's "
     "ratio\n"
     "and specific heat, the figures the blank's weight, sag and cooling are worked from.",
     glasses_command},
    {"grind", "the grinding schedule from where the curve stands to the finest grit",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--cut MM | --reading MM --span MM "
     "[--ball MM]] [--json]",
     "Lists each grit from hogging down, the glass it takes off and the wets it needs. --cut is "
     "the\n"
     "depth already ground; a spherometer --reading with the --span of its feet, and --ball for "
     "ball\n"
     "feet, works it out instead. Exits 3 when the curve is already deeper than wanted.",
     grind_command},
    {"lap", "the pitch lap: its facets, its pitch and a pattern to cut it by",
     "FILE [--facet LEN] [--channel LEN] [--pitch LEN] [--room TEMP] [--out FILE.svg] [--json]",
     "Lays out a pitch lap on a tool of the mirror's size: a grid of square facets, a seventh of "
     "the diameter unless --facet is given, with channels a sixth of a facet unless --channel is "
     "given, set off from the centre so no channel crosses it. Gives the facets whole and cut, the "
     "pitch it takes at --pitch thick, 6 mm unless given, and the grade of pitch for a --room of a "
     "temperature. --out writes the lap at its size as an SVG to print and cut the channels by.",
     lap_command},
    {"library", "every mirror file in a folder, and what a check of each finds", "FOLDER [--json]",
     "Lists the mirror files under a folder and the folders in it: each mirror's size, focal "
     "ratio, conic and glass, and how many warnings and notes the check command would give it. A "
     "file that cannot be read is listed with why. Exits 3 when any file has a warning or cannot "
     "be read.",
     library_command},
    {"mask", "a Couder screen to print at its size and cut out",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--zones N] [--hole R] [--spread "
     "DEGREES] [--out FILE.svg]",
     "Draws the screen's zones as pairs of windows either side of the centre, numbered, in an SVG\n"
     "whose units are millimetres, with a bar to check the print's scale. --spread sets how far "
     "each\n"
     "window reaches above and below the line through the centre, 12 degrees unless given.",
     mask_command},
    {"measure", "a radius of curvature from a tape, a source and its image, or the sun",
     "[FILE] (--tape LEN | --source LEN --image LEN | --sun LEN) [--to LEN] [--json]",
     "Works out the radius of curvature and focal length from what was measured on the bench: "
     "--tape, the distance from the face to the knife at the null of a moving source; --source and "
     "--image, a source and the sharp image of it, each from the face; or --sun, the diameter of "
     "the sun's image at the focus. --to says how finely the readings were taken, 1 mm unless "
     "given, or 0.1 mm for the sun's image. With a mirror file or its figures, says how far the "
     "curve is from the design and how much deeper it must be ground.",
     measure_command},
    {"mirror", "a mirror's geometry, its blank and what figuring must take off",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--conic K] [--thickness T] "
     "[--glass NAME] [--json]",
     "Prints the focal ratio, the radius of curvature and the sagitta grinding cuts, the blank's\n"
     "weight, and how far the conic departs from the sphere. Lengths take units: 6in, 150mm.",
     mirror_command},
    {"mtf", "the contrast the telescope passes at each scale of detail",
     "FILE [--obstruction FRACTION] [--rms WAVES] [--steps N] [--json]",
     "Prints the modulation transfer function from nothing to the cutoff, D over the wavelength: "
     "the contrast of a clear aperture of the mirror's size, with the diagonal's --obstruction as "
     "a fraction of the aperture, and with a wavefront error of --rms waves as well, by Shannon's "
     "rule. --steps sets how many steps there are, 10 unless given.",
     mtf_command},
    {"profile", "the surface the readings describe, and the zones to work",
     "MIRROR.ini READINGS.csv [--session LABEL] [--out FILE.svg] [--csv]",
     "Prints each zone's height above the figure wanted, in nanometres after the best refocus, "
     "and\n"
     "marks those high by more than a sixteenth of a wave as the ones to work; --out draws the "
     "profile\n"
     "against the eighth of a wave Rayleigh allows the surface; --csv prints the profile as CSV "
     "for a "
     "spreadsheet. Exits 3 while a zone stands high.",
     profile_command},
    {"reduce", "Foucault readings reduced to the mirror's figure",
     "MIRROR.ini READINGS.csv [--session LABEL | --all] [--json]",
     "Reduces a night's readings, the last in the sheet unless --session names one: each zone's "
     "error\n"
     "against the ideal reading and its tolerance, the conic the readings fit, the wavefront's "
     "peak to\n"
     "valley and rms, the Strehl ratio, and what to do next. --all gives one line for each night, "
     "to\n"
     "see the figure come in. Exits 3 when the mirror is not yet within its tolerances.",
     reduce_command},
    {"rocker", "how a Dobsonian's two motions feel, and where its azimuth pads go",
     "FILE [--bearing LEN] [--rocker KG] [--pads LEN] [--azimuth-friction N]",
     "Weighs the tube from the mirror file's [balance] section and works out the push at the "
     "eyepiece that moves it up and round, from 15 degrees to near the zenith. The altitude "
     "bearings are --bearing in radius, unless given the size that holds the heavier eyepiece or "
     "else the tube's own radius; the rocker box weighs --rocker, six tenths of the tube unless "
     "given. Gives the radius for the azimuth pads that makes the two motions feel alike at 45 "
     "degrees, and the pushes with pads at --pads if given.",
     rocker_command},
    {"ronchi", "the ronchigram a grating shows, drawn as an SVG",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) (--offset MM | --strip [--offset MM]) "
     "[--lpi N] [--pixels N] "
     "[--out FILE.svg]",
     "Draws what a Ronchi grating of --lpi lines an inch, 100 unless given, shows of the mirror "
     "set\n"
     "--offset from the centre of curvature, inside it when negative. Compare it with the glass: "
     "bands\n"
     "that bow the same way and as much mean the figure is there.",
     ronchi_command},
    {"sag", "the depth of the surface across the mirror, and its departure from the spheres",
     "FILE [--steps N] [--json]",
     "Prints the depth of the figured surface at equal steps from the centre to the edge, beside "
     "the depth of the sphere of the centre's curvature, the departure from that sphere, and the "
     "departure from the sphere through the centre and the edge, which is the one a mirror is best "
     "figured from. Departures are in nanometres and waves; --steps sets how many steps there are, "
     "10 unless given.",
     sag_command},
    {"sky", "what the telescope can do on the sky",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--obstruction SHARE] [--coating NAME] "
     "[--json]",
     "Prints the resolution limits, light grasp, faintest star and Airy disc; with an "
     "--obstruction,\n"
     "a share of the diameter, what it costs; with a --coating on both mirrors, the light that "
     "reaches\n"
     "the eye.",
     sky_command},
    {"spherometer",
     "a spherometer's reading as a radius of curvature, or the reading a curve should give",
     "--span MM [--ball MM] (--reading MM [--convex] [--resolution MM] | --radius MM | --focal MM)",
     "With a --reading, prints the radius and focal length it means and how far a gauge read to\n"
     "--resolution, 0.01 mm unless given, leaves the radius in doubt; --convex reads a tool. With "
     "the\n"
     "--radius or --focal wanted, prints the reading to grind to.",
     spherometer_command},
    {"spider", "what the diagonal's vanes block, and the spikes they throw",
     "FILE [--vanes N] [--width LEN] [--curved] [--obstruction FRACTION]",
     "Works out the light a spider's vanes block, 4 vanes of 0.5 mm unless --vanes and --width say "
     "otherwise, beyond the shadow of the diagonal, which is the tube's unless --obstruction gives "
     "it as a fraction of the aperture; the spikes they throw on a bright star, and how long and "
     "faint those are. --curved vanes throw no spikes.",
     spider_command},
    {"startest", "how to star test the mirror, and what its figure shows there",
     "FILE [--waves N] [--measured K] [--json]",
     "Says how far to rack the focuser in and out of focus for --waves of defocus on the "
     "wavefront, 8 unless given, how big the out of focus disc is and how many rings it shows, and "
     "the eyepiece that shows them well. With the conic --measured on the bench, says how the "
     "mirror's spherical aberration shows as a difference between the two sides of focus.",
     startest_command},
    {"tolerance", "how close to its figure a mirror must be",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--zones N] [--hole R] "
     "[--source moving|fixed] [--wavelength NM] [--read-at middle|area]",
     "Prints how far a sphere is from the paraboloid, the range of conics Rayleigh's quarter wave\n"
     "allows, whether a sphere will do, and each zone's tolerance on its Foucault reading.",
     tolerance_command},
    {"tube", "a Newtonian's tube laid out round the mirror and focuser",
     "FILE [--out FILE.svg] [--json]",
     "Lays out the tube from the mirror file's [tube]: the tube's diameters, the diagonal's "
     "distance\n"
     "from the mirror and the focus, and the length, with the diagonal the file names or the stock "
     "size\n"
     "that lights its field.",
     tube_command},
    {"worksheet", "a night's test sheet to print, or a blank readings sheet to fill in",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--readings N] [--night LABEL] [--csv] "
     "[--zones N] [--hole R] [--source moving|fixed]",
     "Prints a Markdown sheet with each zone's expected reading and tolerance and boxes for "
     "--readings\n"
     "readings, three unless given; --csv prints the readings sheet reduce takes, every reading "
     "left\n"
     "blank, under the heading --night.",
     worksheet_command},
    {"zones", "the Couder screen's zones and the readings a perfect mirror gives",
     "(FILE | --diameter D (--focal F | --focal-ratio N)) [--zones N] [--hole R] [--source "
     "moving|fixed] [--wavelength NM] [--read-at middle|area] [--json]",
     "Prints each zone's edges and middle, the knife's reading a perfect mirror of the conic gives "
     "there\n"
     "from the first zone's, and how far a reading may be off before the zone's light misses the "
     "Airy\n"
     "disc. A file's [screen] and [tester] are used unless the options say otherwise.",
     zones_command},
}};

const Command* find(const std::string& name) {
    for (const Command& c : commands) {
        if (c.name == name) {
            return &c;
        }
    }
    return nullptr;
}

void overview(std::ostream& out) {
    out << "usage: couderline COMMAND [options]\n\ncommands:\n";
    for (const Command& c : commands) {
        out << "  " << c.name << std::string(12 - c.name.size(), ' ') << c.summary << "\n";
    }
    out << "\nRun 'couderline COMMAND --help' for a command's options. Any command given --inches "
           "shows\nits lengths in inches.\n";
}

void help(const Command& c, std::ostream& out) {
    out << "usage: couderline " << c.name << " " << c.usage << "\n\n"
        << c.summary << ".\n\n"
        << c.details << "\n";
}

}  // namespace

int run(const std::vector<std::string>& words, std::istream& in, std::ostream& out,
        std::ostream& err) {
    if (words.empty()) {
        overview(err);
        return usage;
    }
    const std::string& name = words.front();
    if (name == "help" || name == "--help" || name == "-h") {
        if (words.size() == 1) {
            overview(out);
            return ok;
        }
        const Command* c = find(words[1]);
        if (!c) {
            err << "couderline: no command " << words[1] << "\n";
            return usage;
        }
        help(*c, out);
        return ok;
    }
    if (name == "--version" || name == "version") {
        out << "couderline " << version << "\n";
        return ok;
    }
    const Command* c = find(name);
    if (!c) {
        err << "couderline: no command " << name << "\n\n";
        overview(err);
        return usage;
    }
    Args args(std::vector<std::string>(words.begin() + 1, words.end()));
    Streams io{in, out};
    try {
        if (args.flag("help")) {
            help(*c, out);
            return ok;
        }
        bool inches = args.flag("inches");
        units::ShowLengths lengths(inches ? units::Lengths::inches : units::Lengths::millimetres);
        return c->run(args, io);
    } catch (const UsageError& e) {
        err << "couderline " << c->name << ": " << e.what() << "\nusage: couderline " << c->name
            << " " << c->usage << "\n";
        return usage;
    } catch (const InputError& e) {
        err << "couderline " << c->name << ": " << e.what() << "\n";
        return failed;
    } catch (const DesignError& e) {
        err << "couderline " << c->name << ": " << e.what() << "\n";
        return failed;
    }
}

}  // namespace cl::cli
