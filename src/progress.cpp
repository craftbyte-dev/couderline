#include "couderline/progress.hpp"

#include <cmath>
#include <cstdio>

#include "couderline/error.hpp"
#include "couderline/text.hpp"

namespace cl {
namespace {

/// Days from 1970-01-01 of a civil date, after Howard Hinnant's algorithm.
long days_from_civil(long y, unsigned m, unsigned d) {
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = static_cast<unsigned>(y - era * 400);
    unsigned month = m > 2 ? m - 3 : m + 9;
    unsigned doy = (153 * month + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long>(doe) - 719468;
}

}  // namespace

std::optional<long> day_number(std::string_view date) {
    std::string_view t = text::trim(date);
    if (t.size() != 10 || t[4] != '-' || t[7] != '-') {
        return std::nullopt;
    }
    auto part = [&](std::size_t at, std::size_t n) -> std::optional<long> {
        long v = 0;
        for (std::size_t i = at; i < at + n; ++i) {
            if (t[i] < '0' || t[i] > '9') {
                return std::nullopt;
            }
            v = v * 10 + (t[i] - '0');
        }
        return v;
    };
    auto y = part(0, 4);
    auto m = part(5, 2);
    auto d = part(8, 2);
    if (!y || !m || !d || *m < 1 || *m > 12 || *d < 1) {
        return std::nullopt;
    }
    static const int length[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (*y % 4 == 0 && *y % 100 != 0) || *y % 400 == 0;
    long most = length[*m - 1] + (*m == 2 && leap ? 1 : 0);
    if (*d > most) {
        return std::nullopt;
    }
    return days_from_civil(*y, static_cast<unsigned>(*m), static_cast<unsigned>(*d));
}

std::string date_of(long z) {
    z += 719468;
    long era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = static_cast<unsigned>(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long y = static_cast<long>(yoe) + era * 400;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    unsigned d = doy - (153 * mp + 2) / 5 + 1;
    unsigned m = mp < 10 ? mp + 3 : mp - 9;
    // room for any year a long holds, though only four digit ones are ever read
    char buf[40];
    std::snprintf(buf, sizeof buf, "%04ld-%02u-%02u", y + (m <= 2), m, d);
    return buf;
}

Progress progress(const std::vector<Night>& nights, double want, double close) {
    if (nights.size() < 2) {
        throw DesignError("progress takes two nights at least");
    }
    const Night& a = nights[nights.size() - 2];
    const Night& b = nights.back();
    if (b.day <= a.day) {
        throw DesignError("the nights go on in date order, one a day at most");
    }
    Progress p;
    p.per_day = (b.conic - a.conic) / static_cast<double>(b.day - a.day);
    double gap_then = std::abs(a.conic - want);
    double gap_now = std::abs(b.conic - want);
    if (gap_now <= close) {
        p.way = Progress::Way::closing;
        p.arrives = b.day;
    } else if (std::abs(gap_now - gap_then) < 1e-9) {
        p.way = Progress::Way::still;
    } else if (gap_now < gap_then) {
        p.way = Progress::Way::closing;
        p.arrives = b.day + static_cast<long>(std::ceil((gap_now - close) / std::abs(p.per_day)));
    } else {
        p.way = Progress::Way::wandering;
    }
    return p;
}

}  // namespace cl
