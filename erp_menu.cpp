#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <memory>   // for shared_ptr
#include <thread>
#include <mutex>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <functional>
#include <random>   // for modern random
#include <limits>   // for numeric_limits
using namespace std;

// -------------------- Utilities --------------------
static inline string trim(const string &s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

template<typename T> T convertFromString(const string &s);
template<> int convertFromString<int>(const string &s) { return stoi(s); }
template<> string convertFromString<string>(const string &s) { return s; }
template <typename T>
void robustInput(T &var) {
    while (!(cin >> var)) {
        // If input failed (e.g. user entered "abc" instead of 10)
        cout << "Invalid input. Please enter a value of type " << typeid(T).name() << ": ";
        cin.clear(); // Clear error flags
        cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Discard bad input
    }
    // Clear the leftover newline character so subsequent getlines don't fail
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// -------------------- CourseRecord --------------------
template<typename CourseCodeT>
struct CourseRecord {
    CourseCodeT code;
    double grade; // -1 for current (no grade), otherwise 0..10
    CourseRecord() = default;
    CourseRecord(const CourseCodeT &c, double g): code(c), grade(g) {}
};




// -------------------- Student class template --------------------
template<typename RollT, typename CourseCodeT>
class Student {
    private:
    string name_;
    RollT roll_;
    string branch_;
    int start_year_;
    vector<CourseRecord<CourseCodeT>> current_courses_;
    vector<CourseRecord<CourseCodeT>> previous_courses_;
    public:
    Student(string name, RollT roll, string branch, int start_year)
    : name_(move(name)), roll_(roll), branch_(move(branch)), start_year_(start_year) {}
    const string& name() const { return name_; }
    const RollT& roll() const { return roll_; }
    const string& branch() const { return branch_; }
    int start_year() const { return start_year_; }
    void addCurrentCourse(const CourseCodeT &c) { current_courses_.emplace_back(c, -1.0); }
    void addPreviousCourse(const CourseCodeT &c, double grade) { previous_courses_.emplace_back(c, grade); }
    pair<bool,double> getGradeIfPresent(const CourseCodeT &c) const {
        for (const auto &r : previous_courses_) if (r.code == c) return {true,r.grade};
        return {false, -1.0};
    }
    // expose previous courses iteration safely
    const vector<CourseRecord<CourseCodeT>>& previousCourses() const { return previous_courses_; }
    const vector<CourseRecord<CourseCodeT>>& currentCourses() const { return current_courses_; }
    void printBrief(ostream &os) const {
        os << "[" << name_ << " | roll: ";
        if constexpr (is_same<RollT,string>::value) os << roll_;
        else os << roll_;
        os << " | branch: " << branch_ << " | sy: " << start_year_ << "]";
    }
    // print full (useful for saving csv)
    string toCSVRow() const {
        ostringstream os;
        os << name_ << ",";
        if constexpr (is_same<RollT,string>::value) os << roll_;
        else os << roll_;
        os << "," << branch_ << "," << start_year_ << ",";
        // current courses
        for (size_t i=0;i<current_courses_.size();++i){
            if (i) os << ";";
            if constexpr (is_same<CourseCodeT,string>::value) os << current_courses_[i].code;
            else os << current_courses_[i].code;
        }
        os << ",";
        for (size_t i=0;i<previous_courses_.size();++i){
            if (i) os << ";";
            if constexpr (is_same<CourseCodeT,string>::value) os << previous_courses_[i].code;
            else os << previous_courses_[i].code;
            os << ":" << fixed << setprecision(1) << previous_courses_[i].grade;
        }
        return os.str();
    }
};
// -------------------- Course index types --------------------
template<typename RollT, typename CourseCodeT>
struct CourseIndexEntry {
    shared_ptr<Student<RollT,CourseCodeT>> student;
    double grade;
};
template<typename RollT, typename CourseCodeT>
struct GradeDescComp {
    bool operator()(const CourseIndexEntry<RollT,CourseCodeT> &a,
                    const CourseIndexEntry<RollT,CourseCodeT> &b) const {
        if (a.grade != b.grade) return a.grade > b.grade;
        return a.student->name() < b.student->name();
    }
};

// -------------------- CSV parsing (templated) --------------------
template<typename RollT, typename CourseCodeT>
shared_ptr<Student<RollT,CourseCodeT>> parseStudentCSVLine(const string &line) {
    // expected: name,roll,branch,start_year,current_courses,previous_courses
    string s = line;
    vector<string> cols;
    string cur;
    stringstream ss(s);
    while (getline(ss, cur, ',')) cols.push_back(trim(cur));
    if (cols.size() < 6) throw runtime_error("CSV line incomplete");
    string name = cols[0];
    RollT roll = convertFromString<RollT>(cols[1]);
    string branch = cols[2];
    int sy = stoi(cols[3]);
    auto stud = make_shared<Student<RollT,CourseCodeT>>(name, roll, branch, sy);
    // current
    if (!cols[4].empty()) {
        stringstream cs(cols[4]);
        string t;
        while (getline(cs, t, ';')) {
            t = trim(t);
            if (t.empty()) continue;
            CourseCodeT code = convertFromString<CourseCodeT>(t);
            stud->addCurrentCourse(code);
        }
    }
    // previous
    if (!cols[5].empty()) {
        stringstream ps(cols[5]);
        string t;
        while (getline(ps, t, ';')) {
            t = trim(t);
            if (t.empty()) continue;
            auto pos = t.find(':');
            if (pos==string::npos) continue;
            string code_s = trim(t.substr(0,pos));
            string g_s = trim(t.substr(pos+1));
            CourseCodeT code = convertFromString<CourseCodeT>(code_s);
            double g = stod(g_s);
            stud->addPreviousCourse(code, g);
        }
    }
    return stud;
}


// -------------------- Utility functions to generate demo data --------------------
vector<string> sample_names_first = {"Aarav","Vivaan","Aditya","Vihaan","Arjun","Sai","Anaya","Isha","Sakshi","Neha","Rohan","Karan","Aditi","Priya","Rhea","Arnav","Kriti","Tanvi","Meera","Kabir","Dev","Esha","Sameer","Maya","Tanya","Nikhil","Divya","Ritu","Kunal","Pooja"};
vector<string> sample_names_last  = {"Sharma","Verma","Kumar","Singh","Gupta","Mehta","Kapoor","Jain","Agarwal","Bose","Chowdhury","Patel","Rao","Saxena","Malhotra","Nair","Reddy","Menon","Chopra","Bhat"};
vector<string> branches = {"CSE","ECE","ME","CE","BIOTECH","MATH","PHYS","CHEM","IT","DESIGN"};
vector<string> course_pool = {"OOPD","DSA","DBMS","OS","CN","AI","ML","MATH101","PHY101","CHEM101","EE201","HS202","STAT205","SOFT303","HCI","SE","NM","ENG101","BIO110","ROB301"};

string randName() {
    return sample_names_first[rand()%sample_names_first.size()] + " " + sample_names_last[rand()%sample_names_last.size()];
}
string randRollString() {
    int year = 2017 + (rand() % 8);
    char buf[64];
    snprintf(buf, sizeof(buf), "IIIT%d%03d", year, (rand() % 999) + 1);
    return string(buf);
}


int randRollInt(int i) {
    return 20000 + i;
}
vector<string> pickCurrentCourses() {
    int k = 1 + rand()%3;
    vector<string> out;
    unordered_set<int> used;
    while ((int)out.size() < k) {
        int idx = rand()%course_pool.size();
        if (used.insert(idx).second) out.push_back(course_pool[idx]);
    }
    return out;
}
vector<pair<string,double>> pickPreviousCourses() {
    int k = 3 + rand()%4;
    vector<pair<string,double>> out;
    unordered_set<int> used;
    while ((int)out.size() < k) {
        int idx = rand()%course_pool.size();
        if (used.insert(idx).second) {
            double g = 5.0 + (rand()%51)/10.0; // 5.0 to 10.0 step 0.1-ish
            out.emplace_back(course_pool[idx], g);
        }
    }
    return out;
}
// -------------------- Parallel sort helper --------------------
mutex cout_mtx;
template<typename RollT, typename CourseCodeT>
void parallelSortStudents(vector< shared_ptr<Student<RollT,CourseCodeT>> > &arr,
                          function<bool(const shared_ptr<Student<RollT,CourseCodeT>>&,
                                         const shared_ptr<Student<RollT,CourseCodeT>>&)> cmp)
{
    size_t n = arr.size();
    if (n <= 1) return;
    vector< shared_ptr<Student<RollT,CourseCodeT>> > tmp = arr;
    size_t mid = n/2;
    chrono::duration<double> t1(0), t2(0);
    auto sortRange = [&](size_t L, size_t R, chrono::duration<double>& measured, int tid){
        auto start = chrono::steady_clock::now();
        sort(tmp.begin()+L, tmp.begin()+R, cmp);
        auto end = chrono::steady_clock::now();
        measured = end - start;
        lock_guard<mutex> lk(cout_mtx);
        cout << "Thread " << tid << " sorted range [" << L << "," << R << ") in "
             << fixed << setprecision(6) << measured.count() << " seconds\n";
    };
    thread th1(sortRange, 0, mid, ref(t1), 1);
    thread th2(sortRange, mid, n, ref(t2), 2);
    th1.join();
    th2.join();
    // merge
    vector< shared_ptr<Student<RollT,CourseCodeT>> > merged;
    merged.reserve(n);
    size_t i=0,j=mid;
    while (i<mid && j<n) {
        if (cmp(tmp[i], tmp[j])) merged.push_back(tmp[i++]);
        else merged.push_back(tmp[j++]);
    }
    while (i<mid) merged.push_back(tmp[i++]);
    while (j<n) merged.push_back(tmp[j++]);
    arr = move(merged);
}

// -------------------- Menu-driven application --------------------
void pressEnterToContinue() {
    cout << "\nPress ENTER to continue..." << flush;
    string dummy;
    getline(cin, dummy);
}


// We'll maintain two separate datasets:
//  - IIIT-style: Roll=string, CourseCode=string
//  - IIT-style:  Roll=int,    CourseCode=int (we will map some string codes to integers for demo)
using RollIIIT = string; using CodeIIIT = string;
using RollIIT  = int;    using CodeIIT  = int;

struct AppState {
    vector< shared_ptr<Student<RollIIIT,CodeIIIT>> > iiit_insertion;
    vector< shared_ptr<Student<RollIIT,CodeIIT>> > iit_insertion;
    // sorted copies
    vector< shared_ptr<Student<RollIIIT,CodeIIIT>> > iiit_sorted;
    vector< shared_ptr<Student<RollIIT,CodeIIT>> > iit_sorted;
    // indexes
    unordered_map<CodeIIIT, multiset<CourseIndexEntry<RollIIIT,CodeIIIT>, GradeDescComp<RollIIIT,CodeIIIT>>> iiit_index;
    unordered_map<CodeIIT,  multiset<CourseIndexEntry<RollIIT,CodeIIT>,  GradeDescComp<RollIIT,CodeIIT>>>  iit_index;
} state;

void generateSmallDemoData() {
    state.iiit_insertion.clear(); state.iit_insertion.clear();
    srand((unsigned)time(nullptr));
    // IIIT (strings)
    for (int i=0;i<30;i++){
        string name = randName();
        string roll = randRollString();
        string branch = branches[rand()%branches.size()];
        int sy = 2017 + (rand()%8);
        auto s = make_shared<Student<RollIIIT,CodeIIIT>>(name, roll, branch, sy);
        for (auto &c: pickCurrentCourses()) s->addCurrentCourse(c);
        for (auto &p: pickPreviousCourses()) s->addPreviousCourse(p.first, p.second);
        state.iiit_insertion.push_back(s);
    }
    // IIT (ints) - map some sample int course codes: e.g., map "OOPD"->101, "DSA"->102, etc.
    unordered_map<string,int> codeMap = {{"OOPD",101},{"DSA",102},{"DBMS",103},{"OS",104},{"CN",105},{"AI",106},{"ML",107}};
    for (int i=0;i<20;i++){
        string name = randName();
        int roll = randRollInt(i);
        string branch = branches[rand()%branches.size()];
        int sy = 2016 + (rand()%10);
        auto s = make_shared<Student<RollIIT,CodeIIT>>(name, roll, branch, sy);
        // current
        vector<string> cur = pickCurrentCourses();
        for (auto &c: cur) {
            int code = codeMap.count(c)?codeMap[c]:(100 + (rand()%50));
            s->addCurrentCourse(code);
        }
        // previous
        for (auto &p: pickPreviousCourses()) {
            int code = codeMap.count(p.first)?codeMap[p.first]:(100 + (rand()%50));
            s->addPreviousCourse(code, p.second);
        }
        state.iit_insertion.push_back(s);
    }
    cout << "Generated sample IIIT (" << state.iiit_insertion.size() << ") and IIT (" << state.iit_insertion.size() << ") demo records.\n";
}

void loadCSV_IIIT(const string &filename) {
    ifstream fin(filename);
    if (!fin.is_open()) { cout << "Cannot open " << filename << "\n"; return; }
    string line;
    // read header
    if (!getline(fin, line)) { cout << "Empty file\n"; return; }
    state.iiit_insertion.clear();
    int count=0;
    while (getline(fin, line)) {
        if (trim(line).empty()) continue;
        try {
            auto s = parseStudentCSVLine<RollIIIT,CodeIIIT>(line);
            state.iiit_insertion.push_back(s);
            ++count;
        } catch (exception &e) {
            cerr << "Skipping line due to parse error: " << e.what() << "\n";
        }
    }
    cout << "Loaded " << count << " IIIT records from " << filename << "\n";
}

template<typename RollT, typename CourseCodeT>
void buildCourseIndexGeneric(const vector< shared_ptr<Student<RollT,CourseCodeT>> > &vec,
                             unordered_map<CourseCodeT, multiset<CourseIndexEntry<RollT,CourseCodeT>, GradeDescComp<RollT,CourseCodeT>>> &indexOut)
{
    indexOut.clear();
    for (auto &sp : vec) {
        for (const auto &rec : sp->previousCourses()) {
            CourseIndexEntry<RollT,CourseCodeT> e{sp, rec.grade};
            indexOut[rec.code].insert(e);
        }
    }
}

void buildIIITIndex() {
    buildCourseIndexGeneric<RollIIIT,CodeIIIT>(state.iiit_insertion, state.iiit_index);
    cout << "Built IIIT course index with " << state.iiit_index.size() << " course keys.\n";
}
void buildIITIndex() {
    buildCourseIndexGeneric<RollIIT,CodeIIT>(state.iit_insertion, state.iit_index);
    cout << "Built IIT course index with " << state.iit_index.size() << " course keys.\n";
}

void showInsertionOrder_IIIT() {
    cout << "IIIT students in insertion order:\n";
    for (auto it = state.iiit_insertion.begin(); it != state.iiit_insertion.end(); ++it) {
        (*it)->printBrief(cout); cout << "\n";
    }
}
void showInsertionOrder_IIT() {
    cout << "IIT students in insertion order:\n";
    for (auto it = state.iit_insertion.begin(); it != state.iit_insertion.end(); ++it) {
        (*it)->printBrief(cout); cout << "\n";
    }
}

void sortIIITByName() {
    state.iiit_sorted = state.iiit_insertion;
    auto cmpByName = [](const shared_ptr<Student<RollIIIT,CodeIIIT>> &a,
                        const shared_ptr<Student<RollIIIT,CodeIIIT>> &b) {
        return a->name() < b->name();
    };
    parallelSortStudents<RollIIIT,CodeIIIT>(state.iiit_sorted, cmpByName);
    cout << "IIIT sorted sequence ready (by name).\n";
}
void sortIITByRoll() {
    state.iit_sorted = state.iit_insertion;
    auto cmpByRoll = [](const shared_ptr<Student<RollIIT,CodeIIT>> &a,
                        const shared_ptr<Student<RollIIT,CodeIIT>> &b) {
        return a->roll() < b->roll();
    };
    parallelSortStudents<RollIIT,CodeIIT>(state.iit_sorted, cmpByRoll);
    cout << "IIT sorted sequence ready (by roll).\n";
}

void showSorted_IIIT() {
    if (state.iiit_sorted.empty()) { cout << "No sorted IIIT data; run sort first.\n"; return; }
    cout << "IIIT sorted (const_iterator):\n";
    for (auto it = state.iiit_sorted.cbegin(); it != state.iiit_sorted.cend(); ++it) {
        (*it)->printBrief(cout); cout << "\n";
    }
    cout << "\nReverse order (reverse_iterator):\n";
    for (auto it = state.iiit_sorted.rbegin(); it != state.iiit_sorted.rend(); ++it) {
        (*it)->printBrief(cout); cout << "\n";
    }
}
void showSorted_IIT() {
    if (state.iit_sorted.empty()) { cout << "No sorted IIT data; run sort first.\n"; return; }
    cout << "IIT sorted (const_iterator):\n";
    for (auto it = state.iit_sorted.cbegin(); it != state.iit_sorted.cend(); ++it) {
        (*it)->printBrief(cout); cout << "\n";
    }
}

// query fast: for IIIT (string course codes)
void queryIIITCourseThreshold() {
    if (state.iiit_index.empty()) { cout << "Index empty: build (option 6) first.\n"; return; }
    
    cout << "Enter course code (e.g., DSA): ";
    // FIX: Must be string for IIIT, not int
    string code; 
    
    // Standard input for string is safer than robustInput logic for simple text
    if (!(cin >> code)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return;
    }
    // Clear the newline left in buffer
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Enter grade threshold (e.g., 9.0): ";
    double thr; 
    robustInput(thr); // Use the helper we added earlier for the number

    auto it = state.iiit_index.find(code);
    if (it == state.iiit_index.end()) { cout << "No records for course " << code << "\n"; return; }
    
    cout << "Students with grade >= " << thr << " in " << code << ":\n";
    for (const auto &entry : it->second) {
        if (entry.grade < thr) break;
        entry.student->printBrief(cout); cout << " grade: " << entry.grade << "\n";
    }
}

// query for IIT (integer course codes)
void queryIITCourseThreshold() {
    if (state.iit_index.empty()) { cout << "Index empty: build (option 6) first.\n"; return; }
    
    cout << "Enter course code (integer, e.g., 101): ";
    // FIX: Must be int for IIT
    int code; 
    robustInput(code); // Use helper for int

    cout << "Enter grade threshold (e.g., 9.0): ";
    double thr; 
    robustInput(thr); // Use helper for double

    auto it = state.iit_index.find(code);
    if (it == state.iit_index.end()) { cout << "No records for course " << code << "\n"; return; }
    
    cout << "Students with grade >= " << thr << " in " << code << ":\n";
    for (const auto &entry : it->second) {
        if (entry.grade < thr) break;
        entry.student->printBrief(cout); cout << " grade: " << entry.grade << "\n";
    }
}

void saveSortedIIITCSV(const string &filename) {
    if (state.iiit_sorted.empty()) { cout << "No sorted IIIT data; run sort first.\n"; return; }
    ofstream fo(filename);
    if (!fo.is_open()) { cout << "Cannot open " << filename << " for writing\n"; return; }
    fo << "name,roll,branch,start_year,current_courses,previous_courses\n";
    for (auto &s : state.iiit_sorted) fo << s->toCSVRow() << "\n";
    cout << "Saved sorted IIIT data to " << filename << "\n";
}

void menuLoop() {
    while (true) {
        cout << "\n=== ERP Menu ===\n"
             << "1) Generate small demo data (IIIT + IIT)\n"
             << "2) Load IIIT CSV file (students_3000.csv expected format)\n"
             << "3) Show insertion order (IIIT)\n"
             << "4) Show insertion order (IIT)\n"
             << "5) Sort (IIIT by name) [parallel 2 threads]\n"
             << "6) Build course index (IIIT & IIT)\n"
             << "7) Show sorted IIIT\n"
             << "8) Show sorted IIT\n"
             << "9) Query IIIT: students with grade >= threshold for a course (fast)\n"
             << "10) Query IIT: students with grade >= threshold for a course (fast)\n"
             << "11) Save sorted IIIT to CSV\n"
             << "0) Exit\n"
             << "Choose option: ";
        int opt = -1;
        // string line;
        
        // Replace the getline/stoi logic with simple robustInput
        // robustInput handles the validation and the buffer clearing.
        if (!(cin >> opt)) {
            if (cin.eof()) return; // Handle CTRL+D/Exit
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input.\n";
            continue;
        }
        // Clear the newline left by cin >> opt
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        switch (opt) {
            case 1:
                generateSmallDemoData();
                break;
            case 2:
                loadCSV_IIIT("students_3000.csv");
                break;
            case 3:
                showInsertionOrder_IIIT();
                break;
            case 4:
                showInsertionOrder_IIT();
                break;
            case 5:
                sortIIITByName();
                sortIITByRoll();
                break;
            case 6:
                buildIIITIndex();
                buildIITIndex();
                break;
            case 7:
                showSorted_IIIT();
                break;
            case 8:
                showSorted_IIT();
                break;
            case 9:
                queryIIITCourseThreshold();
                break;
            case 10:
                queryIITCourseThreshold();
                break;
            case 11:
                saveSortedIIITCSV("iiit_sorted.csv");
                break;
            case 0:
                cout << "Exiting.\n";
                return;
            default:
                cout << "Unknown option\n";
        }
        pressEnterToContinue();
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    cout << "ERP Menu-driven demo (templated Student class). Built for CLI interaction.\n";
    menuLoop();
    return 0;
}
