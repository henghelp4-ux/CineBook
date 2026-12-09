#ifndef MOVIE_H
#define MOVIE_H

#include <string>
using namespace std;

class MovieNode {
public:
    string title;
    double price;
    int duration;    // movie length in minutes
    string showTime; // movie showtime hour (e.g., "7:00 PM")
    MovieNode* next;

    MovieNode(string t, double p, int d, string s);
};

class MovieList {
private:
    string fileName;
    void loadMovies();
    void saveMovies();

public:
    MovieNode* head;

    MovieList(string file = "data/movies.csv");
    ~MovieList();

    void addMovie(string title, double price, int duration, string showTime);
    bool editMovie(int movieNum, string newTitle, double newPrice, int newDuration, string newShowTime);
    bool deleteMovie(int movieNum);
    void showMovies();
    MovieNode* getMovie(int movieNum);
    bool isEmpty();
};

#endif
