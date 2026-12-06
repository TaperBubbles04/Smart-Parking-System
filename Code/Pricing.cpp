#include "ParkingSystem.h"

PricingStrategy::~PricingStrategy() {}

int PricingStrategy::billableHours(const Time& entry, const Time& exit) {
    int hours = ((exit - entry) + 59) / 60;   // round up to full hours
    if (hours < 1) {
        hours = 1;                            // minimum 1 hour
    }
    return hours;
}

// ----- Hourly: rate x hours -----
std::string HourlyPricing::getName() const {
    return "Hourly";
}

int HourlyPricing::calculateFee(const Vehicle& v, const Time& entry, const Time& exit) const {
    return billableHours(entry, exit) * v.getRatePerHour();
}

// ----- Peak Hour: hourly fee + 50% if the vehicle came in at a busy time -----
std::string PeakHourPricing::getName() const {
    return "Peak Hour";
}

int PeakHourPricing::calculateFee(const Vehicle& v, const Time& entry, const Time& exit) const {
    int fee = billableHours(entry, exit) * v.getRatePerHour();
    int h = entry.getHour();
    bool peak = (h >= 8 && h < 11) || (h >= 17 && h < 20);   // 8-11 AM, 5-8 PM
    if (peak) {
        fee = fee * 3 / 2;
    }
    return fee;
}

// ----- Day Pass: 8 hours' rate for every started 24 hours -----
std::string DayPassPricing::getName() const {
    return "Day Pass";
}

int DayPassPricing::calculateFee(const Vehicle& v, const Time& entry, const Time& exit) const {
    int days = ((exit - entry) + 24 * 60 - 1) / (24 * 60);
    if (days < 1) {
        days = 1;
    }
    return days * 8 * v.getRatePerHour();
}

// ----- Factory -----
std::unique_ptr<PricingStrategy> makePricing(int type) {
    switch (type) {
    case PRICING_HOURLY:   return std::make_unique<HourlyPricing>();
    case PRICING_PEAK:     return std::make_unique<PeakHourPricing>();
    case PRICING_DAY_PASS: return std::make_unique<DayPassPricing>();
    }
    throw InvalidInputException("Pricing plan must be 1 (Hourly), 2 (Peak Hour) or 3 (Day Pass).");
}
