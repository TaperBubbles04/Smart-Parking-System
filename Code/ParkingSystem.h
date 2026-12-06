#ifndef PARKINGSYSTEM_H
#define PARKINGSYSTEM_H

#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

// ===================== Exceptions =====================
// Every error is a ParkingException, so one catch block can handle them all.
class ParkingException : public std::runtime_error {
public:
    explicit ParkingException(const std::string& message) : std::runtime_error(message) {}
};

class LotFullException : public ParkingException {
public:
    explicit LotFullException(const std::string& message) : ParkingException(message) {}
};

class DuplicateVehicleException : public ParkingException {
public:
    DuplicateVehicleException() : ParkingException("This vehicle is already parked.") {}
};

class InvalidTicketException : public ParkingException {
public:
    explicit InvalidTicketException(const std::string& message) : ParkingException(message) {}
};

class InvalidTimeException : public ParkingException {
public:
    explicit InvalidTimeException(const std::string& message) : ParkingException(message) {}
};

class InvalidInputException : public ParkingException {
public:
    explicit InvalidInputException(const std::string& message) : ParkingException(message) {}
};


// ===================== inRange<T> (function template) =====================
// True when lo <= value <= hi. One definition works for int, double, char, ...
// because the compiler writes a separate copy for each type it is called with.
// It lives in the header because the compiler needs the full body at every call.
template <typename T>
bool inRange(T value, T lo, T hi) {
    return value >= lo && value <= hi;
}


// ===================== Repository<K, V> (template) =====================
// A small generic store built on std::map. Used for tickets, members and the plate index.
template <typename K, typename V>
class Repository {
private:
    std::map<K, V> items;

public:
    void add(const K& key, const V& value) { items[key] = value; }
    void remove(const K& key) { items.erase(key); }
    bool contains(const K& key) const { return items.count(key) > 0; }
    V& get(const K& key) { return items.at(key); }
    const V& get(const K& key) const { return items.at(key); }
    int size() const { return (int)items.size(); }
    void clear() { items.clear(); }
    const std::map<K, V>& getAll() const { return items; }
};


// ===================== Time =====================
// A point in time: day number (1 = first day) plus 24-hour clock.
// The day number lets a stay cross midnight.
class Time {
private:
    int day;
    int hour;
    int minute;

public:
    Time();
    Time(int d, int h, int m);   // throws InvalidTimeException

    // Builds a Time from 12-hour input such as (1, 9, 30, "PM")
    static Time fromTwelveHour(int d, int h12, int m, std::string period);

    int getDay() const;
    int getHour() const;
    int getMinute() const;
    int totalMinutes() const;          // minutes since Day 1, 12:00 AM
    std::string clockString() const;   // "09:30 AM"

    int operator-(const Time& other) const;    // difference in minutes
    bool operator<(const Time& other) const;   // earlier than
};

std::ostream& operator<<(std::ostream& out, const Time& t);   // "Day 1, 09:30 AM"


// ===================== Vehicle hierarchy =====================
enum SlotSize { SMALL = 1, MEDIUM = 2, LARGE = 3 };

// Abstract base class: you cannot create a plain "Vehicle", only a Bike, Car or Truck.
class Vehicle {
private:
    std::string plate;

public:
    explicit Vehicle(const std::string& plateNumber);
    virtual ~Vehicle();

    std::string getPlate() const;

    virtual int getTypeCode() const = 0;          // 1 = Bike, 2 = Car, 3 = Truck
    virtual std::string getTypeName() const = 0;
    virtual int getRatePerHour() const = 0;
    virtual SlotSize getRequiredSlot() const = 0;  // smallest slot it fits in
};

class Bike : public Vehicle {
public:
    explicit Bike(const std::string& plateNumber);
    int getTypeCode() const override;
    std::string getTypeName() const override;
    int getRatePerHour() const override;
    SlotSize getRequiredSlot() const override;
};

class Car : public Vehicle {
public:
    explicit Car(const std::string& plateNumber);
    int getTypeCode() const override;
    std::string getTypeName() const override;
    int getRatePerHour() const override;
    SlotSize getRequiredSlot() const override;
};

class Truck : public Vehicle {
public:
    explicit Truck(const std::string& plateNumber);
    int getTypeCode() const override;
    std::string getTypeName() const override;
    int getRatePerHour() const override;
    SlotSize getRequiredSlot() const override;
};

// Uppercases the plate and removes spaces/dashes. Throws if empty or too long.
std::string normalizePlate(const std::string& plate);

// Factory: creates the right subclass from a type code (1, 2 or 3)
std::shared_ptr<Vehicle> makeVehicle(int typeCode, const std::string& plate);


// ===================== Slot and Floor =====================
class Slot {
private:
    int number;
    SlotSize size;
    bool occupied;
    int ticketId;   // 0 when the slot is free

public:
    Slot();
    Slot(int slotNumber, SlotSize slotSize);

