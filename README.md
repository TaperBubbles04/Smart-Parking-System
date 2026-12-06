# Smart Parking Lot Management System

A parking lot manager written in C++ for an Object-Oriented Programming course. It parks vehicles in a multi-floor lot, issues tickets, bills them with different pricing plans, gives member discounts, prints reports, and saves everything to a file. It has two front ends that share the same classes: a **console app** and a **Win32 desktop GUI**.

> **Status:** Final version. Covers every planned OOP concept: classes, constructors, encapsulation, abstraction, composition, operator overloading, **inheritance, polymorphism, templates, STL, exception handling and file streams**.

---

## Features

| Feature | What it does |
| --- | --- |
| **Multi-floor lot** | 2 floors × 6 slots = 12 slots. Each floor has 2 Small, 3 Medium and 1 Large slot |
| **Slot sizes** | Bike needs Small, Car needs Medium, Truck needs Large. A vehicle can use a bigger slot when its own size is full |
| **Smart allocation** | Picks the *smallest* fitting slot on the *lowest* floor first, so bikes don't block truck bays |
| **3 pricing plans** | Hourly, Peak Hour (+50%) and Day Pass. Switchable at any time |
| **Overnight stays** | Times carry a day number, so a stay can cross midnight (e.g. Day 1 10 PM → Day 2 8 AM) |
| **Members** | Monthly Pass (30% off) and VIP (50% off), applied automatically at exit |
| **Vehicle history** | All past tickets for a plate, with total paid |
| **Reports** | Occupancy (overall and per floor), revenue by vehicle type, discounts given |
| **CSV export** | Writes every ticket to `tickets.csv`, which opens in Excel |
| **Auto save / load** | Lot state is saved to `parking_data.txt` after every change and restored on start |
| **Input safety** | Wrong input never crashes or hangs the program. Plates ignore case and spaces (`tn 01-ab 1234` = `TN01AB1234`) |

---

## OOP Concepts Used

| Concept | Where it is used |
| --- | --- |
| **Classes and Objects** | `Time`, `Vehicle`, `Bike`, `Car`, `Truck`, `Slot`, `Floor`, `Ticket`, `Member`, `PricingStrategy` (+3 plans), `ParkingLot` |
| **Constructors** | Default and parameterized constructors in every class. Constructors also validate (`Time`, `Member`, `Vehicle`) |
| **Encapsulation** | All data members are `private`, changed only through methods like `Slot::occupy()` / `release()` |
| **Abstraction** | Front ends only call `park()`, `unpark()`, `writeReport()` and so on. Slot search, billing and file formats stay hidden in `ParkingLot` |
| **Inheritance** | `Bike`, `Car`, `Truck` inherit from `Vehicle`. `HourlyPricing`, `PeakHourPricing`, `DayPassPricing` inherit from `PricingStrategy`. All exceptions inherit from `ParkingException`, which inherits from `std::runtime_error` (three levels). Constructors call their base constructor (`Bike(...) : Vehicle(plate)`). Construction/destruction order is shown in `Demos/oop_internals_demo.cpp` |
| **Polymorphism** | Pure virtual functions (`getRatePerHour()`, `getRequiredSlot()`, `calculateFee()`) are called through base-class pointers. The fee depends on *both* the vehicle type and the active pricing plan at runtime. Virtual destructors make deleting a derived object through a base pointer safe. The hidden vptr and the shared vtable are shown in `Demos/oop_internals_demo.cpp` |
| **Abstract classes** | `Vehicle` and `PricingStrategy` cannot be created directly |
| **Composition** | `ParkingLot` has `Floor`s, `Floor` has `Slot`s, `Ticket` has two `Time`s and a `Vehicle` |
| **Operator Overloading** | `Time::operator-` (minutes between), `Time::operator<` (earlier than), `operator<<` for `Time` and `Ticket` |
| **Templates** | **Function template** `inRange<T>(value, lo, hi)` (used by the console `readInt` and the `Time` checks). **Class template** `Repository<K, V>`, a generic store used for tickets (`int → Ticket`), members (`string → Member`) and parked vehicles (`string → int`) |
| **STL** | `vector`, `map`, `string`, `shared_ptr`, `unique_ptr`, `make_shared`, `make_unique` |
| **Exception Handling** | Custom exceptions: `LotFullException`, `DuplicateVehicleException`, `InvalidTicketException`, `InvalidTimeException`, `InvalidInputException`. The console `main` uses **ordered `catch` blocks**: `LotFullException` (adds a hint), `DuplicateVehicleException`, `ParkingException`, `std::exception`, then `catch (...)`. Derived types come before their base. `doUnpark` catches a `ParkingException`, prints context, and **rethrows with `throw;`**. The GUI uses the chain `ParkingException`, `std::exception`, `catch (...)` |
| **File Streams** | `ofstream` / `ifstream` for save/load and CSV export. `ostringstream` turns reports into GUI text |
| **Factory functions** | `makeVehicle(type, plate)` and `makePricing(type)` create the right subclass |

