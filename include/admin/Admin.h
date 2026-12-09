#ifndef ADMIN_H
#define ADMIN_H

#include <string>
#include <vector>
#include "Movie.h"
#include "Auditorium.h"
#include "SeatStack.h"
#include "UserAccount.h"
using namespace std;

struct AdminAccount {
    string username;
    string email;
    string password;
};

class Admin {
private:
    string fileName;
    vector<AdminAccount> admins;
    string currentUsername;
    string currentEmail;
    bool loggedIn;

    void loadAdmins();
    void saveAdmins();

public:
    Admin(string file = "data/admins.csv");

    // Admin authentication (uses Email + Password from data/admins.csv)
    bool login(string email, string password);
    void logout();
    bool isLoggedIn();
    string getCurrentUsername();
    string getCurrentEmail();

    // Admin account management
    bool addAdmin(bool autoLogin = false);

    // Movie management (title, ticket price, hour, duration -> data/movies.csv)
    void addMovie(MovieList &movies);
    void editMovie(MovieList &movies);
    void deleteMovie(MovieList &movies);

    // Auditorium & User overview
    void showSeatSummary(Auditorium &room);
    void resetAuditorium(Auditorium &room, SeatStack &undo);
    void viewAllUsers(UserAccount &user);
};

#endif
