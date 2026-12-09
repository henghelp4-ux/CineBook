#include <iostream>
#include <string>
#include <iomanip>
#include <cctype>

#include "BookingCSV.h"
#include "Movie.h"
#include "Auditorium.h"
#include "SeatStack.h"
#include "Ticket.h"
#include "UserAccount.h"
#include "Admin.h"
#include "BookingReport.h"

using namespace std;

// ==========================================
// 1. INPUT HELPER
// ==========================================

void clearInput() {
    cin.clear();
    cin.ignore(1000, '\n');
}

// ==========================================
// 2. USER ACCOUNT SECTION
// ==========================================

bool promptUserRegister(UserAccount &user) {
    string name, email, phone, username, password;
    int age;

    cin.ignore(1000, '\n');
    cout << "Full Name: ";
    getline(cin, name);

    cout << "Age: ";
    while (!(cin >> age)) {
        clearInput();
        cout << "Please enter a valid number for age: ";
    }

    cout << "Email: ";
    cin >> email;
    cout << "Phone: ";
    cin >> phone;
    cout << "Username: ";
    cin >> username;
    cout << "Password: ";
    cin >> password;

    return user.registerUser(username, password, name, email, phone, age);
}

bool promptUserLogin(UserAccount &user) {
    string email, password;
    cout << "Email: ";
    cin >> email;
    cout << "Password: ";
    cin >> password;

    return user.login(email, password);
}

void userAccountMenu(UserAccount &user) {
    int opt = 0;

    while (opt != 5) {
        cout << "\n_____ USER ACCOUNT _____" << endl;
        if (user.isLoggedIn()) {
            cout << "Signed in as: " << user.current->fullName << " (" << user.current->email << ")" << endl;
        }

        cout << "1. Register" << endl;
        cout << "2. Login" << endl;
        cout << "3. View Profile & Booking History" << endl;
        cout << "4. Logout" << endl;
        cout << "5. Back to Main Menu" << endl;
        cout << "Choose an option: ";

        if (!(cin >> opt)) {
            clearInput();
            cout << "Invalid choice. Enter 1-5." << endl;
            continue;
        }

        if (opt == 1) {
            if (user.isLoggedIn()) {
                cout << "Already signed in. Logout first to register." << endl;
            } else {
                promptUserRegister(user);
            }
        } else if (opt == 2) {
            if (user.isLoggedIn()) {
                cout << "Already signed in. Logout first to switch accounts." << endl;
            } else {
                promptUserLogin(user);
            }
        } else if (opt == 3) {
            user.showProfile();
        } else if (opt == 4) {
            user.logout();
        } else if (opt == 5) {
            cout << "Back to main menu..." << endl;
        } else {
            cout << "Invalid choice. Enter 1-5." << endl;
        }
    }
}

// ==========================================
// 3. USER BOOKING & PAYMENT SECTION
// ==========================================

void releaseTempSeats(Auditorium &room, SeatStack &undo) {
    int r, c;
    while (!undo.isEmpty()) {
        if (undo.pop(r, c)) {
            room.cancelSeat(r, c);
        }
    }
}