---

## Project Structure

```
Smart-Parking-System/
├── Code/
│   ├── ParkingSystem.h     # All class declarations + inRange<T> and Repository<K,V> templates + exceptions
│   ├── Time.cpp            # Time: day + clock, operator-, operator<, operator<<
│   ├── Vehicle.cpp         # Vehicle base class, Bike/Car/Truck, makeVehicle(), normalizePlate()
│   ├── Slot.cpp            # Slot (with size) and Floor
│   ├── Ticket.cpp          # Ticket and its operator<<
│   ├── Pricing.cpp         # PricingStrategy and the 3 pricing plans
│   ├── Member.cpp          # Member (Monthly Pass / VIP)
│   ├── ParkingLot.cpp      # park / unpark / members / pricing
│   ├── ParkingLotIO.cpp    # status, history, report, CSV export, save / load
│   └── main.cpp            # Console menu (the only file using cin/cout)
├── Demos/
│   └── oop_internals_demo.cpp  # Stand-alone demo: ctor/dtor order, vptr, vtable sharing (not part of the product)
├── Visual_CPP/
│   ├── ParkingLot_Win32.cpp  # Win32 desktop GUI (replaces main.cpp)
│   └── README_VISUAL_CPP.md  # GUI build guide
└── README.md
```

The domain classes never read from the keyboard or print to the screen directly. Reports are written to any `std::ostream`, so the console passes `cout` and the GUI passes an `ostringstream`. This is why both front ends share 100% of the logic.

---

## Class Overview

| Class | Responsibility |
| --- | --- |
| `Time` | Day number + hour + minute. Validates itself. `fromTwelveHour()` converts AM/PM input |
| `Vehicle` *(abstract)* | Holds the normalized plate. Subclasses give type name, hourly rate and required slot size |
| `Bike` / `Car` / `Truck` | Rs. 10 / 20 / 40 per hour. Need Small / Medium / Large slot |
| `Slot` | Number, size, free/occupied, and which ticket is using it |
| `Floor` | A numbered list of slots |
| `Ticket` | Vehicle, floor, slot, entry/exit time, fee, discount, active/closed |
| `PricingStrategy` *(abstract)* | `calculateFee(vehicle, entry, exit)`, implemented by `HourlyPricing`, `PeakHourPricing`, `DayPassPricing` |
| `Member` | Plate, name and plan (Monthly Pass 30% / VIP 50%) |
| `Repository<K,V>` *(template)* | Small wrapper over `std::map`: `add`, `get`, `contains`, `remove`, `getAll` |
| `ParkingLot` | Owns floors, tickets and members. `park()`, `unpark()`, reports and file I/O |

---

## Fee Rules

| Vehicle | Rate per hour | Slot needed |
| --- | --- | --- |
| Bike | Rs. 10 | Small |
| Car | Rs. 20 | Medium |
| Truck | Rs. 40 | Large |

