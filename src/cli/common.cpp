#include "commands.hpp"
#include "couderline/error.hpp"
#include "couderline/text.hpp"

namespace cl::cli {

Project load(Args& args) {
    using units::Kind;
    auto diameter = args.quantity("diameter", Kind::length);
    auto focal = args.quantity("focal", Kind::length);
    auto ratio = args.number("focal-ratio");
    auto conic = args.number("conic");
    auto thickness = args.quantity("thickness", Kind::length);
    auto glass = args.option("glass");
    std::vector<std::string> words = args.finish(0, 1);
    bool given = diameter || focal || ratio || conic || thickness || glass;
    if (!words.empty()) {
        if (given) {
            throw UsageError("give a mirror file or the mirror's figures, not both");
        }
        return read_project(words.front());
    }
    if (!diameter || (!focal && !ratio) || (focal && ratio)) {
        throw UsageError("give a mirror file, or --diameter and --focal or --focal-ratio");
    }
    Project p;
    p.mirror.diameter = *diameter;
    p.mirror.focal = focal ? *focal : *ratio * *diameter;
    if (conic) {
        p.mirror.conic = *conic;
    }
    if (thickness) {
        p.mirror.thickness = *thickness;
    }
    if (glass) {
        p.mirror.glass = text::lower(*glass);
    }
    p.mirror.check();
    p.zones = foucault::screen(p.mirror, 6);
    return p;
}

}  // namespace cl::cli
