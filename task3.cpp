#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <sstream>
#include <cmath>    // std::isfinite
#include <cstdio>   // std::remove, std::rename

using namespace std;

// ---------------- Student Class ----------------
class Student {
public:
    int id;
    string name;
    float marks;

    Student(int i, const string& n, float m) : id(i), name(n), marks(m) {}

    char calculateGrade() const {
        if (marks >= 90) return 'A';
        if (marks >= 75) return 'B';
        if (marks >= 60) return 'C';
        if (marks >= 40) return 'D';
        return 'F';
    }

    void display() const {
        cout << "\nID: " << id
             << "\nName: " << name
             << "\nMarks: " << marks
             << "\nGrade: " << calculateGrade()
             << "\n----------------------\n";
    }
};

// ---------------- Student Management Class ----------------
class StudentManager {
private:
    vector<Student> students;
    const string filename = "students.txt";

    // Writes to a temp file first, then replaces the real file,
    // so a failed write can't destroy existing data.
    void saveToFile() const {
        const string tmpName = filename + ".tmp";

        {
            ofstream file(tmpName);
            if (!file)
                throw runtime_error("Unable to save student records!");

            for (const auto& s : students)
                file << s.id << "|" << s.name << "|" << s.marks << "\n";

            file.flush();
            if (!file)
                throw runtime_error("Error writing to file!");
        }

        std::remove(filename.c_str());
        if (std::rename(tmpName.c_str(), filename.c_str()) != 0)
            throw runtime_error("Unable to replace student records file!");
    }

    bool idExists(int id) const {
        for (const auto& s : students)
            if (s.id == id) return true;
        return false;
    }

    static void checkInput() {
        // Prevents infinite loops when input ends (Ctrl+D / Ctrl+Z / closed pipe)
        if (cin.eof())
            throw runtime_error("Input stream closed.");
    }

    static int readInteger(const string& message) {
        int value;

        while (true) {
            cout << message;

            if (cin >> value) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                return value;
            }

            checkInput();
            cout << "Invalid input! Enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    static float readMarks() {
        float marks;

        while (true) {
            cout << "Enter Marks (0-100): ";

            if (cin >> marks && std::isfinite(marks) &&
                marks >= 0 && marks <= 100) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                return marks;
            }

            checkInput();
            cout << "Invalid marks! Enter between 0 and 100.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    static string readName() {
        string name;

        while (true) {
            cout << "Enter Student Name: ";

            if (!getline(cin, name)) {
                checkInput();
                cin.clear();
            }
            else if (!name.empty() && name.find('|') == string::npos) {
                return name;
            }

            cout << "Invalid name! It must not be empty or contain '|'.\n";
        }
    }

public:
    // Load records from file
    void loadFromFile() {
        ifstream file(filename);
        if (!file) return;

        string line;

        while (getline(file, line)) {
            // Handle Windows line endings
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            stringstream ss(line);
            string idStr, name, marksStr;

            if (!getline(ss, idStr, '|') ||
                !getline(ss, name, '|') ||
                !getline(ss, marksStr))
                continue;

            try {
                size_t p1 = 0, p2 = 0;
                int id = stoi(idStr, &p1);
                float marks = stof(marksStr, &p2);

                if (p1 != idStr.size() ||
                    p2 != marksStr.size() ||
                    id <= 0 || name.empty() ||
                    !std::isfinite(marks) ||
                    !(marks >= 0 && marks <= 100) ||
                    idExists(id))
                    continue;

                students.emplace_back(id, name, marks);
            }
            catch (...) {
                continue;
            }
        }
    }

    // Add Student
    void addStudent() {
        int id = readInteger("Enter Student ID: ");

        if (id <= 0 || idExists(id)) {
            cout << "Invalid or duplicate ID!\n";
            return;
        }

        string name = readName();
        float marks = readMarks();

        students.emplace_back(id, name, marks);

        try {
            saveToFile();
        }
        catch (...) {
            students.pop_back();   // roll back so memory matches disk
            throw;
        }

        cout << "Student added successfully!\n";
    }

    // View Students
    void viewStudents() const {
        if (students.empty()) {
            cout << "No student records found!\n";
            return;
        }

        for (const auto& s : students)
            s.display();
    }

    // Search Student
    void searchStudent() const {
        int id = readInteger("Enter Student ID to search: ");

        for (const auto& s : students) {
            if (s.id == id) {
                s.display();
                return;
            }
        }

        cout << "Student not found!\n";
    }

    // Update Student
    void updateStudent() {
        int id = readInteger("Enter Student ID to update: ");

        for (auto& s : students) {
            if (s.id == id) {
                cout << "Enter new details:\n";

                string newName = readName();
                float newMarks = readMarks();

                Student backup = s;
                s.name = newName;
                s.marks = newMarks;

                try {
                    saveToFile();
                }
                catch (...) {
                    s = backup;    // roll back
                    throw;
                }

                cout << "Student updated successfully!\n";
                return;
            }
        }

        cout << "Student not found!\n";
    }

    // Delete Student
    void deleteStudent() {
        int id = readInteger("Enter Student ID to delete: ");

        auto it = find_if(students.begin(), students.end(),
            [id](const Student& s) { return s.id == id; });

        if (it == students.end()) {
            cout << "Student not found!\n";
            return;
        }

        size_t index = static_cast<size_t>(it - students.begin());
        Student removed = *it;
        students.erase(it);

        try {
            saveToFile();
        }
        catch (...) {
            students.insert(students.begin() + index, removed);  // roll back
            throw;
        }

        cout << "Student deleted successfully!\n";
    }

    // Sort Students by marks (highest first) - sorts a copy for display
    void sortStudents() const {
        if (students.empty()) {
            cout << "No student records found!\n";
            return;
        }

        vector<Student> sorted = students;
        stable_sort(sorted.begin(), sorted.end(),
            [](const Student& a, const Student& b) {
                return a.marks > b.marks;
            });

        cout << "Students sorted by marks!\n";
        for (const auto& s : sorted)
            s.display();
    }
};

// ---------------- Main Function ----------------
int main() {
    StudentManager manager;
    manager.loadFromFile();

    int choice = 0;   // initialized (was uninitialized before)

    do {
        cout << "\n================================\n";
        cout << "   STUDENT MANAGEMENT SYSTEM\n";
        cout << "================================\n";
        cout << "1. Add Student\n";
        cout << "2. View All Students\n";
        cout << "3. Search Student\n";
        cout << "4. Update Student\n";
        cout << "5. Delete Student\n";
        cout << "6. Sort Students by Marks\n";
        cout << "7. Exit\n";
        cout << "================================\n";

        cout << "Enter your choice: ";

        if (!(cin >> choice)) {
            if (cin.eof()) break;   // avoid infinite loop on end of input

            cout << "Invalid input! Enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            choice = 0;
            continue;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        try {
            switch (choice) {
                case 1: manager.addStudent();    break;
                case 2: manager.viewStudents();  break;
                case 3: manager.searchStudent(); break;
                case 4: manager.updateStudent(); break;
                case 5: manager.deleteStudent(); break;
                case 6: manager.sortStudents();  break;
                case 7: cout << "Thank you for using the system!\n"; break;
                default: cout << "Invalid choice! Try again.\n";
            }
        }
        catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
            if (cin.eof()) break;
        }

    } while (choice != 7);

    return 0;
}