| Pricing plan | Formula |
| --- | --- |
| **Hourly** *(default)* | rate × hours. Time is **rounded up** (95 min = 2 h), minimum 1 hour |
| **Peak Hour** | Hourly fee **+50%** if the vehicle *entered* between 8–11 AM or 5–8 PM |
| **Day Pass** | 8 hours' rate for every started 24 hours |

**Member discount** is taken off the final fee: Monthly Pass 30%, VIP 50%.
The pricing plan in use **at exit** is the one that is charged.

---

## Build and Run

### Console app (g++)

```bash
cd Code
g++ *.cpp -o parking
```

Then run it:

| Terminal | Command |
| --- | --- |
| Windows Command Prompt (`cmd`) | `parking` |
| Windows PowerShell | `.\parking` |
| Linux / macOS / Git Bash | `./parking` |

### OOP internals demo (optional, not part of the app)

A small separate program that prints constructor/destructor order, proves the hidden vptr with `sizeof`, and shows dynamic binding. Run from the project root:

```bash
g++ -std=c++17 -Wall -Wextra -I Code Demos/oop_internals_demo.cpp Code/Vehicle.cpp -o oop_demo
./oop_demo
```

On Windows use `oop_demo.exe` (PowerShell: `.\oop_demo.exe`). Delete the built file before submitting; it is an executable.

### Console app (Visual Studio)

1. Create a new **Console App** (C++) project and delete the sample `.cpp`
2. Add `Code/ParkingSystem.h` under Header Files and **all** `Code/*.cpp` files under Source Files
3. Press **Ctrl + F5**

### Desktop GUI

```bash
cd Visual_CPP
g++ ParkingLot_Win32.cpp ../Code/Time.cpp ../Code/Vehicle.cpp ../Code/Slot.cpp ../Code/Ticket.cpp ../Code/Pricing.cpp ../Code/Member.cpp ../Code/ParkingLot.cpp ../Code/ParkingLotIO.cpp -mwindows -static -o parking_gui.exe
parking_gui.exe
```

See [Visual_CPP/README_VISUAL_CPP.md](Visual_CPP/README_VISUAL_CPP.md) for MSVC, Visual Studio and Linux (Wine) instructions.

> Both apps save to `parking_data.txt` **in the folder they are run from**. Delete that file to start with an empty lot.

---

## Console Menu

```
===== SMART PARKING SYSTEM =====
1. Park a vehicle
2. Unpark a vehicle
3. Show lot status
4. Look up a ticket
5. Vehicle history (by plate)
6. Add a member
7. Change pricing plan
8. Reports
9. Export tickets to CSV
10. How this system works
0. Exit
```

Times are typed as `DAY HH MM AM/PM`. For example, `1 9 30 AM` is 9:30 AM on Day 1, and `2 8 00 am` is 8:00 AM the next day.

---

## How to Test the Console App

Start with a clean lot: delete `parking_data.txt` if it exists, then run the console app. Each test lists what to type and what you should see.

### 1. Basic park and unpark

| Step | Input | Expected |
| --- | --- | --- |
| Park | `1` → `TN01AB1234` → `2` → `1 9 30 AM` | Ticket 1, Car, **Floor 1, Slot 3** (first Medium slot) |
| Unpark | `2` → `1` → `1 11 05 AM` | Duration 1 h 35 min, **Fee Rs. 40** (rounded up to 2 h × 20) |

### 2. Error handling (nothing should crash or hang)

| Input | Expected |
| --- | --- |
| Menu choice `abc` or `99` | "Please enter a number from 0 to 10." |
| Park with an empty plate | "Error: Plate number cannot be empty." |
| Time `1 13 00 PM` or `1 9 PM` | Asks for the time again |
| Park `tn01 ab1234` while TN01AB1234 is parked | "This vehicle is already parked." (plates are normalized) |
| Unpark ticket `999` | "No ticket with ID 999." |
| Unpark the same ticket twice | "Ticket 1 is already closed." |
| Exit time earlier than entry | "Exit time cannot be before entry time." |

