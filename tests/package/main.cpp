// Designs a six inch, reduces a night of synthetic Foucault readings and lays out its tube
// through the installed library, checking the answers, so a package that installs but cannot be
// used fails CI.

#include <cmath>
#include <cstdio>
#include <vector>

#include "couderline/project.hpp"
#include "couderline/reduction.hpp"
#include "couderline/tolerance.hpp"
#include "couderline/tube.hpp"
#include "couderline/version.hpp"

int main() {
    cl::Project p =
        cl::parse_project("[mirror]\ndiameter = 6 in\nfocal ratio = 8\n[screen]\nzones = 6\n");
    cl::Mirror half = p.mirror;
    half.conic = -0.5;
    auto readings = cl::foucault::readings(half, p.zones);
    auto r = cl::foucault::reduce(p.mirror, p.zones, readings);
    cl::Verdict v = cl::judge(p.mirror, r);
    cl::Tube t = cl::layout(p.mirror);
    std::printf("couderline %s: conic %.3f, %s; tube %.0f mm, diagonal %.0f mm\n", cl::version,
                r.conic, v.advice.c_str(), t.length, t.diagonal.minor);
    bool ok = std::fabs(r.conic + 0.5) < 1e-6 && t.diagonal.minor == 38 &&
              v.advice.rfind("undercorrected", 0) == 0;
    return ok ? 0 : 1;
}
