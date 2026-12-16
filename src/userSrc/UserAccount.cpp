#include "UserAccount.h"
#include <iostream>
#include <fstream>
#include <sstream>
using namespace std;

static bool isValidEmail(const string& email) {
    size_t atPos = email.find('@');
    if (atPos == string::npos || atPos == 0) {
        return false;
    }
    size_t dotPos = email.find('.', atPos + 1);
    if (dotPos == string::npos || dotPos == atPos + 1 || dotPos == email.size() - 1) {
        return false;
    }
    return email.find(' ') == string::npos && email.find(',') == string::npos;
}

UserNode::UserNode(string u, string p, string f, string em, string ph, int a) {
    username = u;
    password = p;
    fullName = f;
    email = em;
    phone = ph;
    age = a;
    bookingHistory = "";
    next = nullptr;
}

UserAccount::UserAccount(string file) {
    fileName = file;
    head = nullptr;
    current = nullptr;
    loadUsers();
}

UserAccount::~UserAccount() {
    UserNode* temp = head;
    while (temp != nullptr) {
        UserNode* nextUser = temp->next;
        delete temp;
        temp = nextUser;
    }
}

void UserAccount::loadUsers() {
    ifstream file(fileName);
    if (!file.is_open()) {
        saveUsers(); // create empty users.csv with header row
        return;
    }

    string line;
    getline(file, line); // skip header row

    UserNode* tail = nullptr;
    while (getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        stringstream ss(line); //we want to get element line by line.
        string u, p, f, em, ph, ageStr, history;

        getline(ss, u, ',');
        getline(ss, p, ',');
        getline(ss, f, ',');
        getline(ss, em, ',');
        getline(ss, ph, ',');
        getline(ss, ageStr, ',');
        getline(ss, history);

        if (u.empty() || ageStr.empty()) {
            continue;
        }

        int parsedAge = 0;
        try {
            parsedAge = stoi(ageStr); //convert to string to number.
        } catch (...) {
            continue;
        }

        UserNode* loadedUser = new UserNode(u, p, f, em, ph, parsedAge);
        loadedUser->bookingHistory = history;

        if (head == nullptr) {
            head = loadedUser;
            tail = loadedUser;
        } else {
            tail->next = loadedUser;
            tail = loadedUser;
        }
    }

    file.close();
}

void UserAccount::saveUsers() {
    ofstream outfile(fileName);
    if (!outfile.is_open()) {
        cout << "Error: could not save user data to " << fileName << " (make sure the data/ folder exists)." << endl;
        return;
    }

    outfile << "Username,Password,FullName,Email,Phone,Age,BookingHistory\n";

    UserNode* temp = head;
    while (temp!= nullptr) {
        outfile<<temp->username << ","
                <<temp->password << ","
                <<temp->fullName << ","
                <<temp->email << ","
                <<temp->phone << ","
                <<temp->age << ","
                <<temp->bookingHistory << "\n";
        temp = temp->next;
    }

    outfile.close();
}

bool UserAccount::registerUser(string u, string p, string f, string em, string ph, int a) {
    try {
        if (a >= 18) {
            cout << "Age verified! You can register.\n";
        } else {
            throw(a);
        }
    } catch (int age) {
        cout<<"Access denied - You must be at least 18 years old.\n";
        cout<<"Your age is "<<age<< endl;
        return false;
    }

    if (f.empty() || u.empty() || p.empty() || ph.empty()) {
        cout << "Registration failed: fields cannot be empty." << endl;
        return false;
    }

    if (f.find(',') != string::npos || u.find(',') != string::npos ||
        p.find(',') != string::npos || ph.find(',') != string::npos) {
        cout << "Registration failed: commas (,) are not allowed." << endl;
        return false;
    //   • f.find(','): Searches inside f (Full Name) for a comma ','.
    //   • string::npos: Means "not found".
    //   • != string::npos: Means "IS found" (it is NOT "not found" → a comma exists in the text!).
    }

    if (!isValidEmail(em)) {
        cout << "Invalid email format! Example: name@example.com" << endl;
        return false;
    }

    UserNode* temp = head;
    while (temp != nullptr) {
        if (temp->email == em) {
            cout << "Email is already registered! Please login or use another email." << endl;
            return false;
        }
        temp = temp->next;
    }

    UserNode* newUser = new UserNode(u, p, f, em, ph, a);

    if (head == nullptr) {
        head = newUser;
    } else {
        temp = head;
        while (temp->next != nullptr) {
            temp = temp->next;
        }
        temp->next = newUser;
    }

    current = newUser;
    saveUsers();
    cout << "Account created & saved! Welcome, " << current->fullName << "!" << endl;
    return true;
}

bool UserAccount::login(string em, string p) {
    UserNode* temp = head;
    while (temp != nullptr) {
        if (temp->email == em && temp->password == p) {
            current = temp;
            cout << "Login successful! Welcome back, " << current->fullName << "!" << endl;
            return true;
        }
        temp = temp->next;
    }
    cout << "Invalid email or password!" << endl;
    return false;
}

void UserAccount::logout() {
    if (current == nullptr) {
        cout << "You are not logged in." << endl;
        return;
    }
    cout << "Goodbye, " << current->fullName << "! Logged out." << endl;
    current = nullptr;
}

void UserAccount::showProfile() {
    if (current == nullptr) {
        cout << "No user logged in." << endl;
        return;
    }

    cout << endl;
    cout << "_____ USER PROFILE _____" << endl;
    cout << "Full Name : " << current->fullName << endl;
    cout << "Username  : " << current->username << endl;
    cout << "Email     : " << current->email << endl;
    cout << "Age       : " << current->age << endl;
    cout << "Phone     : " << current->phone << endl;
    cout << "_____ Booking History _____" << endl;
    if (current->bookingHistory.empty()) {
        cout << "No tickets booked yet." << endl;
    } else {
        size_t start = 0, pos;
        while ((pos = current->bookingHistory.find(" // ", start)) != string::npos) {
            cout << "- " << current->bookingHistory.substr(start, pos - start) << endl;
            start = pos + 4;
        }
        cout << "- " << current->bookingHistory.substr(start) << endl;
    }
    cout << "___________________________" << endl;

//  Ex: "Movie A // Movie B // Movie C"
//   1. Before loop: start = 0
//   2. Loop 1:
//       • find(" // ", 0) finds the first " // " at pos = 7.
//       • substr(0, 7 - 0) cuts 7 chars from index 0 → prints - Movie A.
//       • start = 7 + 4 = 11 (+4 skips over the 4 characters " // " to land on Movie B).
//   3. Loop 2:
//       • find(" // ", 11) finds the next " // " at pos = 18.
//       • substr(11, 18 - 11) cuts 7 chars from index 11 → prints - Movie B.
//       • start = 18 + 4 = 22 (+4 skips " // " to land on Movie C).
//   4. Loop 3:
//       • find(" // ", 22) finds no more " // " → returns string::npos → loop ends!
//   5. Line after the loop:
//       • substr(22) grabs everything from index 22 to the end → prints - Movie C.

}

void UserAccount::addHistory(string record) {
    if (current != nullptr) {
        if (!current->bookingHistory.empty()) {
            current->bookingHistory += " // ";
        }
        current->bookingHistory += record;
        saveUsers();
    }
}

void UserAccount::setHistory(string history) {
    if (current != nullptr) {
        current->bookingHistory = history;
        saveUsers();
    }
}

bool UserAccount::isLoggedIn(){
    return current != nullptr;
}
