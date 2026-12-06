#include "ParkingSystem.h"

// Removes spaces at the start and end of a string
static std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

Member::Member() {
    plan = PLAN_MONTHLY;
}

Member::Member(const std::string& plateNumber, const std::string& memberName, int memberPlan) {
    plate = normalizePlate(plateNumber);
    name = trim(memberName);
    plan = memberPlan;

    if (name.empty()) {
        throw InvalidInputException("Member name cannot be empty.");
    }
    if (plan != PLAN_MONTHLY && plan != PLAN_VIP) {
        throw InvalidInputException("Plan must be 1 (Monthly Pass) or 2 (VIP).");
    }
}

std::string Member::getPlate() const {
    return plate;
}

std::string Member::getName() const {
    return name;
}

int Member::getPlan() const {
    return plan;
}

std::string Member::getPlanName() const {
    return plan == PLAN_VIP ? "VIP" : "Monthly Pass";
}

int Member::getDiscountPercent() const {
    return plan == PLAN_VIP ? 50 : 30;
}
