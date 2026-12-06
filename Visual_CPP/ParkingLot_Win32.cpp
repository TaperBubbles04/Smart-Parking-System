// Win32 desktop GUI for the Smart Parking System.
// It only replaces main.cpp: all parking logic comes from the same classes in Code/.
#include <windows.h>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#if __has_include("ParkingSystem.h")
#include "ParkingSystem.h"
#else
#include "../Code/ParkingSystem.h"
#endif

const char* DATA_FILE = "parking_data.txt";
const char* CSV_FILE = "tickets.csv";

ParkingLot lot;

// Button IDs
enum {
    ID_BTN_PARK = 101, ID_BTN_UNPARK, ID_BTN_MEMBER, ID_BTN_LOOKUP, ID_BTN_HISTORY,
    ID_BTN_PRICING, ID_BTN_STATUS, ID_BTN_REPORT, ID_BTN_EXPORT, ID_BTN_CLEAR
};

// Input controls
HWND hPlate, hType, hEntryD, hEntryH, hEntryM, hEntryAP;
HWND hTicketId, hExitD, hExitH, hExitM, hExitAP;
HWND hMemPlate, hMemName, hMemPlan;
HWND hLookupId, hHistPlate, hPricing;
HWND hOutput, hBaysGroup;
std::vector<HWND> hSlots;   // one box per slot, floor by floor

// Colors and fonts
HBRUSH hBgBrush, hBrushFree, hBrushBusy;
HFONT hFont, hFontBold, hFontTitle, hFontMono;

// ---------- Small helpers to create controls ----------

