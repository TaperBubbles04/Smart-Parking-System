#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include "ParkingSystem.h"

using namespace std;

const string DATA_FILE = "parking_data.txt";
const string CSV_FILE = "tickets.csv";

// ---------- Safe input helpers (one whole line at a time, so bad input never breaks cin) ----------

string readLine(const string& prompt)
{
    cout << prompt;
    string line;
    if (!getline(cin, line))
    {
        cout << "\nInput closed. Goodbye!\n";
        exit(0);   // data is already saved after every change
    }
    return line;
}

int readInt(const string& prompt, int minValue, int maxValue)
{
    while (true)
    {
        istringstream in(readLine(prompt));
        int value;
        string extra;
        if (in >> value && !(in >> extra) && inRange(value, minValue, maxValue))
        {
            return value;
        }
        cout << "Please enter a number from " << minValue << " to " << maxValue << ".\n";
    }
}

Time readTime(const string& label)
{
    while (true)
    {
        istringstream in(readLine(label + " (DAY HH MM AM/PM, e.g. 1 9 30 AM): "));
        int day, h, m;
        string period;
        if (!(in >> day >> h >> m >> period))
        {
            cout << "Invalid input. Use spaces, like: 1 9 30 PM\n";
            continue;
        }
        try
        {
            return Time::fromTwelveHour(day, h, m, period);
        }
        catch (const InvalidTimeException &e)
        {
            cout << e.what() << "\n";
        }
    }
}

// ---------- Menu actions ----------

void doPark(ParkingLot &lot)
{
    string plate = normalizePlate(readLine("Enter plate number: "));   // throws if empty
    int type = readInt("Vehicle type (1 = Bike, 2 = Car, 3 = Truck): ", 1, 3);
    shared_ptr<Vehicle> v = makeVehicle(type, plate);

    int id = lot.park(v, readTime("Entry time"));
    cout << lot.getTicket(id);   // overloaded <<

    if (lot.isMember(v->getPlate()))
    {
        const Member &m = lot.getMember(v->getPlate());
        cout << "Member " << m.getName() << " (" << m.getPlanName() << "): "
             << m.getDiscountPercent() << "% off at exit.\n";
    }
    lot.saveToFile(DATA_FILE);
}

void doUnpark(ParkingLot &lot)
{
    int id = readInt("Enter ticket ID: ", 1, 1000000);
    try
    {
        lot.getTicket(id);   // check the ticket exists before asking for the time
        lot.unpark(id, readTime("Exit time"));
    }
    catch (const ParkingException &)
    {
        // Add context here, then pass the SAME exception object on to main's handlers.
        cout << "\nUnpark of ticket " << id << " failed:";
        throw;   // rethrow (not "throw e;", which would copy and slice the exception)
    }
    cout << lot.getTicket(id);   // shows exit time and fee
    lot.saveToFile(DATA_FILE);
}

void doLookup(const ParkingLot &lot)
{
    int id = readInt("Enter ticket ID: ", 1, 1000000);
    cout << lot.getTicket(id);
}

void doHistory(const ParkingLot &lot)
{
    lot.writeHistory(cout, readLine("Enter plate number: "));
}

void doAddMember(ParkingLot &lot)
{
    string plate = normalizePlate(readLine("Enter plate number: "));
    string name = readLine("Enter member name: ");
    int plan = readInt("Plan (1 = Monthly Pass 30% off, 2 = VIP 50% off): ", 1, 2);

    Member m(plate, name, plan);
    lot.addMember(m);
    cout << "\nMember saved: " << m.getName() << " - " << m.getPlate()
         << " (" << m.getPlanName() << ")\n";
    lot.saveToFile(DATA_FILE);
}

void doPricing(ParkingLot &lot)
{
    cout << "\nCurrent plan: " << lot.getPricingName() << "\n";
    cout << "1. Hourly     - rate x hours (rounded up)\n";
    cout << "2. Peak Hour  - Hourly + 50% if entry is 8-11 AM or 5-8 PM\n";
    cout << "3. Day Pass   - 8 hours' rate for every started 24 hours\n";
    lot.setPricing(readInt("Choose plan: ", 1, 3));
    cout << "Pricing plan is now: " << lot.getPricingName() << "\n";
    lot.saveToFile(DATA_FILE);
}

void doExport(const ParkingLot &lot)
{
    lot.exportCSV(CSV_FILE);
    cout << "\nAll tickets exported to " << CSV_FILE << "\n";
}