void bookMovieAndPay(MovieList &movies, Auditorium &room, SeatStack &undo, Ticket &ticket, UserAccount &user, BookingCSV &csv) {
    if (movies.isEmpty()) {
        cout << "\nNo movies available yet. Please ask an admin to add movies first." << endl;
        return;
    }

    // Step 1: User chooses a movie
    movies.showMovies();

    int movieNum;
    cout << "\nChoose a movie number (0 to cancel): ";
    if (!(cin >> movieNum)) {
        clearInput();
        cout << "Invalid movie number!" << endl;
        return;
    }
    if (movieNum == 0) {
        cout << "Booking cancelled." << endl;
        return;
    }

    MovieNode* selected = movies.getMovie(movieNum);
    if (selected == nullptr) {
        cout << "Movie not found!" << endl;
        return;
    }

    // Step 2: User picks seat(s) for the chosen movie
    char moreSeats = 'Y';
    while (toupper(moreSeats) == 'Y') {
        room.showSeats();

        char rowChar;
        int col;
        cout << "Enter Row (A-E): ";
        cin >> rowChar;
        cout << "Enter Column (1-10): ";
        if (!(cin >> col)) {
            clearInput();
            cout << "Invalid column!" << endl;
            continue;
        }

        int row = toupper(rowChar) - 'A';
        if (room.bookSeat(row, col - 1)) {
            undo.push(row, col - 1);
        }

        cout << "Add another seat? (Y/N): ";
        cin >> moreSeats;
    }

    if (undo.isEmpty()) {
        cout << "No seats selected. Booking cancelled." << endl;
        return;
    }

    // Step 3: Make sure user is logged in before payment
    if (!user.isLoggedIn()) {
        cout << "\nPlease login or register (18+) to complete payment." << endl;
        cout << "1. Login" << endl;
        cout << "2. Register" << endl;
        cout << "0. Cancel" << endl;
        cout << "Choose an option: ";

        int authOpt;
        if (!(cin >> authOpt)) {
            clearInput();
            releaseTempSeats(room, undo);
            cout << "Booking cancelled." << endl;
            return;
        }

        if (authOpt == 1) {
            if (!promptUserLogin(user)) {
                releaseTempSeats(room, undo);
                return;
            }
        } else if (authOpt == 2) {
            if (!promptUserRegister(user)) {
                releaseTempSeats(room, undo);
                return;
            }
        } else {
            releaseTempSeats(room, undo);
            cout << "Booking cancelled." << endl;
            return;
        }
    }

    // Step 4: Show payment summary and confirm
    int seatCount = undo.count();
    string seatList = undo.getFormattedSeats();
    double total = selected->price * seatCount;

    cout << "\n_____ PAYMENT SUMMARY _____" << endl;
    cout << "Customer : " << user.current->fullName << " (" << user.current->email << ")" << endl;
    cout << "Movie    : " << selected->title << endl;
    cout << "Hour     : " << selected->showTime << " (" << selected->duration << " mins)" << endl;
    cout << "Price    : $" << fixed << setprecision(2) << selected->price << " / ticket" << endl;
    cout << "Seats    : " << seatList << " (" << seatCount << " ticket(s))" << endl;
    cout << "Total    : $" << fixed << setprecision(2) << total << endl;
    cout << "___________________________" << endl;

    char confirm;
    cout << "Confirm payment? (Y/N): ";
    cin >> confirm;
    if (toupper(confirm) != 'Y') {
        releaseTempSeats(room, undo);
        cout << "Payment cancelled." << endl;
        return;
    }

    string bookID = csv.saveBooking(
        user.current->fullName,
        user.current->email,
        user.current->phone,
        user.current->age,
        selected->title,
        selected->showTime,
        seatList,
        total
    );

    if (bookID.empty()) {
        releaseTempSeats(room, undo);
        cout << "Could not save booking. Please try again." << endl;
        return;
    }

    ticket.printReceipt(bookID, user.current->fullName, selected->title, selected->price, selected->duration, selected->showTime, seatList, seatCount);
    cout << "Booking saved! ID: " << bookID << endl;

    string record = ticket.makeRecord(bookID, selected->title, selected->price, selected->showTime, seatList, seatCount);
    user.addHistory(record);
    undo.clear();
}

// ==========================================
// 4. ADMIN SECTION
// ==========================================

