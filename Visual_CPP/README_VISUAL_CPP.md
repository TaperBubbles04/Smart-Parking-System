# Visual C++ GUI: Smart Parking Lot Management System

This folder contains the Win32 desktop interface (`ParkingLot_Win32.cpp`). It replaces the console `main.cpp` and uses **exactly the same classes** from `Code/`, so every rule (slot sizes, pricing, members, saving) behaves the same in both apps.

---

## 1. What the GUI Contains

- **Bay grid:** one row per floor, 6 bays each. Green = free, red = busy, with the slot size shown. The header shows free slots and the current pricing plan.
- **1. Park Vehicle:** plate, vehicle type (drop-down), entry day, entry time (hour, minute, AM/PM drop-down). After parking, the new ticket ID is filled into the Unpark panel.
- **2. Unpark Vehicle:** ticket ID, exit day and exit time. Prints the closed ticket with duration, discount and fee.
- **3. Members:** plate, name and plan (Monthly Pass 30% / VIP 50%).
- **4. Output & Tools:**
  - **Lookup**: shows any ticket by ID
  - **History**: shows every visit for a plate
  - **Pricing + Apply Pricing**: switches between Hourly, Peak Hour and Day Pass
  - **Lot Status**, **Report**, **Export CSV** (`tickets.csv`) and **Clear Output**
- **Errors:** any `ParkingException` (lot full, duplicate vehicle, bad ticket, bad time, empty plate…) is shown in a pop-up.
- **Saving:** data is loaded from `parking_data.txt` on start and saved after every change, in the folder the program runs from.

---

## 2. Build from the Command Line

The GUI needs every `Code/*.cpp` file **except** `main.cpp`.

### Method A: MSVC (`cl.exe`)
Open the **Developer Command Prompt for VS**:

```cmd
cd Visual_CPP
cl /EHsc /std:c++17 ParkingLot_Win32.cpp ..\Code\Time.cpp ..\Code\Vehicle.cpp ..\Code\Slot.cpp ..\Code\Ticket.cpp ..\Code\Pricing.cpp ..\Code\Member.cpp ..\Code\ParkingLot.cpp ..\Code\ParkingLotIO.cpp user32.lib gdi32.lib /Fe:parking_gui.exe
parking_gui.exe
```

### Method B: MinGW `g++` on Windows

```cmd
cd Visual_CPP
g++ ParkingLot_Win32.cpp ../Code/Time.cpp ../Code/Vehicle.cpp ../Code/Slot.cpp ../Code/Ticket.cpp ../Code/Pricing.cpp ../Code/Member.cpp ../Code/ParkingLot.cpp ../Code/ParkingLotIO.cpp -mwindows -static -o parking_gui.exe
parking_gui.exe
```

### Method C: Linux (MinGW + Wine)

```bash
sudo apt install -y g++-mingw-w64-x86-64 wine
cd Visual_CPP
x86_64-w64-mingw32-g++ ParkingLot_Win32.cpp ../Code/Time.cpp ../Code/Vehicle.cpp ../Code/Slot.cpp ../Code/Ticket.cpp ../Code/Pricing.cpp ../Code/Member.cpp ../Code/ParkingLot.cpp ../Code/ParkingLotIO.cpp -mwindows -static -o parking_gui.exe
wine parking_gui.exe
```

---

## 3. Build in the Visual Studio IDE

1. **Create a new project** → **Windows Desktop Application** (or **Empty Project**). Name it `SmartParkingGUI`.
2. Add `Code/ParkingSystem.h` under **Header Files**.
3. Add these under **Source Files**: `Time.cpp`, `Vehicle.cpp`, `Slot.cpp`, `Ticket.cpp`, `Pricing.cpp`, `Member.cpp`, `ParkingLot.cpp`, `ParkingLotIO.cpp` (all from `Code/`) and `Visual_CPP/ParkingLot_Win32.cpp`.
   *Do **not** add `Code/main.cpp`. The GUI has its own `WinMain` entry point.*
4. **Project → Properties → C/C++ → Precompiled Headers** → *Not Using Precompiled Headers*.
5. **Project → Properties → C/C++ → Language → C++ Language Standard** → *ISO C++17*.
6. If you used **Empty Project**, set **Linker → System → SubSystem** to *Windows*.
7. Press **Ctrl + F5**.

---

## 4. How the Code Works

1. `WinMain` loads `parking_data.txt`, then creates the window.
2. `WM_CREATE` builds every control with small helpers (`makeLabel`, `makeEdit`, `makeCombo`, `makeButton`…). The bay grid is built from `lot.getFloors()`, so it adapts if the floor layout constants change.
3. `WM_COMMAND` calls `handleButton()` inside a `try` followed by ordered handlers: `ParkingException` (shown as a warning pop-up), `std::exception` and `catch (...)` (shown as error pop-ups). Each button calls one `ParkingLot` method, writes the result into an `ostringstream` (the same `operator<<` and `write…()` functions the console uses), and saves the lot.
4. `refreshBays()` updates the grid text, and `WM_CTLCOLORSTATIC` colours each bay green or red.
