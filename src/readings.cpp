#include "couderline/readings.hpp"

#include <cmath>
#include <string>

#include "couderline/error.hpp"
#include "couderline/text.hpp"
#include "couderline/units.hpp"

namespace cl::foucault {

std::vector<double> Session::zeroed() const {
    std::vector<double> out;
    for (double v : mean) {
        out.push_back(v - mean.front());
    }
    return out;
}

std::vector<Session> parse_readings(std::string_view text, int zones) {
    if (zones < 2) {
        throw InputError("readings are of two zones or more");
    }
    std::vector<std::string> lines = text::split(text, '\n');
    std::size_t at = 0;
    // the heading is the first line that is not blank or a comment
    while (at < lines.size() && (lines[at].empty() || lines[at][0] == '#')) {
        ++at;
    }
    if (at == lines.size()) {
        throw InputError("no readings", 1);
    }
    std::vector<std::string> head = text::split(lines[at], ',');
    int head_line = static_cast<int>(at) + 1;
    if (head.empty() || text::lower(head[0]) != "zone" || head.size() < 2) {
        throw InputError("the heading is zone and a column for each session", head_line);
    }
    std::vector<Session> sessions;
    std::vector<double> scale;
    for (std::size_t c = 1; c < head.size(); ++c) {
        std::string label = head[c];
        double factor = 1;
        std::size_t open = label.rfind('(');
        if (open != std::string::npos && label.back() == ')') {
            std::string unit = label.substr(open + 1, label.size() - open - 2);
            if (!units::knows(unit, units::Kind::length)) {
                throw InputError("\"" + unit + "\" is not a unit of length", head_line);
            }
            factor = units::parse("1 " + unit, units::Kind::length);
            label = std::string(text::trim(label.substr(0, open)));
        }
        Session s;
        s.label = label.empty() ? "session " + std::to_string(c) : label;
        sessions.push_back(s);
        scale.push_back(factor);
    }
    // sums and sums of squares by session and zone
    std::size_t n = static_cast<std::size_t>(zones);
    std::vector<std::vector<double>> sum(sessions.size(), std::vector<double>(n, 0));
    std::vector<std::vector<double>> sq(sessions.size(), std::vector<double>(n, 0));
    std::vector<std::vector<int>> count(sessions.size(), std::vector<int>(n, 0));
    for (std::size_t i = at + 1; i < lines.size(); ++i) {
        int line = static_cast<int>(i) + 1;
        if (lines[i].empty() || lines[i][0] == '#') {
            continue;
        }
        std::vector<std::string> cells = text::split(lines[i], ',');
        if (cells.size() > head.size()) {
            throw InputError("more cells than the heading has columns", line);
        }
        auto zone = text::number(cells[0]);
        if (!zone || *zone != std::floor(*zone) || *zone < 1 || *zone > zones) {
            throw InputError(
                "\"" + cells[0] + "\" is not a zone from 1 to " + std::to_string(zones), line);
        }
        std::size_t z = static_cast<std::size_t>(*zone) - 1;
        for (std::size_t c = 1; c < cells.size(); ++c) {
            if (cells[c].empty()) {
                continue;
            }
            auto v = text::number(cells[c]);
            if (!v) {
                throw InputError("\"" + cells[c] + "\" is not a reading", line);
            }
            double mm = *v * scale[c - 1];
            sum[c - 1][z] += mm;
            sq[c - 1][z] += mm * mm;
            count[c - 1][z] += 1;
        }
    }
    for (std::size_t s = 0; s < sessions.size(); ++s) {
        for (std::size_t z = 0; z < n; ++z) {
            int k = count[s][z];
            if (k == 0) {
                throw InputError(
                    sessions[s].label + " has no reading of zone " + std::to_string(z + 1),
                    head_line);
            }
            double mean = sum[s][z] / k;
            double var = k > 1 ? (sq[s][z] - k * mean * mean) / (k - 1) : 0;
            sessions[s].mean.push_back(mean);
            sessions[s].spread.push_back(std::sqrt(var > 0 ? var : 0));
            sessions[s].count.push_back(k);
        }
    }
    return sessions;
}

}  // namespace cl::foucault
