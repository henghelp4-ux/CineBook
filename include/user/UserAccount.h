#ifndef USER_ACCOUNT_H
#define USER_ACCOUNT_H

#include <string>
using namespace std;

class UserNode {
public:

    string username;
    string password;
    string fullName;
    string email;
    int age;
    string phone;
    string bookingHistory;
    UserNode* next;

    UserNode(string u, string p, string f, string em ,string ph , int a);
};

class UserAccount {
private:
    string fileName;
    void loadUsers();
    void saveUsers();

public:
    UserNode* head;
    UserNode* current;

    UserAccount(string file = "data/users.csv");
    ~UserAccount();

    bool registerUser(string u, string p, string f, string em, string ph, int a);
    bool login(string em, string p);
    void logout();
    void showProfile();
    void addHistory(string record);
    void setHistory(string history);
    bool isLoggedIn();
};

#endif