HWND makeControl(HWND parent, const char* cls, const char* text, DWORD style,
                 int x, int y, int w, int h, int id, HFONT font) {
    HWND ctl = CreateWindowA(cls, text, WS_VISIBLE | WS_CHILD | style, x, y, w, h,
                             parent, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessage(ctl, WM_SETFONT, (WPARAM)font, TRUE);
    return ctl;
}

HWND makeLabel(HWND p, const char* text, int x, int y, int w) {
    return makeControl(p, "STATIC", text, 0, x, y, w, 20, 0, hFont);
}

HWND makeEdit(HWND p, const char* text, int x, int y, int w) {
    return makeControl(p, "EDIT", text, WS_BORDER | ES_AUTOHSCROLL, x, y, w, 24, 0, hFont);
}

HWND makeNumber(HWND p, const char* text, int x, int y, int w) {
    HWND ctl = makeControl(p, "EDIT", text, WS_BORDER | ES_NUMBER | ES_CENTER, x, y, w, 24, 0, hFont);
    SendMessage(ctl, EM_SETLIMITTEXT, 6, 0);
    return ctl;
}

HWND makeButton(HWND p, const char* text, int x, int y, int w, int h, int id) {
    return makeControl(p, "BUTTON", text, BS_PUSHBUTTON, x, y, w, h, id, hFontBold);
}

HWND makeGroup(HWND p, const char* text, int x, int y, int w, int h) {
    return makeControl(p, "BUTTON", text, BS_GROUPBOX, x, y, w, h, 0, hFontBold);
}

HWND makeCombo(HWND p, int x, int y, int w, const std::vector<const char*>& items, int selected) {
    HWND ctl = makeControl(p, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL, x, y, w, 150, 0, hFont);
    for (const char* item : items) {
        SendMessageA(ctl, CB_ADDSTRING, 0, (LPARAM)item);
    }
    SendMessage(ctl, CB_SETCURSEL, selected, 0);
    return ctl;
}

// ---------- Helpers to read input ----------

std::string getText(HWND h) {
    char buf[256];
    GetWindowTextA(h, buf, 256);
    return buf;
}

int getInt(HWND h, const std::string& field) {
    std::string s = getText(h);
    if (s.empty()) {
        throw InvalidInputException(field + " is empty.");
    }
    return atoi(s.c_str());
}

int getChoice(HWND combo) {
    return (int)SendMessage(combo, CB_GETCURSEL, 0, 0);
}

Time readTime(HWND hD, HWND hH, HWND hM, HWND hAP) {
    std::string period = (getChoice(hAP) == 0) ? "AM" : "PM";
    return Time::fromTwelveHour(getInt(hD, "Day"), getInt(hH, "Hour"), getInt(hM, "Minute"), period);
}

// ---------- Output and slot grid ----------

// Multi-line edit controls need \r\n line breaks
void showOutput(const std::string& text) {
    std::string out;
    for (char c : text) {
        if (c == '\n') out += '\r';
        out += c;
    }
    SetWindowTextA(hOutput, out.c_str());
}

bool isBayFree(int index) {
    for (const Floor& f : lot.getFloors()) {
        if (index < (int)f.getSlots().size()) return f.getSlots()[index].isFree();
        index -= (int)f.getSlots().size();
    }
    return true;
}

void refreshBays(HWND hWnd) {
    int i = 0;
    for (const Floor& f : lot.getFloors()) {
        for (const Slot& s : f.getSlots()) {
            std::string txt = "S" + std::to_string(s.getNumber()) + " " + s.getSizeName()
                            + (s.isFree() ? " - FREE" : " - BUSY");
            SetWindowTextA(hSlots[i++], txt.c_str());
        }
    }
    std::string title = "Parking Bays - " + std::to_string(lot.getFreeSlots()) + "/"
                      + std::to_string(lot.getTotalSlots()) + " free  |  Pricing: " + lot.getPricingName();
    SetWindowTextA(hBaysGroup, title.c_str());
    InvalidateRect(hWnd, NULL, TRUE);
}

// ---------- Build the window ----------

void createControls(HWND hWnd) {
    makeControl(hWnd, "STATIC", "SMART PARKING LOT MANAGEMENT SYSTEM", SS_CENTER,
                20, 12, 955, 25, 0, hFontTitle);

    // Slot grid: one row per floor
    hBaysGroup = makeGroup(hWnd, "", 20, 42, 955, 100);
    for (const Floor& f : lot.getFloors()) {
        int y = 68 + (f.getNumber() - 1) * 34;
        std::string label = "Floor " + std::to_string(f.getNumber());
        makeControl(hWnd, "STATIC", label.c_str(), 0, 35, y + 3, 60, 20, 0, hFontBold);
        for (size_t s = 0; s < f.getSlots().size(); s++) {
            hSlots.push_back(makeControl(hWnd, "STATIC", "", SS_CENTER | WS_BORDER,
                                         100 + (int)s * 143, y, 136, 26, 0, hFontBold));
        }
    }

    std::vector<const char*> ampm = {"AM", "PM"};

    // Park panel
    makeGroup(hWnd, "1. Park Vehicle", 20, 152, 310, 215);
    makeLabel(hWnd, "Plate:", 35, 182, 85);       hPlate = makeEdit(hWnd, "TN01AB1234", 125, 180, 180);
    makeLabel(hWnd, "Type:", 35, 217, 85);        hType = makeCombo(hWnd, 125, 215, 180, {"Bike (small slot)", "Car (medium slot)", "Truck (large slot)"}, 1);
    makeLabel(hWnd, "Entry Day:", 35, 252, 85);   hEntryD = makeNumber(hWnd, "1", 125, 250, 40);
    makeLabel(hWnd, "(1 = first day)", 172, 252, 140);
    makeLabel(hWnd, "Entry Time:", 35, 287, 85);  hEntryH = makeNumber(hWnd, "9", 125, 285, 32);
    makeLabel(hWnd, ":", 161, 287, 8);            hEntryM = makeNumber(hWnd, "30", 171, 285, 32);
    hEntryAP = makeCombo(hWnd, 210, 285, 60, ampm, 0);
    makeButton(hWnd, "PARK VEHICLE", 125, 322, 150, 34, ID_BTN_PARK);

    // Unpark panel
    makeGroup(hWnd, "2. Unpark Vehicle (Exit && Billing)", 342, 152, 310, 215);
    makeLabel(hWnd, "Ticket ID:", 357, 182, 85);  hTicketId = makeNumber(hWnd, "1", 447, 180, 60);
    makeLabel(hWnd, "Exit Day:", 357, 217, 85);   hExitD = makeNumber(hWnd, "1", 447, 215, 40);
    makeLabel(hWnd, "Exit Time:", 357, 252, 85);  hExitH = makeNumber(hWnd, "11", 447, 250, 32);
    makeLabel(hWnd, ":", 483, 252, 8);            hExitM = makeNumber(hWnd, "05", 493, 250, 32);
    hExitAP = makeCombo(hWnd, 532, 250, 60, ampm, 0);
    makeButton(hWnd, "UNPARK && PAY", 447, 322, 160, 34, ID_BTN_UNPARK);

    // Members panel
    makeGroup(hWnd, "3. Members", 665, 152, 310, 215);
    makeLabel(hWnd, "Plate:", 680, 182, 85);      hMemPlate = makeEdit(hWnd, "", 770, 180, 190);
    makeLabel(hWnd, "Name:", 680, 217, 85);       hMemName = makeEdit(hWnd, "", 770, 215, 190);
    makeLabel(hWnd, "Plan:", 680, 252, 85);
    hMemPlan = makeCombo(hWnd, 770, 250, 190, {"Monthly Pass (30% off)", "VIP (50% off)"}, 0);
    makeButton(hWnd, "ADD MEMBER", 770, 322, 150, 34, ID_BTN_MEMBER);

    // Output + tools
    makeGroup(hWnd, "4. Output && Tools", 20, 377, 955, 265);
    hOutput = makeControl(hWnd, "EDIT", "System ready.\r\nEnter details above to park or unpark.",
                          WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
                          35, 402, 610, 225, 0, hFontMono);

    makeLabel(hWnd, "Ticket ID:", 665, 405, 75);  hLookupId = makeNumber(hWnd, "1", 745, 403, 100);
    makeButton(hWnd, "Lookup", 855, 401, 105, 28, ID_BTN_LOOKUP);
    makeLabel(hWnd, "Plate:", 665, 440, 75);      hHistPlate = makeEdit(hWnd, "", 745, 438, 100);
    makeButton(hWnd, "History", 855, 436, 105, 28, ID_BTN_HISTORY);
    makeLabel(hWnd, "Pricing:", 665, 475, 75);
    hPricing = makeCombo(hWnd, 745, 473, 215, {"Hourly", "Peak Hour (+50% at busy times)", "Day Pass (8 h rate per 24 h)"},
                         lot.getPricingType() - 1);
    makeButton(hWnd, "Apply Pricing", 745, 506, 215, 28, ID_BTN_PRICING);
    makeButton(hWnd, "Lot Status", 665, 545, 145, 30, ID_BTN_STATUS);
    makeButton(hWnd, "Report", 815, 545, 145, 30, ID_BTN_REPORT);
    makeButton(hWnd, "Export CSV", 665, 582, 145, 30, ID_BTN_EXPORT);
    makeButton(hWnd, "Clear Output", 815, 582, 145, 30, ID_BTN_CLEAR);

    refreshBays(hWnd);
}

// ---------- Button actions (any error is thrown as a ParkingException) ----------

void handleButton(HWND hWnd, int id) {
    std::ostringstream out;

    switch (id) {
    case ID_BTN_PARK: {
        std::shared_ptr<Vehicle> v = makeVehicle(getChoice(hType) + 1, getText(hPlate));
        int ticketId = lot.park(v, readTime(hEntryD, hEntryH, hEntryM, hEntryAP));
        out << lot.getTicket(ticketId);   // overloaded <<
        if (lot.isMember(v->getPlate())) {
            const Member& m = lot.getMember(v->getPlate());
            out << "Member " << m.getName() << " (" << m.getPlanName() << "): "
                << m.getDiscountPercent() << "% off at exit.\n";
        }
        SetWindowTextA(hTicketId, std::to_string(ticketId).c_str());   // ready for unpark
        lot.saveToFile(DATA_FILE);
        break;
    }
    case ID_BTN_UNPARK: {
        int ticketId = getInt(hTicketId, "Ticket ID");
        lot.unpark(ticketId, readTime(hExitD, hExitH, hExitM, hExitAP));
        out << lot.getTicket(ticketId);
        lot.saveToFile(DATA_FILE);
        break;
    }
    case ID_BTN_MEMBER: {
        Member m(getText(hMemPlate), getText(hMemName), getChoice(hMemPlan) + 1);
        lot.addMember(m);
        out << "Member saved: " << m.getName() << " - " << m.getPlate()
            << " (" << m.getPlanName() << ", " << m.getDiscountPercent() << "% off)\n";
        lot.saveToFile(DATA_FILE);
        break;
    }
    case ID_BTN_LOOKUP:
        out << lot.getTicket(getInt(hLookupId, "Ticket ID"));
        break;
    case ID_BTN_HISTORY:
        lot.writeHistory(out, getText(hHistPlate));
        break;
    case ID_BTN_PRICING:
        lot.setPricing(getChoice(hPricing) + 1);
        out << "Pricing plan is now: " << lot.getPricingName() << "\n";
        lot.saveToFile(DATA_FILE);
        break;
    case ID_BTN_STATUS:
        lot.writeStatus(out);
        break;
    case ID_BTN_REPORT:
        lot.writeReport(out);
        break;
    case ID_BTN_EXPORT:
        lot.exportCSV(CSV_FILE);
        out << "All tickets exported to " << CSV_FILE << "\n";
        break;
    case ID_BTN_CLEAR:
        out << "Output cleared.\nReady for new actions...";
        break;
    default:
        return;
    }

    showOutput(out.str());
    refreshBays(hWnd);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        hFont      = CreateFontA(15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, DEFAULT_QUALITY, 0, "Segoe UI");
        hFontBold  = CreateFontA(15, 0, 0, 0, FW_BOLD,   0, 0, 0, DEFAULT_CHARSET, 0, 0, DEFAULT_QUALITY, 0, "Segoe UI");
        hFontTitle = CreateFontA(19, 0, 0, 0, FW_BOLD,   0, 0, 0, DEFAULT_CHARSET, 0, 0, DEFAULT_QUALITY, 0, "Segoe UI");
        hFontMono  = CreateFontA(14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, DEFAULT_QUALITY, 0, "Consolas");
        hBgBrush   = CreateSolidBrush(RGB(245, 247, 250));
        hBrushFree = CreateSolidBrush(RGB(220, 252, 231));   // soft green
        hBrushBusy = CreateSolidBrush(RGB(254, 226, 226));   // soft red
        createControls(hWnd);
        break;

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND hCtrl = (HWND)lParam;
        for (size_t i = 0; i < hSlots.size(); i++) {
            if (hCtrl == hSlots[i]) {
                bool free = isBayFree((int)i);
                SetTextColor(hdc, free ? RGB(22, 101, 52) : RGB(153, 27, 27));
                SetBkColor(hdc, free ? RGB(220, 252, 231) : RGB(254, 226, 226));
                return (INT_PTR)(free ? hBrushFree : hBrushBusy);
            }
        }
        SetBkColor(hdc, RGB(245, 247, 250));
        return (INT_PTR)hBgBrush;
    }

    case WM_COMMAND:
        try {
            handleButton(hWnd, LOWORD(wParam));
        } catch (const ParkingException& e) {   // every parking error (derived types first, base last)
            MessageBoxA(hWnd, e.what(), "Error", MB_OK | MB_ICONWARNING);
        } catch (const std::exception& e) {     // anything else from the standard library
            MessageBoxA(hWnd, e.what(), "Unexpected error", MB_OK | MB_ICONERROR);
        } catch (...) {                         // last resort: any other thrown type
            MessageBoxA(hWnd, "Unknown error.", "Error", MB_OK | MB_ICONERROR);
        }
        break;

    case WM_DESTROY:
        DeleteObject(hBgBrush);
        DeleteObject(hBrushFree);
        DeleteObject(hBrushBusy);
        DeleteObject(hFont);
        DeleteObject(hFontBold);
        DeleteObject(hFontTitle);
        DeleteObject(hFontMono);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    lot.loadFromFile(DATA_FILE);   // restore the saved lot, if any

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "SmartParkingGUIClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(245, 247, 250));
    RegisterClassA(&wc);

    HWND hWnd = CreateWindowA(wc.lpszClassName, "Smart Parking Lot Management System - GUI",
                              WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                              CW_USEDEFAULT, CW_USEDEFAULT, 1010, 705, NULL, NULL, hInstance, NULL);
    if (!hWnd) return 0;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
