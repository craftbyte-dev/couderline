#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace cl::foucault {

/// One night's readings: the mean reading of each zone, and how far its readings scattered.
struct Session {
    /// The column's heading, a date or a note.
    std::string label;
    /// The mean reading of each zone, millimetres, from zone 1 outwards.
    std::vector<double> mean;
    /// The standard deviation of a zone's readings, 0 for a zone read once.
    std::vector<double> spread;
    std::vector<int> count;
    /// The mean readings shifted so the first zone reads nothing, as a tester is zeroed.
    std::vector<double> zeroed() const;
};

/// Reads a sheet of readings: a heading of "zone" and a column for each session, then a row for
/// each reading, the zone's number first. A zone read more than once in a session is averaged; a
/// cell left empty is a reading not taken. Readings are millimetres, or the unit a heading gives
/// in brackets, as "2025-03-01 (in)". Every zone from 1 to `zones` needs a reading in each
/// session. An InputError names the line of what it could not take.
std::vector<Session> parse_readings(std::string_view text, int zones);

}  // namespace cl::foucault