### 3. Slot sizes and floors

1. Park 3 trucks (`T1`, `T2`, `T3`). The first goes to **F1 S6**, the second to **F2 S6**, and the third gets **"no free slot can fit this Truck"** (the console adds the hint "try again after a vehicle leaves").
2. Park 5 bikes. The first four fill the Small slots (F1 S1, F1 S2, F2 S1, F2 S2) and the **fifth overflows into a Medium slot**.
3. Menu `3` shows every slot with its size and who is parked there.

### 4. Overnight stay

Park a truck at `1 11 00 PM` and unpark it at `2 8 30 AM`. Duration is **9 h 30 min**, fee is **Rs. 400** (10 h × 40).

### 5. Pricing plans

| Plan (menu `7`) | Test | Expected fee |
| --- | --- | --- |
| 2 Peak Hour | Car in `1 9 00 AM`, out `1 10 05 AM` | 2 h × 20 = 40, +50% = **Rs. 60** |
| 2 Peak Hour | Car in `1 1 00 PM`, out `1 2 05 PM` (off-peak) | **Rs. 40** |
| 3 Day Pass | Bike in `1 1 00 PM`, out `3 1 00 PM` (48 h) | 2 days × 8 × 10 = **Rs. 160** |

### 6. Members

1. Menu `6` → plate `TN01AB1234`, name `Mohit Kumar`, plan `2` (VIP).
2. Park and unpark that car (Peak Hour, 9:00 → 10:05 AM). The ticket shows **Discount Rs. 30** and **Fee Rs. 30**.

### 7. History, reports and CSV

- Menu `5` → `TN01AB1234` lists every visit and the total paid.
- Menu `8` shows occupancy, revenue per vehicle type and discounts given.
- Menu `9` creates `tickets.csv`. Open it in Excel and check that it has one row per ticket.

### 8. Save and load

Park a few vehicles, choose `0` to exit, then run the program again. It prints **"Loaded saved data"**, and menu `3` shows the same occupied slots. Ticket numbers carry on from where they stopped.

---

## How to Test the GUI

### Build and open it

In Command Prompt:

```cmd
cd Visual_CPP
g++ ParkingLot_Win32.cpp ../Code/Time.cpp ../Code/Vehicle.cpp ../Code/Slot.cpp ../Code/Ticket.cpp ../Code/Pricing.cpp ../Code/Member.cpp ../Code/ParkingLot.cpp ../Code/ParkingLotIO.cpp -mwindows -static -o parking_gui.exe
parking_gui
```

You can also double-click `parking_gui.exe`. To start with an empty lot, delete `Visual_CPP\parking_data.txt` if it exists.

### 1. Park and unpark

1. Leave the default values in the Park panel (TN01AB1234, Car, Day 1, 9:30 AM) and click **PARK VEHICLE**.
   - The output shows Ticket 1 at **Floor 1, Slot 3**.
   - The F1 S3 box turns **red**.
   - The Unpark panel's Ticket ID is filled with 1.
2. Leave the Unpark values as they are (Day 1, 11:05 AM) and click **UNPARK & PAY**.
   - The output shows **Fee Rs. 40**.
   - F1 S3 turns **green** again.

### 2. Error pop-ups

| What to do | Pop-up message |
| --- | --- |
| Park the same plate twice | "This vehicle is already parked." |
| Clear the Plate box, then Park | "Plate number cannot be empty." |
| Set Entry Time hour to `13`, then Park | "Invalid time…" |
| Unpark ticket `99` | "No ticket with ID 99." |
| Unpark a ticket that's already closed | "Ticket 1 is already closed." |
| Exit earlier than entry, e.g. 8:00 AM | "Exit time cannot be before entry time." |

### 3. Slot sizes

