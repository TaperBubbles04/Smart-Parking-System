#include "ParkingSystem.h"

ParkingLot::ParkingLot() {
    reset();
}

void ParkingLot::reset() {
    floors.clear();
    for (int f = 1; f <= FLOOR_COUNT; f++) {
        floors.push_back(Floor(f, SMALL_PER_FLOOR, MEDIUM_PER_FLOOR, LARGE_PER_FLOOR));
    }
    tickets.clear();
    members.clear();
    parkedVehicles.clear();
    setPricing(PRICING_HOURLY);
    nextTicketId = 1;
}

// Best fit: try the smallest slot size the vehicle fits in first, lowest floor first.
// So a bike only takes a medium slot when all small slots are full.
Slot* ParkingLot::findFreeSlot(const Vehicle& v, int& floorNumber) {
    for (int size = v.getRequiredSlot(); size <= LARGE; size++) {
        for (Floor& f : floors) {
            for (Slot& s : f.getSlots()) {
                if (s.isFree() && s.getSize() == size) {
                    floorNumber = f.getNumber();
                    return &s;
                }
            }
        }
    }
    return nullptr;
}

int ParkingLot::park(std::shared_ptr<Vehicle> v, const Time& entry) {
    if (!v) {
        throw InvalidInputException("No vehicle given.");
    }
    if (parkedVehicles.contains(v->getPlate())) {
        throw DuplicateVehicleException();
    }

    int floorNumber = 0;
    Slot* slot = findFreeSlot(*v, floorNumber);
    if (slot == nullptr) {
        throw LotFullException("Sorry, no free slot can fit this " + v->getTypeName() + ".");
    }

    int id = nextTicketId++;
    tickets.add(id, Ticket(id, v, floorNumber, slot->getNumber(), entry));
    slot->occupy(id);
    parkedVehicles.add(v->getPlate(), id);
    return id;
}

int ParkingLot::unpark(int ticketId, const Time& exit) {
    if (!tickets.contains(ticketId)) {
        throw InvalidTicketException("No ticket with ID " + std::to_string(ticketId) + ".");
    }
    Ticket& t = tickets.get(ticketId);
    if (!t.isActive()) {
        throw InvalidTicketException("Ticket " + std::to_string(ticketId) + " is already closed.");
    }
    if (exit < t.getEntryTime()) {   // overloaded operator<
        throw InvalidTimeException("Exit time cannot be before entry time.");
    }

    // Runtime polymorphism: the fee depends on the pricing plan AND the vehicle type
    int fee = pricing->calculateFee(t.getVehicle(), t.getEntryTime(), exit);

    std::string plate = t.getVehicle().getPlate();
    int discount = 0;
    if (members.contains(plate)) {
        discount = fee * members.get(plate).getDiscountPercent() / 100;
    }

    t.close(exit, fee - discount, discount);
    floors[t.getFloorNumber() - 1].getSlot(t.getSlotNumber()).release();
    parkedVehicles.remove(plate);
    return t.getFee();
}

void ParkingLot::addMember(const Member& m) {
    members.add(m.getPlate(), m);   // adding the same plate again updates the member
}

bool ParkingLot::isMember(const std::string& plate) const {
    return members.contains(normalizePlate(plate));
}

const Member& ParkingLot::getMember(const std::string& plate) const {
    std::string key = normalizePlate(plate);
    if (!members.contains(key)) {
        throw InvalidInputException(key + " is not a member.");
    }
    return members.get(key);
}

void ParkingLot::setPricing(int type) {
    pricing = makePricing(type);   // throws on a bad type, so the old plan stays
    pricingType = type;
}

int ParkingLot::getPricingType() const {
    return pricingType;
}

std::string ParkingLot::getPricingName() const {
    return pricing->getName();
}

const std::vector<Floor>& ParkingLot::getFloors() const {
    return floors;
}

int ParkingLot::getTotalSlots() const {
    int count = 0;
    for (const Floor& f : floors) {
        count += (int)f.getSlots().size();
    }
    return count;
}

int ParkingLot::getFreeSlots() const {
    int count = 0;
    for (const Floor& f : floors) {
        count += f.getFreeCount();
    }
    return count;
}

const Ticket& ParkingLot::getTicket(int ticketId) const {
    if (!tickets.contains(ticketId)) {
        throw InvalidTicketException("No ticket with ID " + std::to_string(ticketId) + ".");
    }
    return tickets.get(ticketId);
}