void showHelp()
{
    cout << "\n=========== HOW THIS SYSTEM WORKS ===========\n";
    cout << "The lot has " << FLOOR_COUNT << " floors. Each floor has " << SMALL_PER_FLOOR
         << " small, " << MEDIUM_PER_FLOOR << " medium and " << LARGE_PER_FLOOR << " large slot(s).\n\n";

    cout << "SLOTS\n";
    cout << "  - Bike needs Small, Car needs Medium, Truck needs Large.\n";
    cout << "  - A vehicle can use a bigger slot when its own size is full.\n";
    cout << "  - The smallest fitting slot on the lowest floor is used first.\n\n";

    cout << "PARKING AND LEAVING\n";
    cout << "  - Park: enter plate, vehicle type and entry time. Keep your Ticket ID.\n";
    cout << "  - Unpark: enter the Ticket ID and exit time. The fee is printed.\n";
    cout << "  - Plates ignore case and spaces: 'tn 01 ab 1234' = 'TN01AB1234'.\n\n";

    cout << "FEES\n";
    cout << "  - Rates per hour:  Bike Rs. 10 | Car Rs. 20 | Truck Rs. 40\n";
    cout << "  - Hourly: time rounded UP to full hours, minimum 1 hour.\n";
    cout << "  - Peak Hour: like Hourly, +50% if the entry is 8-11 AM or 5-8 PM.\n";
    cout << "  - Day Pass: 8 hours' rate for every started 24 hours.\n";
    cout << "  - Members: Monthly Pass 30% off, VIP 50% off.\n\n";

    cout << "TIME FORMAT\n";
    cout << "  - Day number, hour, minute and AM/PM, separated by spaces.\n";
    cout << "  - Day 1 is the first day, Day 2 the next day, and so on.\n";
    cout << "  - Example: entry 1 10 00 PM, exit 2 8 30 AM (overnight stay).\n\n";

    cout << "SAVING\n";
    cout << "  - Everything is saved to " << DATA_FILE << " after every change\n";
    cout << "    and loaded again when the program starts.\n";
    cout << "=============================================\n";
}

int main()
{
    ParkingLot lot;
    if (lot.loadFromFile(DATA_FILE))
    {
        cout << "Loaded saved data from " << DATA_FILE << "\n";
    }

    int choice;
    do
    {
        cout << "\n===== SMART PARKING SYSTEM =====\n";
        cout << "1. Park a vehicle\n";
        cout << "2. Unpark a vehicle\n";
        cout << "3. Show lot status\n";
        cout << "4. Look up a ticket\n";
        cout << "5. Vehicle history (by plate)\n";
        cout << "6. Add a member\n";
        cout << "7. Change pricing plan\n";
        cout << "8. Reports\n";
        cout << "9. Export tickets to CSV\n";
        cout << "10. How this system works\n";
        cout << "0. Exit\n";
        choice = readInt("Choice: ", 0, 10);

        try
        {
            switch (choice)
            {
            case 1:  doPark(lot); break;
            case 2:  doUnpark(lot); break;
            case 3:  lot.writeStatus(cout); break;
            case 4:  doLookup(lot); break;
            case 5:  doHistory(lot); break;
            case 6:  doAddMember(lot); break;
            case 7:  doPricing(lot); break;
            case 8:  lot.writeReport(cout); break;
            case 9:  doExport(lot); break;
            case 10: showHelp(); break;
            case 0:  cout << "Goodbye!\n"; break;
            }
        }
        // Handlers are tried top to bottom and the FIRST match wins, so the most
        // specific (most derived) types must come first. A LotFullException IS-A
        // ParkingException, so if that handler came first it would catch it and the
        // LotFullException handler below it could never run.
        catch (const LotFullException &e)
        {
            cout << "\nError: " << e.what() << "\n";
            cout << "Hint: try again after a vehicle leaves.\n";
        }
        catch (const DuplicateVehicleException &e)
        {
            cout << "\nError: " << e.what() << "\n";
        }
        catch (const ParkingException &e)   // every other parking error
        {
            cout << "\nError: " << e.what() << "\n";
        }
        catch (const exception &e)          // anything else from the standard library
        {
            cout << "\nUnexpected error: " << e.what() << "\n";
        }
        catch (...)                         // last resort: any other thrown type
        {
            cout << "\nUnknown error.\n";
        }
    } while (choice != 0);

    return 0;
}
