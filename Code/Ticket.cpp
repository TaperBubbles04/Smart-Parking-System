#include "ParkingSystem.h"

Ticket::Ticket() {
    id = 0;
    floorNumber = 0;
    slotNumber = 0;
    fee = 0;
    discount = 0;
    active = false;
}

Ticket::Ticket(int ticketId, std::shared_ptr<Vehicle> v, int floorNo, int slotNo, const Time& entry) {
    id = ticketId;
    vehicle = v;
    floorNumber = floorNo;
    slotNumber = slotNo;
    entryTime = entry;
    exitTime = entry;
    fee = 0;
    discount = 0;
    active = true;
}

int Ticket::getId() const {
    return id;
}

const Vehicle& Ticket::getVehicle() const {
    return *vehicle;
}

int Ticket::getFloorNumber() const {
    return floorNumber;
}

int Ticket::getSlotNumber() const {
    return slotNumber;
}

Time Ticket::getEntryTime() const {
    return entryTime;
}

Time Ticket::getExitTime() const {
    return exitTime;
}

int Ticket::getFee() const {
    return fee;
}

int Ticket::getDiscount() const {
    return discount;
}

bool Ticket::isActive() const {
    return active;
}

void Ticket::close(const Time& exit, int finalFee, int discountAmount) {
    exitTime = exit;
    fee = finalFee;
    discount = discountAmount;
    active = false;
}

std::ostream& operator<<(std::ostream& out, const Ticket& t) {
    out << "\n------- PARKING TICKET -------\n";
    out << "Ticket ID : " << t.getId() << "\n";
    out << "Vehicle   : " << t.getVehicle().getPlate()
        << " (" << t.getVehicle().getTypeName() << ")\n";
    out << "Slot      : Floor " << t.getFloorNumber() << ", Slot " << t.getSlotNumber() << "\n";
    out << "Entry     : " << t.getEntryTime() << "\n";

    if (t.isActive()) {
        out << "Status    : PARKED\n";
    } else {
        int minutes = t.getExitTime() - t.getEntryTime();   // overloaded operator-
        out << "Exit      : " << t.getExitTime() << "\n";
        out << "Duration  : " << minutes / 60 << " h " << minutes % 60 << " min\n";
        if (t.getDiscount() > 0) {
            out << "Discount  : Rs. " << t.getDiscount() << " (member)\n";
        }
        out << "Fee       : Rs. " << t.getFee() << "\n";
        out << "Status    : CLOSED\n";
    }
    out << "------------------------------\n";
    return out;
}
