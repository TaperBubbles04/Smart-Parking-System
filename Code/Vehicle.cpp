#include "ParkingSystem.h"
#include <cctype>

std::string normalizePlate(const std::string& plate) {
    std::string result;
    for (char c : plate) {
        if (std::isalnum((unsigned char)c)) {
            result += (char)std::toupper((unsigned char)c);
        }
    }
    if (result.empty()) {
        throw InvalidInputException("Plate number cannot be empty.");
    }
    if (result.size() > 15) {
        throw InvalidInputException("Plate number is too long (max 15 letters/digits).");
    }
    return result;
}

// ----- Vehicle (base) -----
Vehicle::Vehicle(const std::string& plateNumber) {
    plate = normalizePlate(plateNumber);
}

Vehicle::~Vehicle() {}

std::string Vehicle::getPlate() const {
    return plate;
}

// ----- Bike -----
Bike::Bike(const std::string& plateNumber) : Vehicle(plateNumber) {}
int Bike::getTypeCode() const { return 1; }
std::string Bike::getTypeName() const { return "Bike"; }
int Bike::getRatePerHour() const { return 10; }
SlotSize Bike::getRequiredSlot() const { return SMALL; }

// ----- Car -----
Car::Car(const std::string& plateNumber) : Vehicle(plateNumber) {}
int Car::getTypeCode() const { return 2; }
std::string Car::getTypeName() const { return "Car"; }
int Car::getRatePerHour() const { return 20; }
SlotSize Car::getRequiredSlot() const { return MEDIUM; }

// ----- Truck -----
Truck::Truck(const std::string& plateNumber) : Vehicle(plateNumber) {}
int Truck::getTypeCode() const { return 3; }
std::string Truck::getTypeName() const { return "Truck"; }
int Truck::getRatePerHour() const { return 40; }
SlotSize Truck::getRequiredSlot() const { return LARGE; }

// ----- Factory -----
std::shared_ptr<Vehicle> makeVehicle(int typeCode, const std::string& plate) {
    switch (typeCode) {
    case 1: return std::make_shared<Bike>(plate);
    case 2: return std::make_shared<Car>(plate);
    case 3: return std::make_shared<Truck>(plate);
    }
    throw InvalidInputException("Vehicle type must be 1 (Bike), 2 (Car) or 3 (Truck).");
}
