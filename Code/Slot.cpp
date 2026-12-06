#include "ParkingSystem.h"

// ===================== Slot =====================
Slot::Slot() {
    number = 0;
    size = MEDIUM;
    occupied = false;
    ticketId = 0;
}

Slot::Slot(int slotNumber, SlotSize slotSize) {
    number = slotNumber;
    size = slotSize;
    occupied = false;
    ticketId = 0;
}

int Slot::getNumber() const {
    return number;
}

SlotSize Slot::getSize() const {
    return size;
}

std::string Slot::getSizeName() const {
    if (size == SMALL) return "Small";
    if (size == LARGE) return "Large";
    return "Medium";
}

bool Slot::isFree() const {
    return !occupied;
}

int Slot::getTicketId() const {
    return ticketId;
}

void Slot::occupy(int id) {
    occupied = true;
    ticketId = id;
}

void Slot::release() {
    occupied = false;
    ticketId = 0;
}


// ===================== Floor =====================
Floor::Floor(int floorNumber, int smallCount, int mediumCount, int largeCount) {
    number = floorNumber;
    int slotNo = 1;
    for (int i = 0; i < smallCount; i++)  slots.push_back(Slot(slotNo++, SMALL));
    for (int i = 0; i < mediumCount; i++) slots.push_back(Slot(slotNo++, MEDIUM));
    for (int i = 0; i < largeCount; i++)  slots.push_back(Slot(slotNo++, LARGE));
}

int Floor::getNumber() const {
    return number;
}

int Floor::getFreeCount() const {
    int count = 0;
    for (const Slot& s : slots) {
        if (s.isFree()) {
            count++;
        }
    }
    return count;
}

const std::vector<Slot>& Floor::getSlots() const {
    return slots;
}

std::vector<Slot>& Floor::getSlots() {
    return slots;
}

Slot& Floor::getSlot(int slotNumber) {
    if (slotNumber < 1 || slotNumber > (int)slots.size()) {
        throw InvalidInputException("No such slot on floor " + std::to_string(number) + ".");
    }
    return slots[slotNumber - 1];
}
