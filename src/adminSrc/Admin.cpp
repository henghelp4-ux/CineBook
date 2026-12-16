#include "Admin.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cctype>
using namespace std;

static void clearBadInput() {
    cin.clear();
    cin.ignore(100, '\n');
}

static bool isValidAdminEmail(const string &email) {
    size_t atPos = email.find('@');
    if (atPos == string::npos || atPos == 0) return false;

    size_t dotPos = email.find('.', atPos + 1);
    if (dotPos == string::npos || dotPos == atPos + 1 || dotPos == email.size() - 1) return false;

    return email.find(' ') == string::npos && email.find(',') == string::npos;
}

Admin::Admin(string file) {
    fileName = file;
    currentUsername = "";
    currentEmail = "";
    loggedIn = false;
    loadAdmins();
}

void Admin::loadAdmins() {
    ifstream file(fileName);
    if (file.is_open()) {
        string line;
        getline(file, line); // skip header row

        while (getline(file, line)) {
            if (line.empty()) continue;
            if (line.back() == '\r') line.pop_back();

            // .back() is a built-in std::string (and std::vector) function that returns the last element — for a string, that's the last character.
            //If the last character of line is a hidden Windows carriage return ('\r'), pop_back() 
            //deletes it so "admin123\r" becomes clean "admin123"
            
            stringstream ss(line);
            string u, em, p;
            getline(ss, u, ',');
            getline(ss, em, ',');
            getline(ss, p);
            if (!u.empty() && !em.empty() && !p.empty()) {
                admins.push_back({u, em, p});
            }
        }
        file.close();
    }

    // Create default admin if admins.csv is missing or empty
    if (admins.empty()) {
        admins.push_back({"admin", "admin@cinebook.com", "admin123"});
        saveAdmins();
    }
}

void Admin::saveAdmins() {
    ofstream outfile(fileName);
    if (!outfile.is_open()) {
        cout << "Error: could not save admin data to " << fileName << " (make sure the data/ folder exists)." << endl;
        return;
    }

    outfile << "Username,Email,Password\n";
    for (const AdminAccount &acc : admins) {
        outfile << acc.username << "," << acc.email << "," << acc.password << "\n";
    }

    outfile.close();
}

bool Admin::login(string email, string password) {
    for (const AdminAccount &acc : admins) {
        if (acc.email == email && acc.password == password) {
            loggedIn = true;
            currentUsername = acc.username;
            currentEmail = acc.email;
            cout << "Admin login successful! Welcome, " << currentUsername << " (" << currentEmail << ")." << endl;
            return true;
        }
    }

    cout << "Invalid admin email or password!" << endl;
    return false;
}

void Admin::logout() {
    if (loggedIn) {
        loggedIn = false;
        currentUsername = "";
        currentEmail = "";
        cout << "Admin logged out." << endl;
    }
}

bool Admin::isLoggedIn() {
    return loggedIn;
}

string Admin::getCurrentUsername() {
    return currentUsername;
}

string Admin::getCurrentEmail() {
    return currentEmail;
}

bool Admin::addAdmin(bool autoLogin) {
    string username, email, password;

    cout << "Admin Username: ";
    cin >> username;
    cout << "Admin Email: ";
    cin >> email;
    cout << "Admin Password: ";
    cin >> password;

    if (username.find(',') != string::npos || password.find(',') != string::npos) {
        cout << "Failed: commas (,) are not allowed." << endl;
        return false;
    }

    if (!isValidAdminEmail(email)) {
        cout << "Invalid email format! Example: admin@cinebook.com" << endl;
        return false;
    }

    for (const AdminAccount &acc : admins) {
        if (acc.email == email) {
            cout << "That admin email is already registered!" << endl;
            return false;
        }
    }

    admins.push_back({username, email, password});
    saveAdmins();
    cout << "Admin account saved to " << fileName << "!" << endl;

    if (autoLogin) {
        loggedIn = true;
        currentUsername = username;
        currentEmail = email;
    }
    return true;
}

bool Admin::addAdminAccount(string username, string email, string password, string &errorMsg) {
    if (username.empty() || email.empty() || password.empty()) {
        errorMsg = "All fields are required.";
        return false;
    }
    if (username.find(',') != string::npos || password.find(',') != string::npos) {
        errorMsg = "Commas (,) are not allowed.";
        return false;
    }
    if (!isValidAdminEmail(email)) {
        errorMsg = "Invalid email format (e.g. admin@cinebook.com).";
        return false;
    }
    for (const AdminAccount &acc : admins) {
        if (acc.email == email) {
            errorMsg = "That admin email is already registered.";
            return false;
        }
    }
    admins.push_back({username, email, password});
    saveAdmins();
    return true;
}