    int getNumber() const;
    SlotSize getSize() const;
    std::string getSizeName() const;
    bool isFree() const;
    int getTicketId() const;

    void occupy(int id);
    void release();
};

class Floor {
private:
    int number;
    std::vector<Slot> slots;

public:
    Floor(int floorNumber, int smallCount, int mediumCount, int largeCount);

    int getNumber() const;
    int getFreeCount() const;
    const std::vector<Slot>& getSlots() const;
    std::vector<Slot>& getSlots();
    Slot& getSlot(int slotNumber);   // throws if the number is out of range
};


// ===================== Ticket =====================
class Ticket {
private:
    int id;
    std::shared_ptr<Vehicle> vehicle;   // points to a Bike, Car or Truck
    int floorNumber;
    int slotNumber;
    Time entryTime;
    Time exitTime;
    int fee;        // amount paid, after discount
    int discount;   // member discount in Rs.
    bool active;

public:
    Ticket();
    Ticket(int ticketId, std::shared_ptr<Vehicle> v, int floorNo, int slotNo, const Time& entry);

    int getId() const;
    const Vehicle& getVehicle() const;
    int getFloorNumber() const;
    int getSlotNumber() const;
    Time getEntryTime() const;
    Time getExitTime() const;
    int getFee() const;
    int getDiscount() const;
    bool isActive() const;

    void close(const Time& exit, int finalFee, int discountAmount);
};

std::ostream& operator<<(std::ostream& out, const Ticket& t);


// ===================== Pricing strategies =====================
const int PRICING_HOURLY = 1;
const int PRICING_PEAK = 2;
const int PRICING_DAY_PASS = 3;

class PricingStrategy {
public:
    virtual ~PricingStrategy();
    virtual std::string getName() const = 0;
    virtual int calculateFee(const Vehicle& v, const Time& entry, const Time& exit) const = 0;

protected:
    // Stay length rounded UP to full hours, minimum 1
    static int billableHours(const Time& entry, const Time& exit);
};

class HourlyPricing : public PricingStrategy {
public:
    std::string getName() const override;
    int calculateFee(const Vehicle& v, const Time& entry, const Time& exit) const override;
};

class PeakHourPricing : public PricingStrategy {
public:
    std::string getName() const override;
    int calculateFee(const Vehicle& v, const Time& entry, const Time& exit) const override;
};

class DayPassPricing : public PricingStrategy {
public:
    std::string getName() const override;
    int calculateFee(const Vehicle& v, const Time& entry, const Time& exit) const override;
};

std::unique_ptr<PricingStrategy> makePricing(int type);


// ===================== Member =====================
const int PLAN_MONTHLY = 1;
const int PLAN_VIP = 2;

class Member {
private:
    std::string plate;
    std::string name;
    int plan;

public:
    Member();
    Member(const std::string& plateNumber, const std::string& memberName, int memberPlan);

    std::string getPlate() const;
    std::string getName() const;
    int getPlan() const;
    std::string getPlanName() const;
    int getDiscountPercent() const;
};


// ===================== ParkingLot =====================
// Each floor has 2 small, 3 medium and 1 large slot.
const int FLOOR_COUNT = 2;
const int SMALL_PER_FLOOR = 2;
const int MEDIUM_PER_FLOOR = 3;
const int LARGE_PER_FLOOR = 1;

class ParkingLot {
private:
    std::vector<Floor> floors;
    Repository<int, Ticket> tickets;               // ticket id -> ticket
    Repository<std::string, Member> members;       // plate -> member
    Repository<std::string, int> parkedVehicles;   // plate -> active ticket id
    std::unique_ptr<PricingStrategy> pricing;
    int pricingType;
    int nextTicketId;

    void reset();
    Slot* findFreeSlot(const Vehicle& v, int& floorNumber);

public:
    ParkingLot();

    // Both throw a ParkingException on any error
    int park(std::shared_ptr<Vehicle> v, const Time& entry);   // returns ticket id
    int unpark(int ticketId, const Time& exit);                // returns fee paid

    void addMember(const Member& m);
    bool isMember(const std::string& plate) const;
    const Member& getMember(const std::string& plate) const;

    void setPricing(int type);
    int getPricingType() const;
    std::string getPricingName() const;

    const std::vector<Floor>& getFloors() const;
    int getTotalSlots() const;
    int getFreeSlots() const;
    const Ticket& getTicket(int ticketId) const;

    // Reports and files (ParkingLotIO.cpp)
    void writeStatus(std::ostream& out) const;
    void writeHistory(std::ostream& out, const std::string& plate) const;
    void writeReport(std::ostream& out) const;
    void exportCSV(const std::string& fileName) const;
    void saveToFile(const std::string& fileName) const;
    bool loadFromFile(const std::string& fileName);   // false if the file does not exist
};

#endif
