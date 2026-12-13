#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <ctime>
#include <limits>
#include <stdexcept>
#include <utility>
using namespace std;

class ICUException : public runtime_error {
public:
    explicit ICUException(const string& msg) : runtime_error(msg) {}
};

string getCurrentTime() {
    time_t now = time(nullptr);
    tm* local = localtime(&now);
    char buf[30];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", local);
    return string(buf);
}

int readInt(const string& msg, int lo = numeric_limits<int>::min(),
            int hi = numeric_limits<int>::max(), const string& label = "input") {
    int v;
    while (true) {
        cout << msg;
        if (cin >> v && v >= lo && v <= hi) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return v;
        }
        cout << "Invalid " << label << "!\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

double readDouble(const string& msg, double lo = 0.0, double hi = 300.0) {
    double v;
    while (true) {
        cout << msg;
        if (cin >> v && v >= lo && v <= hi) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return v;
        }
        cout << "Invalid reading!\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readText(const string& msg) {
    string s;
    cout << msg;
    getline(cin, s);
    return s;
}

template <typename T>
void showValue(const string& label, const T& val) {
    cout << left << setw(27) << label << val << endl;
}

void printLine() { cout << "============================================\n"; }

class Person {
private:
    string name;
    int id;
public:
    Person(string n = "", int i = 0) : name(move(n)), id(i) {}
    virtual ~Person() = default;
    string getName() const { return name; }
    int getID() const { return id; }
    virtual string getRole() const = 0;
    virtual void performDuty() const = 0;
};

class ClinicalReviewer {
public:
    virtual void reviewPatient() const = 0;
    virtual ~ClinicalReviewer() = default;
};

class DataEntry {
public:
    virtual void enterData() const = 0;
    virtual ~DataEntry() = default;
};

class Doctor : public Person, public ClinicalReviewer {
private:
    string specialization;
public:
    Doctor(string n, int id, string s) : Person(move(n), id), specialization(move(s)) {}
    string getRole() const override { return "Doctor"; }
    void performDuty() const override { cout << "Doctor is reviewing ICU patients.\n"; }
    void reviewPatient() const override { cout << "Reviewing medical records...\n"; }
    void reviewPatient(const string& patientName) const { cout << "Reviewing patient: " << patientName << endl; }
    void showSpecialization() const { showValue("Specialization:", specialization); }
};

class Nurse : public Person, public DataEntry {
public:
    Nurse(string n, int id) : Person(move(n), id) {}
    string getRole() const override { return "Nurse"; }
    void performDuty() const override { cout << "Nurse is monitoring ICU patients.\n"; }
    void enterData() const override { cout << "Nurse is entering patient readings.\n"; }
    void enterData(const string& patientName) const { cout << "Entering readings for: " << patientName << endl; }
};

class VitalSigns {
private:
    double temperature;
    int heartRate, oxygenLevel, bloodPressure;
public:
    VitalSigns(double t = 0.0, int h = 0, int o = 0, int b = 0)
        : temperature(t), heartRate(h), oxygenLevel(o), bloodPressure(b) {}
    double getTemperature() const { return temperature; }
    int getHeartRate() const { return heartRate; }
    int getOxygen() const { return oxygenLevel; }
    int getBloodPressure() const { return bloodPressure; }

    bool isCritical() const {
        return oxygenLevel < 90 || heartRate > 130 || heartRate < 50 ||
               temperature >= 39.0 || temperature < 35.0 || bloodPressure >= 180 || bloodPressure < 80;
    }

    bool needsReview() const {
        return temperature < 36.0 || temperature > 37.5 || heartRate < 60 ||
               heartRate > 100 || oxygenLevel < 95 || bloodPressure < 90 || bloodPressure > 120;
    }

    string getStatus() const {
        return isCritical() ? "CRITICAL" : (needsReview() ? "WARNING" : "NORMAL");
    }

    friend ostream& operator<<(ostream& out, const VitalSigns& v) {
        out << fixed << setprecision(1)
            << "Temperature      : " << v.temperature << " C\n"
            << "Heart Rate       : " << v.heartRate << " BPM\n"
            << "Oxygen Level     : " << v.oxygenLevel << " %\n"
            << "Blood Pressure   : " << v.bloodPressure << " mmHg\n";
        return out;
    }
};

class ReadingRecord {
private:
    VitalSigns readings;
    string timestamp;
public:
    ReadingRecord(VitalSigns v = VitalSigns(), string time = "") : readings(v), timestamp(move(time)) {}
    VitalSigns getReadings() const { return readings; }
    string getTimestamp() const { return timestamp; }
    void show() const {
        cout << "\nTime: " << timestamp << endl << readings << "Status: " << readings.getStatus() << endl;
    }
};

class Patient {
private:
    static int totalPatients;
    int caseNumber, patientID, age, bedNumber;
    string name, gender, diagnosis;
    vector<ReadingRecord> history;
    vector<string> notes;
public:
    Patient() : caseNumber(0), patientID(0), age(0), bedNumber(0) {}
    Patient(int c, int id, string n, int a, string g, string d, int bed, VitalSigns v)
        : caseNumber(c), patientID(id), age(a), bedNumber(bed),
          name(move(n)), gender(move(g)), diagnosis(move(d)) {
        history.emplace_back(v, getCurrentTime());
        totalPatients++;
    }

    int getCaseNumber() const { return caseNumber; }
    int getPatientID() const { return patientID; }
    string getName() const { return name; }
    int getAge() const { return age; }
    string getGender() const { return gender; }
    string getDiagnosis() const { return diagnosis; }
    int getBedNumber() const { return bedNumber; }
    static int getTotalPatients() { return totalPatients; }

    VitalSigns getCurrentReadings() const {
        return history.empty() ? VitalSigns() : history.back().getReadings();
    }

    bool needsReview() const { return getCurrentReadings().needsReview(); }
    void setBedNumber(int bed) { bedNumber = bed; }
    void addNote(const string& note) { notes.push_back(note); }
    void addNote(const string& staffName, const string& note) { notes.push_back("By " + staffName + ": " + note); }
    void updateVitalSigns(const VitalSigns& v) { history.emplace_back(v, getCurrentTime()); }
    void updateVitalSigns(double t, int h, int o, int b) { updateVitalSigns(VitalSigns(t, h, o, b)); }

    void showDetails() const {
        printLine();
        cout << "             PATIENT DETAILS\n";
        printLine();
        showValue("Case Number:", caseNumber);
        showValue("Patient ID:", patientID);
        showValue("Patient Name:", name);
        showValue("Age:", age);
        showValue("Gender:", gender);
        showValue("Diagnosis:", diagnosis);
        showValue("Bed Number:", bedNumber == 0 ? string("Not Assigned") : to_string(bedNumber));
        cout << "\n---------- CURRENT VITAL SIGNS ----------\n" << getCurrentReadings()
             << "Current Status: " << getCurrentReadings().getStatus() << endl
             << "\n---------- MEDICAL NOTES ----------\n";
        if (notes.empty()) cout << "No notes available.\n";
        else for (const auto& n : notes) cout << "- " << n << endl;
        printLine();
    }

    void showHistory() const {
        cout << "\n========== VITAL SIGNS HISTORY ==========\n";
        if (history.empty()) { cout << "No history available.\n"; return; }
        for (const auto& r : history) { r.show(); cout << "----------------------------------------\n"; }
    }

    bool matches(const string& key) const {
        return name.find(key) != string::npos || to_string(patientID) == key || to_string(caseNumber) == key;
    }

    friend bool operator==(const Patient& a, const Patient& b) { return a.patientID == b.patientID; }

    void save(ofstream& file) const {
        file << caseNumber << " " << patientID << " " << age << " " << bedNumber << "\n"
             << quoted(name) << " " << quoted(gender) << " " << quoted(diagnosis) << "\n"
             << history.size() << "\n";
        for (const auto& r : history) {
            VitalSigns v = r.getReadings();
            file << quoted(r.getTimestamp()) << " " << v.getTemperature() << " "
                 << v.getHeartRate() << " " << v.getOxygen() << " " << v.getBloodPressure() << "\n";
        }
        file << notes.size() << "\n";
        for (const auto& n : notes) file << quoted(n) << "\n";
    }

    static Patient load(ifstream& file) {
        Patient p;
        file >> p.caseNumber >> p.patientID >> p.age >> p.bedNumber
             >> quoted(p.name) >> quoted(p.gender) >> quoted(p.diagnosis);
        size_t hCount = 0, nCount = 0;
        file >> hCount;
        p.history.clear();
        for (size_t i = 0; i < hCount; i++) {
            string tm; double t = 0.0; int h = 0, o = 0, b = 0;
            file >> quoted(tm) >> t >> h >> o >> b;
            p.history.emplace_back(VitalSigns(t, h, o, b), tm);
        }
        file >> nCount;
        p.notes.clear();
        for (size_t i = 0; i < nCount; i++) {
            string n; file >> quoted(n); p.notes.push_back(n);
        }
        totalPatients++;
        return p;
    }
};
int Patient::totalPatients = 0;

class ICUBed {
private:
    int bedNumber, patientID;
public:
    explicit ICUBed(int number = 0) : bedNumber(number), patientID(-1) {}
    int getBedNumber() const { return bedNumber; }
    int getPatientID() const { return patientID; }
    bool isAvailable() const { return patientID == -1; }
    void assign(int id) {
        if (!isAvailable()) throw ICUException("This bed is already occupied.");
        patientID = id;
    }
    void release() {
        if (isAvailable()) throw ICUException("This bed is already available.");
        patientID = -1;
    }
    void show() const {
        cout << "Bed " << bedNumber << " : "
             << (isAvailable() ? "AVAILABLE" : "OCCUPIED | Patient ID: " + to_string(patientID)) << endl;
    }
};

class Alert {
private:
    int patientID;
    string patientName, severity, message, timestamp;
public:
    Alert(int id, string n, string s, string m)
        : patientID(id), patientName(move(n)), severity(move(s)), message(move(m)), timestamp(getCurrentTime()) {}
    string getSeverity() const { return severity; }
    void show() const {
        cout << "\n[" << severity << "] Patient: " << patientName << " | ID: " << patientID << endl
             << "Reason: " << message << endl << "Time: " << timestamp << endl;
    }
};

class AlertManager {
public:
    vector<Alert> generate(const vector<Patient>& patients) const {
        vector<Alert> alerts;
        for (const auto& p : patients) {
            VitalSigns v = p.getCurrentReadings();
            string msg;
            if (v.getOxygen() < 90) msg += "Oxygen level below educational threshold. ";
            if (v.getHeartRate() > 130 || v.getHeartRate() < 50) msg += "Heart rate requires review. ";
            if (v.getTemperature() >= 39.0 || v.getTemperature() < 35.0) msg += "Temperature requires review. ";
            if (v.getBloodPressure() >= 180 || v.getBloodPressure() < 80) msg += "Blood pressure requires review. ";
            if (!msg.empty()) alerts.emplace_back(p.getPatientID(), p.getName(), "CRITICAL", msg);
            else if (v.needsReview())
                alerts.emplace_back(p.getPatientID(), p.getName(), "WARNING",
                                    "One or more readings are outside educational reference limits.");
        }
        return alerts;
    }

    void show(const vector<Patient>& patients) const {
        auto alerts = generate(patients);
        printLine();
        cout << "              ALERT CENTER\n";
        printLine();
        if (alerts.empty()) { cout << "No active alerts.\n"; return; }
        for (const auto& a : alerts) a.show();
        cout << "\nTotal Active Alerts: " << alerts.size() << endl;
    }
};

class Report {
private:
    string content;
public:
    explicit Report(string c) : content(move(c)) {}
    void display() const { printLine(); cout << "                ICU REPORT\n"; printLine(); cout << content; }

    void exportTXT() const {
        ofstream file("ICU_Report.txt");
        if (!file) throw ICUException("Could not create TXT report.");
        file << content;
        cout << "TXT report exported successfully.\n";
    }

    void exportCSV(const vector<Patient>& patients) const {
        ofstream file("ICU_Report.csv");
        if (!file) throw ICUException("Could not create CSV report.");
        file << "Case,Patient ID,Name,Age,Diagnosis,Bed,Temperature,Heart Rate,Oxygen,Blood Pressure,Status\n";
        for (const auto& p : patients) {
            VitalSigns v = p.getCurrentReadings();
            file << p.getCaseNumber() << "," << p.getPatientID() << "," << quoted(p.getName()) << ","
                 << p.getAge() << "," << quoted(p.getDiagnosis()) << "," << p.getBedNumber() << ","
                 << v.getTemperature() << "," << v.getHeartRate() << "," << v.getOxygen() << ","
                 << v.getBloodPressure() << "," << v.getStatus() << "\n";
        }
        cout << "CSV report exported successfully.\n";
    }
};

class Database {
private:
    string filename;
public:
    explicit Database(string f = "ICU_Database.txt") : filename(move(f)) {}

    bool load(vector<Patient>& patients) {
        ifstream file(filename);
        size_t count = 0;
        if (!file || !(file >> count)) return false;
        vector<Patient> loaded;
        for (size_t i = 0; i < count; i++) {
            if (!file) throw ICUException("Database file is incomplete or corrupted.");
            loaded.push_back(Patient::load(file));
            if (!file) throw ICUException("Could not read patient data.");
        }
        patients = move(loaded);
        return true;
    }

    void save(const vector<Patient>& patients) const {
        ofstream file(filename);
        if (!file) throw ICUException("Could not save database.");
        file << patients.size() << "\n";
        for (const auto& p : patients) p.save(file);
    }
};

class ICUManager {
private:
    vector<Patient> patients;
    vector<ICUBed> beds;
    Database database;
    AlertManager alertManager;

    Patient* requirePatient(int caseNumber) {
        for (auto& p : patients) if (p.getCaseNumber() == caseNumber) return &p;
        throw ICUException("Patient case not found.");
    }
public:
    ICUManager() : database("ICU_Database.txt") {
        for (int i = 101; i <= 108; i++) beds.emplace_back(i);
    }

    vector<Patient>& getPatients() { return patients; }
    const vector<Patient>& getPatients() const { return patients; }
    void saveData() { database.save(patients); }

    void loadData() {
        if (!database.load(patients)) {
            cout << "No previous database found. Loading demo patients...\n";
            addDemoPatients();
            saveData();
        } else cout << "Previous database loaded successfully.\n";
        rebuildBeds();
    }

    ICUBed* findBed(int number) {
        for (auto& b : beds) if (b.getBedNumber() == number) return &b;
        return nullptr;
    }

    void rebuildBeds() {
        for (auto& b : beds) if (!b.isAvailable()) b.release();
        for (auto& p : patients) {
            if (p.getBedNumber() != 0) {
                ICUBed* bed = findBed(p.getBedNumber());
                if (bed && bed->isAvailable()) bed->assign(p.getPatientID());
                else { cout << "Warning: Bed conflict for patient " << p.getName() << ".\n"; p.setBedNumber(0); }
            }
        }
    }

    void addPatient(const Patient& p) {
        for (const auto& ex : patients)
            if (ex.getPatientID() == p.getPatientID() || ex.getCaseNumber() == p.getCaseNumber())
                throw ICUException("Patient ID or Case Number already exists.");
        if (p.getBedNumber() != 0) {
            ICUBed* target = findBed(p.getBedNumber());
            if (!target) throw ICUException("Invalid bed number.");
            if (!target->isAvailable()) throw ICUException("Selected bed is already occupied.");
        }
        patients.push_back(p);
        if (p.getBedNumber() != 0) findBed(p.getBedNumber())->assign(p.getPatientID());
        saveData();
    }

    void addDemoPatients() {
        patients.emplace_back(1, 1001, "Omar Hassan", 45, "Male", "Respiratory Problem", 101, VitalSigns(37.0, 85, 98, 120));
        patients.emplace_back(2, 1002, "Mona Ahmed", 60, "Female", "Heart Condition", 102, VitalSigns(38.5, 115, 89, 145));
        patients.emplace_back(3, 1003, "Ali Mahmoud", 35, "Male", "Post Surgery", 103, VitalSigns(36.8, 75, 97, 115));
        patients.emplace_back(4, 1004, "Nour Samir", 50, "Female", "General Monitoring", 104, VitalSigns(37.2, 90, 96, 118));
    }

    void showPatients() const {
        printLine(); cout << "              PATIENTS LIST\n"; printLine();
        if (patients.empty()) { cout << "No patients in ICU.\n"; return; }
        for (const auto& p : patients) p.showDetails();
    }

    void searchPatient(const string& key) const {
        bool found = false;
        for (const auto& p : patients) if (p.matches(key)) { p.showDetails(); found = true; }
        if (!found) cout << "No matching patient found for: " << key << endl;
    }

    void updateVitals(int caseNumber, const VitalSigns& v) {
        requirePatient(caseNumber)->updateVitalSigns(v);
        saveData();
        cout << "Vital signs updated successfully.\n";
    }

    void addPatientNote(int caseNumber, const string& staffName, const string& note) {
        Patient* p = requirePatient(caseNumber);
        staffName.empty() ? p->addNote(note) : p->addNote(staffName, note);
        saveData();
        cout << "Note added successfully.\n";
    }

    void assignBedToPatient(int caseNumber, int bedNumber) {
        Patient* p = requirePatient(caseNumber);
        ICUBed* newBed = findBed(bedNumber);
        if (!newBed) throw ICUException("Bed number does not exist.");
        if (!newBed->isAvailable()) throw ICUException("Target bed is already occupied.");
        if (p->getBedNumber() != 0) {
            ICUBed* oldBed = findBed(p->getBedNumber());
            if (oldBed && !oldBed->isAvailable()) oldBed->release();
        }
        newBed->assign(p->getPatientID());
        p->setBedNumber(bedNumber);
        saveData();
        cout << "Bed " << bedNumber << " assigned to " << p->getName() << ".\n";
    }

    void releasePatientBed(int caseNumber) {
        Patient* p = requirePatient(caseNumber);
        if (p->getBedNumber() == 0) throw ICUException("Patient does not have an assigned bed.");
        ICUBed* bed = findBed(p->getBedNumber());
        if (bed && !bed->isAvailable()) bed->release();
        p->setBedNumber(0);
        saveData();
        cout << "Bed released successfully.\n";
    }

    void showBeds() const {
        printLine(); cout << "                ICU BEDS\n"; printLine();
        for (const auto& b : beds) b.show();
    }

    void showAlerts() const { alertManager.show(patients); }

    Report buildReport() const {
        string text = "Generated at: " + getCurrentTime() + "\nTotal Patients: " + to_string(patients.size()) + "\n\n";
        for (const auto& p : patients) {
            text += "Case #" + to_string(p.getCaseNumber()) + " | ID: " + to_string(p.getPatientID()) +
                    " | Name: " + p.getName() +
                    " | Bed: " + (p.getBedNumber() == 0 ? "None" : to_string(p.getBedNumber())) +
                    " | Status: " + p.getCurrentReadings().getStatus() + "\n";
        }
        return Report(text);
    }
};

int main() {
    ICUManager manager;
    Doctor doc("Dr. Kareem Adel", 201, "Critical Care");
    Nurse nurse("Nurse Salma Hany", 301);
    try { manager.loadData(); } catch (const ICUException& e) { cout << "Error loading data: " << e.what() << endl; }

    while (true) {
        printLine();
        cout << "        ICU MONITORING SYSTEM MENU\n";
        printLine();
        cout << "1. Show All Patients\n2. Add New Patient\n3. Search Patient\n4. Update Vitals\n"
             << "5. Add Medical Note\n6. Show ICU Beds\n7. Assign / Release Bed\n8. Show Alerts\n"
             << "9. Display / Export Report\n10. Staff Duty Demo\n0. Exit\n";
        int choice = readInt("Choose an option: ");
        try {
            if (choice == 0) { manager.saveData(); cout << "Exiting system. Goodbye!\n"; break; }
            else if (choice == 1) manager.showPatients();
            else if (choice == 2) {
                int c = readInt("Case Number: "), id = readInt("Patient ID: ");
                string name = readText("Name: ");
                int age = readInt("Age (1-130): ", 1, 130, "age");
                string gender = readText("Gender: "), diag = readText("Diagnosis: ");
                int bed = readInt("Bed Number (0 for none, 101-108): ", 0, 108, "bed");
                double temp = readDouble("Temperature (C): ");
                int hr = readInt("Heart Rate (BPM, 0-300): ", 0, 300, "heart rate");
                int o2 = readInt("Oxygen Level (%, 0-100): ", 0, 100, "oxygen level");
                int bp = readInt("Blood Pressure (mmHg, 0-300): ", 0, 300, "blood pressure");
                manager.addPatient(Patient(c, id, name, age, gender, diag, bed, VitalSigns(temp, hr, o2, bp)));
                cout << "Patient added successfully.\n";
            } else if (choice == 3) manager.searchPatient(readText("Enter name, ID, or case number: "));
            else if (choice == 4) {
                int c = readInt("Case Number: ");
                double temp = readDouble("New Temperature (C): ");
                int hr = readInt("New Heart Rate (BPM, 0-300): ", 0, 300, "heart rate");
                int o2 = readInt("New Oxygen Level (%, 0-100): ", 0, 100, "oxygen level");
                int bp = readInt("New Blood Pressure (mmHg, 0-300): ", 0, 300, "blood pressure");
                manager.updateVitals(c, VitalSigns(temp, hr, o2, bp));
            } else if (choice == 5) {
                int c = readInt("Case Number: ");
                string staff = readText("Staff Name (optional): "), note = readText("Note: ");
                manager.addPatientNote(c, staff, note);
            } else if (choice == 6) manager.showBeds();
            else if (choice == 7) {
                int c = readInt("Case Number: "), act = readInt("1. Assign Bed | 2. Release Bed: ");
                if (act == 1) manager.assignBedToPatient(c, readInt("Bed Number (101-108): "));
                else if (act == 2) manager.releasePatientBed(c);
                else cout << "Invalid bed action.\n";
            } else if (choice == 8) manager.showAlerts();
            else if (choice == 9) {
                Report rep = manager.buildReport();
                rep.display();
                int exp = readInt("Export? 1. TXT | 2. CSV | 0. No: ");
                if (exp == 1) rep.exportTXT();
                else if (exp == 2) rep.exportCSV(manager.getPatients());
            } else if (choice == 10) {
                doc.performDuty(); doc.reviewPatient(); doc.showSpecialization();
                nurse.performDuty(); nurse.enterData();
            } else cout << "Invalid choice!\n";
        } catch (const ICUException& e) { cout << "ICU Error: " << e.what() << endl; }
    }
    return 0;
}