void Admin::addMovie(MovieList &movies) {
    string title, showTime;
    double price;
    int duration;

    cin.ignore(1000, '\n');
    cout << "Movie Title: ";
    getline(cin, title);
    if (title.empty()) {
        cout << "Title cannot be empty!" << endl;
        return;
    }

    cout << "Ticket Price ($): ";
    while (!(cin >> price) || price < 0) {
        clearBadInput();
        cout << "Please enter a valid price (0 or higher): ";
    }

    cin.ignore(1000, '\n');
    cout << "Movie Hour / ShowTime (e.g. 7:00 PM): ";
    getline(cin, showTime);
    if (showTime.empty() || showTime.find(',') != string::npos) {
        cout << "Invalid hour! Cannot be empty or contain commas." << endl;
        return;
    }

    cout << "Duration (mins): ";
    while (!(cin >> duration) || duration <= 0) {
        clearBadInput();
        cout << "Please enter a positive number of minutes: ";
    }

    movies.addMovie(title, price, duration, showTime);
    cout << "Movie added and saved!" << endl;
}

void Admin::editMovie(MovieList &movies) {
    if (movies.isEmpty()) {
        cout << "\nNo movies available to edit." << endl;
        return;
    }

    movies.showMovies();

    int movieNum;
    cout << "Enter movie number to edit: ";
    if (!(cin >> movieNum)) {
        clearBadInput();
        cout << "Invalid movie number!" << endl;
        return;
    }

    MovieNode* selected = movies.getMovie(movieNum);
    if (selected == nullptr) {
        cout << "Movie not found!" << endl;
        return;
    }

    string newTitle, newShowTime;
    double newPrice;
    int newDuration;

    cin.ignore(1000, '\n');
    cout << "New Title (current: " << selected->title << "): ";
    getline(cin, newTitle);
    if (newTitle.empty()) {
        newTitle = selected->title;
    }

    cout << "New Ticket Price (current: $" << selected->price << "): ";
    while (!(cin >> newPrice) || newPrice < 0) {
        clearBadInput();
        cout << "Please enter a valid price (0 or higher): ";
    }

    cin.ignore(1000, '\n');
    cout << "New Hour / ShowTime (current: " << selected->showTime << "): ";
    getline(cin, newShowTime);
    if (newShowTime.empty()) {
        newShowTime = selected->showTime;
    } else if (newShowTime.find(',') != string::npos) {
        cout << "Invalid hour! Commas are not allowed." << endl;
        return;
    }

    cout << "New Duration in mins (current: " << selected->duration << "): ";
    while (!(cin >> newDuration) || newDuration <= 0) {
        clearBadInput();
        cout << "Please enter a positive number of minutes: ";
    }

    if (movies.editMovie(movieNum, newTitle, newPrice, newDuration, newShowTime)) {
        cout << "Movie updated!" << endl;
    } else {
        cout << "Failed to update movie." << endl;
    }
}

void Admin::deleteMovie(MovieList &movies) {
    if (movies.isEmpty()) {
        cout << "\nNo movies available to delete." << endl;
        return;
    }

    movies.showMovies();

    int movieNum;
    cout << "Enter movie number to delete: ";
    if (!(cin >> movieNum)) {
        clearBadInput();
        cout << "Invalid movie number!" << endl;
        return;
    }

    MovieNode* selected = movies.getMovie(movieNum);
    if (selected == nullptr) {
        cout << "Movie not found!" << endl;
        return;
    }

    char confirm;
    cout << "Delete \"" << selected->title << "\"? (Y/N): " ;cin >> confirm;

    if (toupper(confirm) != 'Y') {
        cout << "Delete cancelled." << endl;
        return;
    }

    if (movies.deleteMovie(movieNum)) {
        cout << "Movie deleted!" << endl;
    } else {
        cout << "Could not delete movie." << endl;
    }
}

void Admin::showSeatSummary(Auditorium &room) {
    room.showSeats();

    int booked = room.countBookedSeats();
    int total = 50;
    int available = total - booked;

    cout << "\nBooked    : " << booked << " / " << total << endl;
    cout << "Available : " << available << " / " << total << endl;
}

void Admin::resetAuditorium(Auditorium &room, SeatStack &undo) {
    char confirm;
    cout << "Reset all seats to available? (Y/N): "; cin >> confirm;

    if (toupper(confirm) != 'Y') {
        cout << "Reset cancelled." << endl;
        return;
    }

    room.resetSeats();
    undo.clear();
    cout << "All seats are now available." << endl;
}

void Admin::viewAllUsers(UserAccount &user) {
    cout << "\n_____ Registered Users _____" << endl;

    if (user.head == nullptr) {
        cout << "No registered users yet." << endl;
        cout << "____________________________" << endl;
        return;
    }

    UserNode* temp = user.head;
    int count = 0;

    while (temp != nullptr) {
        count++;
        cout << count << ". " << temp->fullName
             << " (@" << temp->username << ") | "
             << temp->email << " | "
             << temp->phone << " | Age: " << temp->age << endl;
        temp = temp->next;
    }

    cout << "Total users: " << count << endl;
    cout << "____________________________" << endl;
}
