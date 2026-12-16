#ifndef ADMIN_H
#define ADMIN_H

#include <string>
#include <vector>
#include "Movie.h"
#include "Auditorium.h"
#include "SeatStack.h"
#include "UserAccount.h"
using namespace std;

class AdminAccount {
    public:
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

//   • Unknown size at compile time: We don't know how many admins will be in
//   data/admins.csv or registered later. Unlike a fixed array (AdminAccount admins[10]),
//   vector grows automatically whenever admins.push_back(...) is called.

    void loadAdmins();
    void saveAdmins();

public:
    Admin(string file = "data/admins.csv");
    //hidfslkdjfsadf
    // Admin authentication (uses Email + Password from data/admins.csv)
    bool login(string email, string password);
    void logout();
    bool isLoggedIn();
    string getCurrentUsername();
    string getCurrentEmail();

    // Admin account management
    bool addAdmin(bool autoLogin = false);
    bool addAdminAccount(string username, string email, string password, string &errorMsg);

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
