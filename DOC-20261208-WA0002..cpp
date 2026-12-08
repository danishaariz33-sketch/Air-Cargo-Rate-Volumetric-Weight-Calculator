// ============================================================
// P204 : Air Cargo Rate & Volumetric Weight Calculator
// Course : Object Oriented Programming Lab (C++)
// Concepts: Function Overloading, Constant Members, Structures,
//           Exception Handling, I/O Formatting
// ============================================================
#include <iostream>
#include <iomanip>
#include <cstring>
#include <string>
using namespace std;

// ---------- Exception class ----------
class CargoException {
    char msg[80];
public:
    CargoException(const char* m) { strncpy(msg, m, 79); msg[79] = '\0'; }
    const char* what() const { return msg; }
};

// ---------- Consignment structure ----------
struct Consignment {
    int    id;
    char   desc[25];
    char   dest[15];
    double weight;     // actual weight in kg
    bool   hasDims;    // true if dimensions are given
    double l, w, h;    // length, width, height in cm
    double rate;       // rate per kg (Rs) for the destination
    int    handling;   // 0 none, 1 perishable, 2 fragile, 3 dangerous goods
};

// ---------- Rate calculator ----------
class RateCalculator {
    const double volDivisor;   // cm^3 per kg (IATA standard 6000)
    const double minWeight;    // minimum chargeable weight in kg
public:
    RateCalculator() : volDivisor(6000.0), minWeight(10.0) {}

    double getDivisor() const   { return volDivisor; }
    double getMinWeight() const { return minWeight; }

    // volumetric weight from dimensions (cm)
    double volumetricWeight(double l, double w, double h) const {
        if (l <= 0 || w <= 0 || h <= 0)
            throw CargoException("Invalid dimensions: must be greater than 0");
        return (l * w * h) / volDivisor;
    }

    // chargeable weight = higher of actual and volumetric, but not below minimum
    double chargeableWeight(double actual, double vol) const {
        double cw = (actual > vol) ? actual : vol;
        return (cw < minWeight) ? minWeight : cw;
    }

    // ---- Overload 1: charge for weight only ----
    double charge(double weight, double rate) const {
        if (weight <= 0) throw CargoException("Invalid weight: must be greater than 0");
        if (rate <= 0)   throw CargoException("Invalid rate: must be greater than 0");
        return chargeableWeight(weight, 0) * rate;
    }

    // ---- Overload 2: charge for weight and volume ----
    double charge(double weight, double l, double w, double h, double rate) const {
        if (weight <= 0) throw CargoException("Invalid weight: must be greater than 0");
        if (rate <= 0)   throw CargoException("Invalid rate: must be greater than 0");
        double vol = volumetricWeight(l, w, h);
        return chargeableWeight(weight, vol) * rate;
    }

    // ---- Overload 3: weight, volume and special handling surcharge ----
    double charge(double weight, double l, double w, double h, double rate, int handling) const {
        double base = charge(weight, l, w, h, rate);
        return base + base * surchargePercent(handling) / 100.0;
    }

    // surcharge percentage for handling type
    double surchargePercent(int handling) const {
        switch (handling) {
            case 0: return 0.0;
            case 1: return 25.0;   // perishable
            case 2: return 15.0;   // fragile
            case 3: return 50.0;   // dangerous goods
            default: throw CargoException("Invalid handling code (use 0-3)");
        }
    }
};

// ---------- Cargo desk ----------
class CargoDesk {
    static const int MAX = 20;
    Consignment list[MAX];
    int count;
    RateCalculator calc;

    static const char* handlingName(int h) {
        switch (h) {
            case 0: return "None";
            case 1: return "Perishable";
            case 2: return "Fragile";
            case 3: return "Dangerous";
            default: return "Invalid";
        }
    }

public:
    CargoDesk() : count(0) {}

    void add(const Consignment& c) {
        if (count >= MAX) throw CargoException("Desk is full, cannot add more consignments");
        list[count++] = c;
    }

