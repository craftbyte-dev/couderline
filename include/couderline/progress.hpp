#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace cl {

/// The days since 1970-01-01 of a date written as 2025-04-20, or nothing for anything else.
std::optional<long> day_number(std::string_view date);

/// The date a day number stands for, written as 2025-04-20.
std::string date_of(long day);

/// One night's conic, on the day it was read.
struct Night {
    long day;
    double conic;
};

/// What the nights so far say of the figuring: whether the conic is closing on the one wanted,
/// and when it will arrive if it goes on as it did between the last two nights.
struct Progress {
    /// Moving towards the conic wanted, away from it, or not at all.
    enum class Way { closing, wandering, still };
    Way way;
    /// The conic gained a day over the last two nights.
    double per_day;
    /// The day it should reach the conic wanted, when closing.
    std::optional<long> arrives;
};

/// The progress shown by nights in date order. Throws DesignError for fewer than two nights or
/// two on the same day.
Progress progress(const std::vector<Night>& nights, double want, double close = 0.05);

}  // namespace cl
