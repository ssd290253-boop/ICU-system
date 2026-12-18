#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <limits>
using namespace std;

int readInt(const string& msg, int lo = -1000000, int hi = 1000000) {
    int x;
    while (true) {
        cout << msg;
        if (cin >> x && x >= lo && x <= hi) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return x;
        }
        cout << "Invalid input.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

double readDouble(const string& msg, double lo = 0.0, double hi = 300.0) {
    double x;
    while (true) {
        cout << msg;
        if (cin >> x && x >= lo && x <= hi) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return x;
        }
        cout << "Invalid value.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readLine(const string& msg) {
    string s;
    cout << msg;
    getline(cin, s);
    return s;
}

class Person {
protected:
    int id;
    string name;
    int age;

public:
    Person(int i = 0, string n = "", int a = 0)
        : id(i), name(move(n)), age(a) {}

    virtual ~Person() = default;

    int getId() const { return id; }
    string getName() const { return name; }
    int getAge() const { return age; }

    virtual string getRole() const { return "Person"; }
    virtual void printInfo() const {
        cout << "ID: " << id << " | Name: " << name
             << " | Age: " << age << " | Role: " << getRole() << "\n";
    }
};

struct Vitals {
    double temp = 37.0;
    int hr = 80;
    int o2 = 98;
    int bp = 120;

    string status() const {
        if (o2 < 90 || hr > 130 || hr < 50 || temp >= 39.0 || temp < 35.0 || bp >= 180 || bp < 80)
            return "CRITICAL";
        if (o2 < 95 || hr > 100 || hr < 60 || temp > 37.5 || temp < 36.0 || bp > 120 || bp < 90)
            return "WARNING";
        return "NORMAL";
    }

    void print() const {
        cout << "Temp: " << temp << "C | HR: " << hr
             << " | O2: " << o2 << "% | BP: " << bp
             << " | Status: " << status() << "\n";
    }
};

class Patient : public Person {
private:
    string diagnosis;
    int bed;
    Vitals vitals;

public:
    Patient() : Person(0, "", 0), bed(0) {}
    Patient(int i, string n, int a, string d, int b, Vitals v)
        : Person(i, move(n), a), diagnosis(move(d)), bed(b), vitals(v) {}

    string getRole() const override { return "Patient"; }
    string getDiagnosis() const { return diagnosis; }
    int getBed() const { return bed; }
    Vitals getVitals() const { return vitals; }

    void setBed(int b) { bed = b; }
    void setVitals(Vitals v) { vitals = v; }

    void printInfo() const override {
        cout << "----------------------------------------\n";
        Person::printInfo();
        cout << "Diagnosis: " << diagnosis
             << " | Bed: " << (bed == 0 ? "None" : to_string(bed)) << "\n";
        vitals.print();
    }
};

class ICUManager {
private:
    vector<Patient> patients;

    bool bedTaken(int b) const {
        if (b == 0) return false;
        for (const auto& p : patients) if (p.getBed() == b) return true;
        return false;
    }

    Patient* findPatient(int id) {
        for (auto& p : patients) if (p.getId() == id) return &p;
        return nullptr;
    }

public:
    void seedDemo() {
        patients.push_back(Patient(1, "Omar Ali", 45, "Respiratory", 101, {37.0, 82, 98, 120}));
        patients.push_back(Patient(2, "Mona Hassan", 60, "Cardiac", 102, {38.6, 118, 88, 150}));
    }

    void addPatient(const Patient& p) {
        if (findPatient(p.getId())) {
            cout << "Patient ID already exists.\n";
            return;
        }
        if (p.getBed() < 0 || (p.getBed() != 0 && (p.getBed() < 101 || p.getBed() > 106))) {
            cout << "Invalid bed number (available 101-106 or 0).\n";
            return;
        }
        if (bedTaken(p.getBed())) {
            cout << "Bed is occupied.\n";
            return;
        }
        patients.push_back(p);
        cout << "Patient added.\n";
    }

    void showAll() const {
        if (patients.empty()) { cout << "No patients.\n"; return; }
        for (const auto& p : patients) p.printInfo();
    }

    void updateVitals(int id, Vitals v) {
        Patient* p = findPatient(id);
        if (!p) { cout << "Patient not found.\n"; return; }
        p->setVitals(v);
        cout << "Updated.\n";
    }

    void showAlerts() const {
        bool found = false;
        for (const auto& p : patients) {
            string st = p.getVitals().status();
            if (st != "NORMAL") {
                found = true;
                cout << "[" << st << "] " << p.getName() << " (ID: " << p.getId() << ") -> ";
                p.getVitals().print();
            }
        }
        if (!found) cout << "No alerts.\n";
    }

    void save(const string& file = "icu_simple.txt") const {
        ofstream out(file);
        if (!out) return;4
        out << patients.size() << "\n";
        for (const auto& p : patients) {
            Vitals v = p.getVitals();
            out << p.getId() << "\n" << p.getName() << "\n" << p.getAge() << "\n"
                << p.getDiagnosis() << "\n" << p.getBed() << "\n"
                << v.temp << " " << v.hr << " " << v.o2 << " " << v.bp << "\n";
        }
    }

    void load(const string& file = "icu_simple.txt") {
        ifstream in(file);
        size_t n = 0;
        if (!in || !(in >> n)) { seedDemo(); return; }
        in.ignore(numeric_limits<streamsize>::max(), '\n');
        patients.clear();
        for (size_t i = 0; i < n; i++) {
            int id = 0, age = 0, bed = 0, hr = 80, o2 = 98, bp = 120;
            double temp = 37.0;
            string name, diag;
            if (!(in >> id)) break;
            in.ignore(numeric_limits<streamsize>::max(), '\n');
            getline(in, name);
            in >> age;
            in.ignore(numeric_limits<streamsize>::max(), '\n');
            getline(in, diag);
            in >> bed >> temp >> hr >> o2 >> bp;
            patients.push_back(Patient(id, name, age, diag, bed, {temp, hr, o2, bp}));
        }
        if (patients.empty()) seedDemo();
    }
};

int main() {
    ICUManager icu;
    icu.load();

    while (true) {
        cout << "\n1. Show Patients | 2. Add Patient | 3. Update Vitals | 4. Alerts | 0. Exit\n";
        int ch = readInt("Choose: ", 0, 4);
        if (ch == 0) { icu.save(); break; }
        if (ch == 1) icu.showAll();
        else if (ch == 2) {
            int id = readInt("ID: ", 1);
            string name = readLine("Name: ");
            int age = readInt("Age (1-130): ", 1, 130);
            string diag = readLine("Diagnosis: ");
            int bed = readInt("Bed (0 or 101-106): ", 0, 106);
            double t = readDouble("Temp: ", 20.0, 45.0);
            int hr = readInt("HR (0-300): ", 0, 300);
            int o2 = readInt("O2 (0-100): ", 0, 100);
            int bp = readInt("BP (0-300): ", 0, 300);
            icu.addPatient(Patient(id, name, age, diag, bed, {t, hr, o2, bp}));
        } else if (ch == 3) {
            int id = readInt("ID: ", 1);
            double t = readDouble("Temp: ", 20.0, 45.0);
            int hr = readInt("HR (0-300): ", 0, 300);
            int o2 = readInt("O2 (0-100): ", 0, 100);
            int bp = readInt("BP (0-300): ", 0, 300);
            icu.updateVitals(id, {t, hr, o2, bp});
        } else if (ch == 4) icu.showAlerts();
    }
    return 0;
}