// Reports, CSV export, and saving/loading the lot with file streams.
#include "ParkingSystem.h"
#include <fstream>
#include <sstream>

// Pads text with spaces so columns line up
static std::string pad(const std::string& text, size_t width) {
    if (text.size() >= width) return text;
    return text + std::string(width - text.size(), ' ');
}

// ===================== Reports =====================
void ParkingLot::writeStatus(std::ostream& out) const {
    out << "\n--- Lot Status: " << getFreeSlots() << "/" << getTotalSlots()
        << " slots free | Pricing: " << getPricingName() << " ---\n";

    for (const Floor& f : floors) {
        out << "Floor " << f.getNumber() << " (" << f.getFreeCount() << " free)\n";
        for (const Slot& s : f.getSlots()) {
            out << "  S" << s.getNumber() << " [" << pad(s.getSizeName(), 6) << "] ";
            if (s.isFree()) {
                out << "FREE\n";
            } else {
                const Ticket& t = tickets.get(s.getTicketId());
                out << "OCCUPIED - " << t.getVehicle().getPlate()
                    << " (Ticket " << t.getId() << ")\n";
            }
        }
    }
}

void ParkingLot::writeHistory(std::ostream& out, const std::string& plate) const {
    std::string key = normalizePlate(plate);
    out << "\n===== HISTORY FOR " << key << " =====\n";

    if (members.contains(key)) {
        const Member& m = members.get(key);
        out << "Member: " << m.getName() << " (" << m.getPlanName() << ", "
            << m.getDiscountPercent() << "% off)\n";
    }

    int visits = 0;
    int totalPaid = 0;
    for (const auto& item : tickets.getAll()) {
        const Ticket& t = item.second;
        if (t.getVehicle().getPlate() == key) {
            out << t;
            visits++;
            totalPaid += t.getFee();
        }
    }

    if (visits == 0) {
        out << "No tickets found for this plate.\n";
    } else {
        out << visits << " visit(s), total paid: Rs. " << totalPaid << "\n";
    }
}

void ParkingLot::writeReport(std::ostream& out) const {
    int revenueByType[4] = {0, 0, 0, 0};   // index = vehicle type code
    int totalRevenue = 0;
    int totalDiscount = 0;
    int closed = 0;

    for (const auto& item : tickets.getAll()) {
        const Ticket& t = item.second;
        if (!t.isActive()) {
            closed++;
            totalRevenue += t.getFee();
            totalDiscount += t.getDiscount();
            revenueByType[t.getVehicle().getTypeCode()] += t.getFee();
        }
    }

    int used = getTotalSlots() - getFreeSlots();
    out << "\n=========== PARKING REPORT ===========\n";
    out << "Pricing plan    : " << getPricingName() << "\n";
    out << "Occupancy       : " << used << "/" << getTotalSlots() << " slots used ("
        << used * 100 / getTotalSlots() << "%)\n";
    for (const Floor& f : floors) {
        out << "  Floor " << f.getNumber() << "       : " << f.getFreeCount() << "/"
            << f.getSlots().size() << " free\n";
    }
    out << "Tickets issued  : " << tickets.size() << " (" << closed << " closed, "
        << parkedVehicles.size() << " parked now)\n";
    out << "Members         : " << members.size() << "\n";
    out << "Total revenue   : Rs. " << totalRevenue << "\n";
    out << "  Bike          : Rs. " << revenueByType[1] << "\n";
    out << "  Car           : Rs. " << revenueByType[2] << "\n";
    out << "  Truck         : Rs. " << revenueByType[3] << "\n";
    out << "Discounts given : Rs. " << totalDiscount << "\n";
    out << "======================================\n";
}