    void loadDemo() {
        Consignment a = {101, "Electronics", "Dubai",     12, true,  60, 50, 40, 350, 2};
        Consignment b = {102, "Garments",    "London",     8, false,  0,  0,  0, 520, 0};
        Consignment c = {103, "Flowers",     "Singapore", 30, true, 100, 80, 60, 400, 1};
        add(a); add(b); add(c);
        cout << "3 demo consignments loaded.\n";
    }

    void enterConsignment() {
        Consignment c;
        char ch;
        cout << "Consignment ID: ";            cin >> c.id;
        cout << "Description (one word): ";    cin >> c.desc;
        cout << "Destination (one word): ";    cin >> c.dest;
        cout << "Actual weight (kg): ";        cin >> c.weight;
        cout << "Rate per kg (Rs): ";          cin >> c.rate;
        cout << "Dimensions known? (y/n): ";   cin >> ch;
        c.hasDims = (ch == 'y' || ch == 'Y');
        c.l = c.w = c.h = 0;
        if (c.hasDims) {
            cout << "Length, Width, Height (cm): ";
            cin >> c.l >> c.w >> c.h;
        }
        cout << "Handling (0 None, 1 Perishable, 2 Fragile, 3 Dangerous): ";
        cin >> c.handling;
        add(c);
        cout << "Consignment added.\n";
    }

    void printSheet() const {
        if (count == 0) { cout << "No consignments yet.\n"; return; }
        cout << "\n=========================== AIR CARGO CHARGE SHEET ===========================\n";
        cout << "Volumetric divisor: " << calc.getDivisor()
             << " cm3/kg | Minimum chargeable weight: " << calc.getMinWeight() << " kg\n";
        cout << string(78, '-') << "\n";
        cout << left  << setw(6)  << "ID"
             << setw(13) << "Item"
             << setw(11) << "Dest"
             << right << setw(8)  << "Actual"
             << setw(8)  << "Vol"
             << setw(9)  << "Charge"
             << setw(11) << "Handling"
             << setw(12) << "Total(Rs)" << "\n";
        cout << string(78, '-') << "\n";

        double grand = 0;
        for (int i = 0; i < count; i++) {
            const Consignment& c = list[i];
            try {
                double vol = c.hasDims ? calc.volumetricWeight(c.l, c.w, c.h) : 0.0;
                double total;
                // pick the right overloaded charge()
                if (!c.hasDims)
                    total = calc.charge(c.weight, c.rate);
                else if (c.handling == 0)
                    total = calc.charge(c.weight, c.l, c.w, c.h, c.rate);
                else
                    total = calc.charge(c.weight, c.l, c.w, c.h, c.rate, c.handling);

                double cw = calc.chargeableWeight(c.weight, vol);
                cout << fixed << setprecision(2)
                     << left  << setw(6)  << c.id
                     << setw(13) << c.desc
                     << setw(11) << c.dest
                     << right << setw(8)  << c.weight
                     << setw(8)  << vol
                     << setw(9)  << cw
                     << setw(11) << handlingName(c.handling)
                     << setw(12) << total << "\n";
                grand += total;
            } catch (CargoException& e) {
                cout << left << setw(6) << c.id << "ERROR: " << e.what() << "\n";
            }
        }
        cout << string(78, '-') << "\n";
        cout << right << setw(66) << "GRAND TOTAL (Rs): " << setw(12) << fixed << setprecision(2) << grand << "\n";
        cout << "Charge column = chargeable weight in kg (higher of actual / volumetric, min applied)\n\n";
    }
};

int main() {
    CargoDesk desk;
    int choice;
    do {
        cout << "\n--- AIR CARGO RATE CALCULATOR ---\n"
             << "1. Load 3 demo consignments\n"
             << "2. Add a consignment manually\n"
             << "3. Print charge sheet\n"
             << "0. Exit\n"
             << "Choice: ";
        if (!(cin >> choice)) break;
        try {
            switch (choice) {
                case 1: desk.loadDemo(); break;
                case 2: desk.enterConsignment(); break;
                case 3: desk.printSheet(); break;
                case 0: cout << "Goodbye!\n"; break;
                default: cout << "Invalid choice.\n";
            }
        } catch (CargoException& e) {
            cout << "Error: " << e.what() << "\n";
        }
    } while (choice != 0);
    return 0;
}
