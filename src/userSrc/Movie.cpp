#include "Movie.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <filesystem>
using namespace std;

MovieNode::MovieNode(string t, double p, int d, string s) {
    title = t;
    price = p;
    duration = d;
    showTime = s;
    next = nullptr;
}

MovieList::MovieList(string file) {
    fileName = file;
    head = nullptr;
    loadMovies();
}

MovieList::~MovieList() {
    MovieNode* temp = head;
    while (temp != nullptr) {
        MovieNode* nextMovie = temp->next;
        delete temp;
        temp = nextMovie;
    }
}

void MovieList::loadMovies() {
    ifstream file(fileName);
    if (!file.is_open()) {
        saveMovies(); // create empty movies.csv with header row
        return;
    }

    string line;
    getline(file, line); // skip header row

    MovieNode* tail = nullptr;
    while (getline(file, line)) {
        if (line.empty()) continue;
        if (line.back() == '\r') line.pop_back();

        // Format: Title,Price,Duration,ShowTime (split from right so commas in titles work)
        size_t c3 = line.rfind(',');
        if (c3 == string::npos || c3 == 0) continue;

        size_t c2 = line.rfind(',', c3 - 1);
        if (c2 == string::npos || c2 == 0) continue;

        size_t c1 = line.rfind(',', c2 - 1);
        if (c1 == string::npos) continue;

        string title = line.substr(0, c1);
        string priceStr = line.substr(c1 + 1, c2 - c1 - 1);
        string durStr = line.substr(c2 + 1, c3 - c2 - 1);
        string showTime = line.substr(c3 + 1);

        if (title.empty() || showTime.empty()) continue;

        double price = 0.0;
        int duration = 0;
        try {
            price = stod(priceStr);
            duration = stoi(durStr);
        } catch (...) {
            continue;
        }

        MovieNode* loaded = new MovieNode(title, price, duration, showTime);
        if (head == nullptr) {
            head = loaded;
            tail = loaded;
        } else {
            tail->next = loaded;
            tail = loaded;
        }
    }

    file.close();
}

void MovieList::saveMovies() {
    filesystem::path p(fileName);
    if (p.has_parent_path()) {
        filesystem::create_directories(p.parent_path());
    }

    ofstream outfile(fileName);
    if (!outfile.is_open()) {
        cout << "Error: could not save movies to " << fileName << endl;
        return;
    }

    outfile << "Title,Price,Duration,ShowTime\n";

    MovieNode* temp = head;
    while (temp != nullptr) {
        outfile << temp->title << ","
                << fixed << setprecision(2) << temp->price << ","
                << temp->duration << ","
                << temp->showTime << "\n";
        temp = temp->next;
    }

    outfile.close();
}

void MovieList::addMovie(string title, double price, int duration, string showTime) {
    MovieNode* newMovie = new MovieNode(title, price, duration, showTime);

    if (head == nullptr) {
        head = newMovie;
    } else {
        MovieNode* temp = head;
        while (temp->next != nullptr) {
            temp = temp->next;
        }
        temp->next = newMovie;
    }

    saveMovies();
}

void MovieList::showMovies() {
    cout << "\n_____ Movies _____" << endl;

    if (head == nullptr) {
        cout << "No movies available." << endl;
        return;
    }

    MovieNode* temp = head;
    int count = 1;

    while (temp != nullptr) {
        cout << count << ". " << temp->title
             << " | Price: $" << fixed << setprecision(2) << temp->price
             << " | Hour: " << temp->showTime
             << " | Duration: " << temp->duration << " mins" << endl;
        temp = temp->next;
        count++;
    }
}

MovieNode* MovieList::getMovie(int movieNum) {
    MovieNode* temp = head;
    int count = 1;
    while (temp != nullptr) {
        if (count == movieNum) {
            return temp;
        }
        temp = temp->next;
        count++;
    }
    return nullptr;
}

bool MovieList::editMovie(int movieNum, string newTitle, double newPrice, int newDuration, string newShowTime) {
    MovieNode* target = getMovie(movieNum);
    if (target == nullptr) {
        return false;
    }

    target->title = newTitle;
    target->price = newPrice;
    target->duration = newDuration;
    target->showTime = newShowTime;
    saveMovies();
    return true;
}

bool MovieList::deleteMovie(int movieNum) {
    if (head == nullptr || movieNum < 1) {
        return false;
    }

    if (movieNum == 1) {
        MovieNode* toDelete = head;
        head = head->next;
        delete toDelete;
        saveMovies();
        return true;
    }

    MovieNode* prev = head;
    int count = 1;
    while (prev->next != nullptr && count < movieNum - 1) {
        prev = prev->next;
        count++;
    }

    if (prev->next == nullptr) {
        return false;
    }

    MovieNode* toDelete = prev->next;
    prev->next = toDelete->next;
    delete toDelete;
    saveMovies();
    return true;
}

bool MovieList::isEmpty() {
    return head == nullptr;
}
