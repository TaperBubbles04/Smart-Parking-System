#include "ParkingSystem.h"
#include <cctype>
#include <iomanip>
#include <sstream>

Time::Time() {
    day = 1;
    hour = 0;
    minute = 0;
}

Time::Time(int d, int h, int m) {
    if (!inRange(d, 1, 999)) {
        throw InvalidTimeException("Day must be between 1 and 999.");
    }
    if (!inRange(h, 0, 23) || !inRange(m, 0, 59)) {
        throw InvalidTimeException("Invalid time of day.");
    }
    day = d;
    hour = h;
    minute = m;
}

Time Time::fromTwelveHour(int d, int h12, int m, std::string period) {
    for (char& c : period) {
        c = (char)std::toupper((unsigned char)c);
    }
    if (!inRange(h12, 1, 12) || !inRange(m, 0, 59) || (period != "AM" && period != "PM")) {
        throw InvalidTimeException("Invalid time. Hour is 1-12, minute is 0-59, then AM or PM.");
    }
    int h = h12 % 12;        // 12 AM -> 0
    if (period == "PM") {
        h += 12;             // 1 PM -> 13, 12 PM -> 12
    }
    return Time(d, h, m);
}

int Time::getDay() const {
    return day;
}

int Time::getHour() const {
    return hour;
}

int Time::getMinute() const {
    return minute;
}

int Time::totalMinutes() const {
    return (day - 1) * 24 * 60 + hour * 60 + minute;
}

std::string Time::clockString() const {
    int h = hour % 12;
    if (h == 0) {
        h = 12;
    }
    std::ostringstream out;
    out << std::setw(2) << std::setfill('0') << h << ":"
        << std::setw(2) << std::setfill('0') << minute
        << (hour < 12 ? " AM" : " PM");
    return out.str();
}

int Time::operator-(const Time& other) const {
    return totalMinutes() - other.totalMinutes();
}

bool Time::operator<(const Time& other) const {
    return totalMinutes() < other.totalMinutes();
}

std::ostream& operator<<(std::ostream& out, const Time& t) {
    out << "Day " << t.getDay() << ", " << t.clockString();
    return out;
}