void adminMenu(Admin &admin, MovieList &movies, Auditorium &room, SeatStack &undo, UserAccount &user, BookingReport &report) {
    if (!admin.isLoggedIn()) {
        cout << "\n_____ ADMIN ACCESS _____" << endl;
        cout << "1. Admin Login (Email & Password)" << endl;
        cout << "2. Register New Admin" << endl;
        cout << "0. Back to Main Menu" << endl;
        cout << "Choose an option: ";

        int accessOpt;
        if (!(cin >> accessOpt)) {
            clearInput();
            cout << "Invalid choice." << endl;
            return;
        }

        if (accessOpt == 1) {
            string email, password;
            cout << "\n_____ Admin Login _____" << endl;
            cout << "Email: ";
            cin >> email;
            cout << "Password: ";
            cin >> password;

            if (!admin.login(email, password)) {
                return;
            }
        } else if (accessOpt == 2) {
            cout << "\n_____ Register Admin _____" << endl;
            if (!admin.addAdmin(true)) {
                return;
            }
        } else {
            return;
        }
    }

    int opt = 0;
    while (opt != 10) {
        cout << "\n_____ ADMIN PANEL (" << admin.getCurrentUsername() << " | " << admin.getCurrentEmail() << ") _____" << endl;
        cout << "--- Movies (Title, Price, Hour) ---" << endl;
        cout << "1. Show All Movies" << endl;
        cout << "2. Add a New Movie" << endl;
        cout << "3. Edit a Movie" << endl;
        cout << "4. Delete a Movie" << endl;
        cout << "--- Seats & Reports ---" << endl;
        cout << "5. View Seat Map & Reset Seats" << endl;
        cout << "6. View All Users" << endl;
        cout << "7. View All Bookings & Sales Summary" << endl;
        cout << "8. Search Booking by ID" << endl;
        cout << "--- Admin Account ---" << endl;
        cout << "9. Add New Admin" << endl;
        cout << "10. Logout & Back to Main Menu" << endl;
        cout << "Choose an option: ";

        if (!(cin >> opt)) {
            clearInput();
            cout << "Invalid choice. Enter 1-10." << endl;
            continue;
        }

        switch (opt) {
            case 1:
                movies.showMovies();
                break;
            case 2:
                admin.addMovie(movies);
                break;
            case 3:
                admin.editMovie(movies);
                break;
            case 4:
                admin.deleteMovie(movies);
                break;
            case 5:
                admin.showSeatSummary(room);
                admin.resetAuditorium(room, undo);
                break;
            case 6:
                admin.viewAllUsers(user);
                break;
            case 7:
                report.showAllBookings();
                report.showRevenueSummary();
                break;
            case 8: {
                string bookID;
                cout << "Enter Booking ID (e.g. ID1001): ";
                cin >> bookID;
                report.searchBookingByID(bookID);
                break;
            }
            case 9:
                admin.addAdmin();
                break;
            case 10:
                admin.logout();
                cout << "Back to main menu..." << endl;
                break;
            default:
                cout << "Invalid choice. Enter 1-10." << endl;
                break;
        }
    }
}

// ==========================================
// 5. MAIN MENU
// ==========================================

int main() {
    MovieList movies;
    Auditorium room;
    SeatStack undo;
    Ticket ticket;
    UserAccount user;
    BookingCSV csv;
    Admin admin;
    BookingReport report;

    int choice = 0;

    while (choice != 5) {
        cout << "\n_____ CINEBOOK MENU _____" << endl;
        if (user.isLoggedIn()) {
            cout << "User: " << user.current->fullName << endl;
        }
        cout << endl;
        cout << "1. User Account" << endl;
        cout << "2. Show All Movies" << endl;
        cout << "3. Book Movie & Payment" << endl;
        cout << "4. Admin Panel" << endl;
        cout << "5. Exit" << endl;
        cout << "\nChoose an option: ";

        if (!(cin >> choice)) {
            clearInput();
            cout << "Please enter a number from 1 to 5." << endl;
            continue;
        }

        switch (choice) {
            case 1:
                userAccountMenu(user);
                break;
            case 2:
                movies.showMovies();
                break;
            case 3:
                bookMovieAndPay(movies, room, undo, ticket, user, csv);
                break;
            case 4:
                adminMenu(admin, movies, room, undo, user, report);
                break;
            case 5:
                cout << "Goodbye!" << endl;
                break;
            default:
                cout << "Invalid choice. Try again." << endl;
                break;
        }
    }

    return 0;
}