// ===================== CSV export =====================
void ParkingLot::exportCSV(const std::string& fileName) const {
    std::ofstream file(fileName);
    if (!file.is_open()) {
        throw ParkingException("Could not create " + fileName + ".");
    }

    file << "TicketID,Plate,Type,Floor,Slot,EntryDay,EntryTime,ExitDay,ExitTime,Discount,Fee,Status\n";
    for (const auto& item : tickets.getAll()) {
        const Ticket& t = item.second;
        file << t.getId() << ',' << t.getVehicle().getPlate() << ','
             << t.getVehicle().getTypeName() << ',' << t.getFloorNumber() << ','
             << t.getSlotNumber() << ',' << t.getEntryTime().getDay() << ','
             << t.getEntryTime().clockString() << ',';
        if (t.isActive()) {
            file << ",,,,PARKED\n";
        } else {
            file << t.getExitTime().getDay() << ',' << t.getExitTime().clockString() << ','
                 << t.getDiscount() << ',' << t.getFee() << ",CLOSED\n";
        }
    }
}

// ===================== Save / Load =====================
// File format, one record per line:
//   PRICING <type>
//   NEXT <next ticket id>
//   MEMBER <plate> <plan> <name (may contain spaces)>
//   TICKET <id> <type> <plate> <floor> <slot> <entry d h m> <active> <exit d h m> <fee> <discount>
void ParkingLot::saveToFile(const std::string& fileName) const {
    std::ofstream file(fileName);
    if (!file.is_open()) {
        throw ParkingException("Could not save data to " + fileName + ".");
    }

    file << "PRICING " << pricingType << "\n";
    file << "NEXT " << nextTicketId << "\n";

    for (const auto& item : members.getAll()) {
        const Member& m = item.second;
        file << "MEMBER " << m.getPlate() << " " << m.getPlan() << " " << m.getName() << "\n";
    }

    for (const auto& item : tickets.getAll()) {
        const Ticket& t = item.second;
        Time in = t.getEntryTime();
        Time out = t.getExitTime();
        file << "TICKET " << t.getId() << " " << t.getVehicle().getTypeCode() << " "
             << t.getVehicle().getPlate() << " " << t.getFloorNumber() << " " << t.getSlotNumber() << " "
             << in.getDay() << " " << in.getHour() << " " << in.getMinute() << " "
             << (t.isActive() ? 1 : 0) << " "
             << out.getDay() << " " << out.getHour() << " " << out.getMinute() << " "
             << t.getFee() << " " << t.getDiscount() << "\n";
    }
}

bool ParkingLot::loadFromFile(const std::string& fileName) {
    std::ifstream file(fileName);
    if (!file.is_open()) {
        return false;   // first run: nothing saved yet
    }

    reset();
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream in(line);
        std::string tag;
        in >> tag;

        try {
            if (tag == "PRICING") {
                int type;
                if (in >> type) setPricing(type);
            }
            else if (tag == "NEXT") {
                int next;
                if (in >> next && next > nextTicketId) nextTicketId = next;
            }
            else if (tag == "MEMBER") {
                std::string plate, name;
                int plan;
                if (in >> plate >> plan && std::getline(in, name)) {
                    addMember(Member(plate, name, plan));
                }
            }
            else if (tag == "TICKET") {
                int id, type, floorNo, slotNo, ed, eh, em, active, xd, xh, xm, fee, discount;
                std::string plate;
                if (!(in >> id >> type >> plate >> floorNo >> slotNo >> ed >> eh >> em
                         >> active >> xd >> xh >> xm >> fee >> discount)) {
                    continue;   // skip a broken line
                }
                if (floorNo < 1 || floorNo > (int)floors.size()) {
                    continue;
                }

                Ticket t(id, makeVehicle(type, plate), floorNo, slotNo, Time(ed, eh, em));
                if (active) {
                    Slot& slot = floors[floorNo - 1].getSlot(slotNo);
                    if (!slot.isFree() || parkedVehicles.contains(t.getVehicle().getPlate())) {
                        continue;   // conflicting record
                    }
                    slot.occupy(id);
                    parkedVehicles.add(t.getVehicle().getPlate(), id);
                } else {
                    t.close(Time(xd, xh, xm), fee, discount);
                }
                tickets.add(id, t);
                if (id >= nextTicketId) nextTicketId = id + 1;
            }
        } catch (const ParkingException&) {
            // skip any line with invalid data and keep loading the rest
        }
    }
    return true;
}
