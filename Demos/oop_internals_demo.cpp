// OOP internals demo. NOT part of the product build (no main.cpp, no GUI uses it).
// It reuses the real classes from Code/ParkingSystem.h and shows four things:
//   (a) constructor / destructor order
//   (b) the hidden vptr, using sizeof
//   (c) objects of one class share a vptr, other classes have a different one
//   (d) a base-class pointer calling the right override (dynamic binding)
//
// Build (from the project root):
//   g++ -std=c++17 -Wall -Wextra -I Code Demos/oop_internals_demo.cpp Code/Vehicle.cpp -o oop_demo
// Run:  ./oop_demo      (Windows: oop_demo.exe)
//
// Part (c) reads the first bytes of an object. That is how GCC, Clang and MSVC lay
// out polymorphic objects, but the C++ standard does not promise it. It is a demo only.
#include "ParkingSystem.h"
#include <cstring>
#include <iostream>

using namespace std;

// ---------- (a) helpers that print when they are built and destroyed ----------

// A member object, to show that members are built after the base and before the body.
struct Tag {
    string name;
    explicit Tag(const string& n) : name(n) { cout << "    Tag(" << name << ") constructed\n"; }
    ~Tag() { cout << "    Tag(" << name << ") destroyed\n"; }
};

// Real Vehicle (Code/Vehicle.cpp) stays silent, so it is built first and silently.
// TracedVehicle adds printing; getPlate() already works inside its constructor body,
// which proves the Vehicle part was finished first.
class TracedVehicle : public Vehicle {
private:
    Tag tag;

public:
    explicit TracedVehicle(const string& plate) : Vehicle(plate), tag("TracedVehicle member") {
        cout << "    TracedVehicle constructor body (base already built, plate = " << getPlate() << ")\n";
    }
    ~TracedVehicle() override {
        cout << "    TracedVehicle destructor body (base not destroyed yet, plate = " << getPlate() << ")\n";
    }

    int getTypeCode() const override { return 9; }
    string getTypeName() const override { return "TracedVehicle"; }
    int getRatePerHour() const override { return 5; }
    SlotSize getRequiredSlot() const override { return SMALL; }
};

class TracedBike : public TracedVehicle {
public:
    explicit TracedBike(const string& plate) : TracedVehicle(plate) {
        cout << "    TracedBike constructor body\n";
    }
    ~TracedBike() override { cout << "    TracedBike destructor body\n"; }
};

// Reads the hidden pointer stored at the start of a polymorphic object.
const void* vptrOf(const Vehicle& v) {
    const void* p = nullptr;
    memcpy(&p, static_cast<const void*>(&v), sizeof(p));
    return p;
}

int main() {
    cout << "=== (a) Constructor / destructor order ===\n";
    cout << "Building a TracedBike (Vehicle <- TracedVehicle <- TracedBike):\n";
    {
        TracedBike b("demo 1");
        cout << "  ...object alive...\n";
        cout << "Leaving the scope, destroying it:\n";
    }
    cout << "Rule: construct base -> members -> derived body; destroy in exactly the reverse order.\n\n";

    cout << "Deleting through a Vehicle* (needs the virtual destructor):\n";
    {
        Vehicle* p = new TracedBike("demo 2");
        delete p;   // ~Vehicle is virtual, so ~TracedBike and ~TracedVehicle run too
    }
    cout << "\n";

    cout << "=== (b) The hidden vptr ===\n";
    cout << "sizeof(std::string) = " << sizeof(string) << "\n";
    cout << "sizeof(Vehicle)     = " << sizeof(Vehicle) << "   (only data member is the plate string)\n";
    cout << "sizeof(Bike)        = " << sizeof(Bike) << "\n";
    cout << "Extra bytes beyond the string = " << sizeof(Vehicle) - sizeof(string)
         << "  -> the hidden vptr (virtual table pointer)\n\n";

    cout << "=== (c) One vtable per class, one vptr per object ===\n";
    Bike bike1("B1");
    Bike bike2("B2");
    Car car("C1");
    Truck truck("T1");
    cout << "vptr of bike1 : " << vptrOf(bike1) << "\n";
    cout << "vptr of bike2 : " << vptrOf(bike2) << "\n";
    cout << "vptr of car   : " << vptrOf(car) << "\n";
    cout << "vptr of truck : " << vptrOf(truck) << "\n";
    cout << "bike1 and bike2 share a vptr : " << (vptrOf(bike1) == vptrOf(bike2) ? "yes" : "no") << "\n";
    cout << "bike1 and car share a vptr   : " << (vptrOf(bike1) == vptrOf(car) ? "yes" : "no") << "\n\n";

    cout << "=== (d) Base-class pointer, dynamic binding ===\n";
    Vehicle* vehicles[] = {&bike1, &car, &truck};
    for (Vehicle* v : vehicles) {
        // The compiler only knows "Vehicle*". The vptr picks the real getRatePerHour() at run time.
        cout << v->getTypeName() << " -> Rs. " << v->getRatePerHour() << " per hour\n";
    }
    return 0;
}