- Choose Type **Truck** and park plates `T1`, `T2` and `T3`. They go to F1 S6, then F2 S6, and the third shows "no free slot can fit this Truck".
- Park 5 bikes (`B1` to `B5`). The 5th moves up to a **Medium** slot.

### 4. Overnight stay

- Park with entry Day 1, 11:00 PM.
- Unpark with exit Day 2, 8:30 AM. The duration is 9 h 30 min, charged across both days.

### 5. Members and pricing

1. In Members, enter plate `TN01AB1234`, name `Mohit Kumar`, plan **VIP**, then click **ADD MEMBER**.
2. Choose **Peak Hour** in the Pricing list and click **Apply Pricing**. The grid header changes to "Pricing: Peak Hour".
3. Park that car at Day 1, 9:00 AM, then unpark it at 10:05 AM. The ticket shows **Discount Rs. 30, Fee Rs. 30**.

### 6. Tools

- **Lookup**: enter a ticket ID to see that ticket.
- **History**: enter `TN01AB1234` to see every visit and the total paid.
- **Lot Status**: lists every slot and who is parked there.
- **Report**: shows occupancy, revenue by vehicle type and discounts.
- **Export CSV**: creates `Visual_CPP\tickets.csv`, which opens in Excel.

### 7. Save and reload

Park a few vehicles, close the window and open `parking_gui` again. The red and green bays come back the same.

### 8. Console and GUI share data

Copy `Code\parking_data.txt` into `Visual_CPP\` and open the GUI. It shows the lot you built in the console app.

---

## Sample Run

```
Enter plate number: TN01AB1234
Vehicle type (1 = Bike, 2 = Car, 3 = Truck): 2
Entry time (DAY HH MM AM/PM, e.g. 1 9 30 AM): 1 9 30 AM

------- PARKING TICKET -------
Ticket ID : 1
Vehicle   : TN01AB1234 (Car)
Slot      : Floor 1, Slot 3
Entry     : Day 1, 09:30 AM
Status    : PARKED
------------------------------
```

```
Enter ticket ID: 1
Exit time (DAY HH MM AM/PM, e.g. 1 9 30 AM): 1 11 05 AM

------- PARKING TICKET -------
Ticket ID : 1
Vehicle   : TN01AB1234 (Car)
Slot      : Floor 1, Slot 3
Entry     : Day 1, 09:30 AM
Exit      : Day 1, 11:05 AM
Duration  : 1 h 35 min
Fee       : Rs. 40
Status    : CLOSED
------------------------------
```

---

## Changes Since the Mid-Sem Version

**Bugs fixed**
- Typing letters where a number was expected made the console loop forever. All input is now read line by line and re-asked if invalid.
- The GUI accepted invalid vehicle types (treated as Car), times like 25:99, and lowercase `pm` (treated as AM). It now uses drop-down lists and validated times.
- Slot and ticket lookups had no bounds checks.
- After 100 tickets in total, the lot reported "full" even with free slots. The fixed arrays are gone.
- `tn01ab1234` and `TN01AB1234` were treated as different vehicles.

**Roadmap completed**
- [x] Inheritance: `Bike`, `Car`, `Truck` derive from `Vehicle`
- [x] Polymorphism: virtual `getRatePerHour()`, `getRequiredSlot()`, `calculateFee()`
- [x] STL: `vector`, `map` and smart pointers replace fixed arrays
- [x] Exception handling: custom exception classes replace return codes
- [x] Stream handling: save/load with `ofstream`/`ifstream`, plus CSV export
- [x] GUI: Visual C++ desktop front end

**New features:** slot sizes, multiple floors, pricing strategies, overnight stays, members, history, reports, CSV export, the `Repository<K,V>` class template and the `inRange<T>` function template, ordered `catch` blocks with `catch (...)`, a rethrow, and the `Demos/` internals demo.

---

## Team

_Add team member names and roll numbers here._

## Course

Object-Oriented Programming (C++), final project submission.
