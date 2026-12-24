#include "webview/webview.h"
#include "JsonUtil.h"
#include "UserAccount.h"
#include "Movie.h"
#include "BookingCSV.h"
#include "Admin.h"
#include "BookingReport.h"
#include "Auditorium.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <set>
#include <map>
#include <string>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;
using namespace std;

// ---------- CSV helpers ----------
static vector<string> parseCSVRow(const string& line) {
    vector<string> fields;
    string cur;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); i++) {
        char ch = line[i];
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    cur += '"';
                    i++;
                } else {
                    inQuotes = false;
                }
            } else {
                cur += ch;
            }
        } else {
            if (ch == '"') {
                inQuotes = true;
            } else if (ch == ',') {
                fields.push_back(cur);
                cur.clear();
            } else if (ch != '\r' && ch != '\n') {
                cur += ch;
            }
        }
    }
    fields.push_back(cur);
    return fields;
}

static string quoteCSVField(const string& value) {
    string escaped;
    for (char ch : value) {
        if (ch == '"') escaped += "\"\"";
        else if (ch != '\r' && ch != '\n') escaped += ch;
    }
    return "\"" + escaped + "\"";
}

static string toLowerStr(string s) {
    for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return s;
}

static string trimStr(const string& s) {
    size_t start = 0;
    while (start < s.size() && isspace(static_cast<unsigned char>(s[start]))) start++;
    size_t end = s.size();
    while (end > start && isspace(static_cast<unsigned char>(s[end - 1]))) end--;
    return s.substr(start, end - start);
}

static string getNowTimestamp() {
    time_t now = time(nullptr);
    tm* ltm = localtime(&now);
    ostringstream oss;
    oss << (1900 + ltm->tm_year) << "-"
        << setw(2) << setfill('0') << (1 + ltm->tm_mon) << "-"
        << setw(2) << setfill('0') << ltm->tm_mday << " "
        << setw(2) << setfill('0') << ltm->tm_hour << ":"
        << setw(2) << setfill('0') << ltm->tm_min;
    return oss.str();
}

struct BookingRow {
    string bookID;
    string name;
    string email;
    string phone;
    string age;
    string movie;
    string showTime;
    string seats;
    string payment;
    string paymentDate;
};

static vector<BookingRow> loadAllBookingsCSV(const string& path = "data/bookings.csv") {
    vector<BookingRow> rows;
    ifstream file(path);
    if (!file.is_open()) return rows;

    string line;
    getline(file, line); // header
    while (getline(file, line)) {
        if (trimStr(line).empty()) continue;
        vector<string> cols = parseCSVRow(line);
        if (cols.size() < 10) continue;
        rows.push_back({cols[0], cols[1], cols[2], cols[3], cols[4],
                        cols[5], cols[6], cols[7], cols[8], cols[9]});
    }
    return rows;
}

static void writeAllBookingsCSV(const vector<BookingRow>& rows, const string& path = "data/bookings.csv") {
    ofstream out(path);
    if (!out.is_open()) return;
    out << "BookID,Name,Email,Phone,Age,Movie,ShowTime,Seats,Payment,PaymentDate\n";
    for (const auto& r : rows) {
        out << r.bookID << "," << quoteCSVField(r.name) << ","
            << r.email << "," << r.phone << "," << r.age << ","
            << quoteCSVField(r.movie) << "," << r.showTime << ","
            << r.seats << "," << r.payment << "," << r.paymentDate << "\n";
    }
}

static string bookingRowToJson(const BookingRow& r) {
    ostringstream oss;
    oss << "{"
        << "\"bookID\":" << JsonUtil::quote(r.bookID) << ","
        << "\"name\":" << JsonUtil::quote(r.name) << ","
        << "\"email\":" << JsonUtil::quote(r.email) << ","
        << "\"phone\":" << JsonUtil::quote(r.phone) << ","
        << "\"age\":" << JsonUtil::quote(r.age) << ","
        << "\"movie\":" << JsonUtil::quote(r.movie) << ","
        << "\"showTime\":" << JsonUtil::quote(r.showTime) << ","
        << "\"seats\":" << JsonUtil::quote(r.seats) << ","
        << "\"payment\":" << JsonUtil::quote(r.payment) << ","
        << "\"paymentDate\":" << JsonUtil::quote(r.paymentDate)
        << "}";
    return oss.str();
}

static string userToJson(UserNode* u) {
    if (!u) return "null";
    ostringstream oss;
    oss << "{"
        << "\"username\":" << JsonUtil::quote(u->username) << ","
        << "\"fullName\":" << JsonUtil::quote(u->fullName) << ","
        << "\"email\":" << JsonUtil::quote(u->email) << ","
        << "\"phone\":" << JsonUtil::quote(u->phone) << ","
        << "\"age\":" << u->age << ","
        << "\"bookingHistory\":" << JsonUtil::quote(u->bookingHistory)
        << "}";
    return oss.str();
}

// ---------- Movie Posters CSV (data/movie_posters.csv) & Base64 decoder ----------
static map<string, string> loadMoviePostersCSV(const string& path = "data/movie_posters.csv") {
    map<string, string> posters;
    ifstream file(path);
    if (!file.is_open()) return posters;
    string line;
    getline(file, line); // skip header
    while (getline(file, line)) {
        if (trimStr(line).empty()) continue;
        auto cols = parseCSVRow(line);
        if (cols.size() >= 2 && !trimStr(cols[0]).empty() && !trimStr(cols[1]).empty()) {
            posters[toLowerStr(trimStr(cols[0]))] = trimStr(cols[1]);
        }
    }
    return posters;
}

static void upsertMoviePosterCSV(const string& title, const string& posterRelPath, const string& path = "data/movie_posters.csv") {
    vector<pair<string, string>> entries;
    bool updated = false;
    {
        ifstream file(path);
        if (file.is_open()) {
            string line;
            getline(file, line);
            while (getline(file, line)) {
                if (trimStr(line).empty()) continue;
                auto cols = parseCSVRow(line);
                if (cols.size() >= 2) {
                    if (toLowerStr(trimStr(cols[0])) == toLowerStr(trimStr(title))) {
                        entries.push_back({title, posterRelPath});
                        updated = true;
                    } else {
                        entries.push_back({cols[0], cols[1]});
                    }
                }
            }
        }
    }
    if (!updated) {
        entries.push_back({title, posterRelPath});
    }
    ofstream out(path);
    if (!out.is_open()) return;
    out << "Title,PosterFile\n";
    for (const auto& kv : entries) {
        out << quoteCSVField(kv.first) << "," << kv.second << "\n";
    }
}

static string decodeBase64(const string& in) {
    static const int T[256] = {
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,-1,63,
        52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-1,-1,-1,
        -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
        15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,-1,
        -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
        41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1
    };
    string out;
    int val = 0, valb = -8;
    for (unsigned char c : in) {
        if (T[c] == -1) continue;
        val = (val << 6) + T[c];
        valb += 6;
        if (valb >= 0) {
            out.push_back(static_cast<char>((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    return out;
}

static string sanitizeFileName(const string& title, const string& origFileName) {
    string ext = ".jpg";
    size_t dot = origFileName.rfind('.');
    if (dot != string::npos) {
        string rawExt = toLowerStr(origFileName.substr(dot));
        if (rawExt == ".jpg" || rawExt == ".jpeg" || rawExt == ".png" || rawExt == ".webp" || rawExt == ".gif") {
            ext = rawExt;
        }
    }
    string slug;
    for (unsigned char c : title) {
        if (isalnum(c)) slug += static_cast<char>(tolower(c));
        else if (c == ' ' || c == '-' || c == '_') slug += '_';
    }
    if (slug.empty()) slug = "movie_poster";
    return slug + ext;
}

static string encodeFileUrl(const fs::path& p) {
    string raw = fs::absolute(p).generic_string();
    string encoded;
    for (unsigned char c : raw) {
        if (isalnum(c) || c == '/' || c == ':' || c == '-' || c == '_' || c == '.' || c == '~') {
            encoded += static_cast<char>(c);
        } else {
            char buf[4];
            snprintf(buf, sizeof(buf), "%%%02X", c);
            encoded += buf;
        }
    }
    return "file:///" + encoded;
}

static void rebuildUserHistoryFromBookings(UserAccount& userAccount, const string& email) {
    if (!userAccount.isLoggedIn() || toLowerStr(userAccount.current->email) != toLowerStr(email)) {
        return;
    }
    auto rows = loadAllBookingsCSV();
    string history;
    for (const auto& r : rows) {
        if (toLowerStr(r.email) == toLowerStr(email)) {
            int seatCount = 1;
            for (char c : r.seats) if (c == ';') seatCount++;
            string rec = "[" + r.bookID + "] " + r.movie + " | " + r.showTime +
                         " | Seats: " + r.seats + " (" + to_string(seatCount) + ") | $" + r.payment;
            if (!history.empty()) history += " // ";
            history += rec;
        }
    }
    userAccount.setHistory(history);
}

int main() {
#ifdef _WIN32
    // Ensure working directory is the folder containing the executable
    char exePath[MAX_PATH] = {0};
    if (GetModuleFileNameA(nullptr, exePath, MAX_PATH) > 0) {
        fs::path exeDir = fs::path(exePath).parent_path();
        if (fs::exists(exeDir / "GUI")) {
            fs::current_path(exeDir);
        }
    }
#endif

    // Ensure data/ directory exists
    fs::create_directories("data");

    UserAccount userAccount("data/users.csv");
    MovieList movieList("data/movies.csv");
    BookingCSV bookingCSV("data/bookings.csv");
    Admin admin("data/admins.csv");

    webview::webview w(true, nullptr);
    w.set_title("CINEBOOK - Cinema Ticket Booking System");
    w.set_size(1280, 820, WEBVIEW_HINT_NONE);

    // =========================================================
    // 1. USER AUTHENTICATION (data/users.csv)
    // =========================================================
    w.bind("cpp_getCurrentUser", [&](const string&) -> string {
        if (!userAccount.isLoggedIn()) {
            return R"({"loggedIn":false,"user":null})";
        }
        return string(R"({"loggedIn":true,"user":)") + userToJson(userAccount.current) + "}";
    });

    w.bind("cpp_loginUser", [&](const string& req) -> string {
        auto args = JsonUtil::parseArgs(req);
        string email = trimStr(JsonUtil::argAt(args, 0));
        string password = JsonUtil::argAt(args, 1);

        if (email.empty() || password.empty()) {
            return R"({"ok":false,"message":"Please enter both email and password."})";
        }

        if (userAccount.login(email, password)) {
            return string(R"({"ok":true,"message":"Login successful!","user":)") + userToJson(userAccount.current) + "}";
        }
        return R"({"ok":false,"message":"Invalid email or password. Check data/users.csv or create a new account."})";
    });

    w.bind("cpp_registerUser", [&](const string& req) -> string {
        auto args = JsonUtil::parseArgs(req);
        string fullName = trimStr(JsonUtil::argAt(args, 0));
        string ageStr   = trimStr(JsonUtil::argAt(args, 1));
        string phone    = trimStr(JsonUtil::argAt(args, 2));
        string email    = trimStr(JsonUtil::argAt(args, 3));
        string username = trimStr(JsonUtil::argAt(args, 4));
        string password = JsonUtil::argAt(args, 5);

        if (fullName.empty() || ageStr.empty() || phone.empty() || email.empty() || password.empty()) {
            return R"({"ok":false,"message":"Please fill in all fields."})";
        }
        if (username.empty()) {
            size_t at = email.find('@');
            username = (at != string::npos) ? email.substr(0, at) : fullName;
        }

        int age = 0;
        try {
            age = stoi(ageStr);
        } catch (...) {
            return R"({"ok":false,"message":"Age must be a valid number."})";
        }

        if (age < 18) {
            return R"({"ok":false,"message":"Access denied: you must be at least 18 years old to register."})";
        }

        // Check duplicate email explicitly for a clear UI error
        for (UserNode* cur = userAccount.head; cur != nullptr; cur = cur->next) {
            if (toLowerStr(cur->email) == toLowerStr(email)) {
                return R"({"ok":false,"message":"That email is already registered. Please login instead."})";
            }
        }

        if (userAccount.registerUser(username, password, fullName, email, phone, age)) {
            return string(R"({"ok":true,"message":"Account created and saved to data/users.csv!","user":)") +
                   userToJson(userAccount.current) + "}";
        }
        return R"({"ok":false,"message":"Registration failed. Check email format and avoid commas in fields."})";
    });

    w.bind("cpp_logoutUser", [&](const string&) -> string {
        userAccount.logout();
        return R"({"ok":true})";
    });

    // =========================================================
    // 2. MOVIES (data/movies.csv)
    // =========================================================
    w.bind("cpp_getMovies", [&](const string&) -> string {
        auto posters = loadMoviePostersCSV();
        ostringstream oss;
        oss << R"({"ok":true,"movies":[)";
        MovieNode* cur = movieList.head;
        int idx = 1;
        bool first = true;
        while (cur != nullptr) {
            if (!first) oss << ",";
            first = false;
            string poster = posters.count(toLowerStr(trimStr(cur->title))) ? posters[toLowerStr(trimStr(cur->title))] : "";
            oss << "{"
                << "\"id\":" << idx << ","
                << "\"title\":" << JsonUtil::quote(cur->title) << ","
                << "\"price\":" << JsonUtil::formatDouble(cur->price) << ","
                << "\"duration\":" << cur->duration << ","
                << "\"showTime\":" << JsonUtil::quote(cur->showTime) << ","
                << "\"poster\":" << JsonUtil::quote(poster)
                << "}";
            cur = cur->next;
            idx++;
        }
        oss << "]}";
        return oss.str();
    });

    w.bind("cpp_getMovieByTitle", [&](const string& req) -> string {
        auto args = JsonUtil::parseArgs(req);
        string title = toLowerStr(trimStr(JsonUtil::argAt(args, 0)));
        auto posters = loadMoviePostersCSV();
        MovieNode* cur = movieList.head;
        int idx = 1;
        while (cur != nullptr) {
            if (toLowerStr(trimStr(cur->title)) == title) {
                string poster = posters.count(title) ? posters[title] : "";
                ostringstream oss;
                oss << R"({"ok":true,"movie":{)"
                    << "\"id\":" << idx << ","
                    << "\"title\":" << JsonUtil::quote(cur->title) << ","
                    << "\"price\":" << JsonUtil::formatDouble(cur->price) << ","
                    << "\"duration\":" << cur->duration << ","
                    << "\"showTime\":" << JsonUtil::quote(cur->showTime) << ","
                    << "\"poster\":" << JsonUtil::quote(poster)
                    << "}}";
                return oss.str();
            }
            cur = cur->next;
            idx++;
        }
        return R"({"ok":false,"movie":null})";
    });

    // =========================================================
    // 3. SEATS & BOOKINGS (data/bookings.csv + data/users.csv)
    // =========================================================
    w.bind("cpp_getBookedSeats", [&](const string& req) -> string {
        auto args = JsonUtil::parseArgs(req);
        string movieTitle = toLowerStr(trimStr(JsonUtil::argAt(args, 0)));
        string showTime   = toLowerStr(trimStr(JsonUtil::argAt(args, 1)));

        set<string> bookedSeats;
        auto rows = loadAllBookingsCSV();
        for (const auto& r : rows) {
            if (toLowerStr(trimStr(r.movie)) != movieTitle) continue;
            if (!showTime.empty() && toLowerStr(trimStr(r.showTime)) != showTime) continue;

            stringstream ss(r.seats);
            string seat;
            while (getline(ss, seat, ';')) {
                seat = trimStr(seat);
                if (!seat.empty()) bookedSeats.insert(seat);
            }
        }

        ostringstream oss;
        oss << R"({"ok":true,"seats":[)";
        bool first = true;
        for (const auto& s : bookedSeats) {
            if (!first) oss << ",";
            first = false;
            oss << JsonUtil::quote(s);
        }
        oss << "]}";
        return oss.str();
    });

    w.bind("cpp_bookTickets", [&](const string& req) -> string {
        auto args = JsonUtil::parseArgs(req);
        string movieTitle = trimStr(JsonUtil::argAt(args, 0));
        string showTime   = trimStr(JsonUtil::argAt(args, 1));
        string seatsStr   = trimStr(JsonUtil::argAt(args, 2)); // semicolon-separated e.g. "A1;A2"

        if (!userAccount.isLoggedIn()) {
            return R"({"ok":false,"needLogin":true,"message":"Please login first before booking seats."})";
        }
        if (movieTitle.empty() || showTime.empty() || seatsStr.empty()) {
            return R"({"ok":false,"message":"Please select a showtime and at least one seat."})";
        }

        // Parse requested seats
        vector<string> reqSeats;
        {
            stringstream ss(seatsStr);
            string s;
            while (getline(ss, s, ';')) {
                s = trimStr(s);
                if (!s.empty()) reqSeats.push_back(s);
            }
        }
        if (reqSeats.empty()) {
            return R"({"ok":false,"message":"No valid seats selected."})";
        }

        // Check for already-booked seats in data/bookings.csv
        auto existingRows = loadAllBookingsCSV();
        set<string> alreadyBooked;
        for (const auto& r : existingRows) {
            if (toLowerStr(trimStr(r.movie)) == toLowerStr(movieTitle) &&
                toLowerStr(trimStr(r.showTime)) == toLowerStr(showTime)) {
                stringstream ss(r.seats);
                string s;
                while (getline(ss, s, ';')) {
                    s = trimStr(s);
                    if (!s.empty()) alreadyBooked.insert(s);
                }
            }
        }
        for (const auto& s : reqSeats) {
            if (alreadyBooked.count(s)) {
                return string(R"({"ok":false,"message":"Seat )") + JsonUtil::escape(s) +
                       R"( is already booked for this showtime."})";
            }
        }

        // Look up ticket price from data/movies.csv (default $5.00 if not listed)
        double unitPrice = 5.0;
        for (MovieNode* m = movieList.head; m != nullptr; m = m->next) {
            if (toLowerStr(trimStr(m->title)) == toLowerStr(movieTitle)) {
                unitPrice = m->price;
                break;
            }
        }
        double total = unitPrice * static_cast<double>(reqSeats.size());

        // Rebuild clean semicolon-joined seat list
        string cleanSeats;
        for (size_t i = 0; i < reqSeats.size(); i++) {
            if (i > 0) cleanSeats += ";";
            cleanSeats += reqSeats[i];
        }

        // Save to data/bookings.csv
        UserNode* u = userAccount.current;
        string bookID = bookingCSV.saveBooking(
            u->fullName, u->email, u->phone, u->age,
            movieTitle, showTime, cleanSeats, total
        );

        if (bookID.empty()) {
            return R"({"ok":false,"message":"Could not write booking to data/bookings.csv."})";
        }

        // Save history to data/users.csv
        ostringstream hist;
        hist << "[" << bookID << "] " << movieTitle << " | " << showTime
             << " | Seats: " << cleanSeats << " (" << reqSeats.size() << ") | $"
             << fixed << setprecision(2) << total;
        userAccount.addHistory(hist.str());

        ostringstream resp;
        resp << "{"
             << "\"ok\":true,"
             << "\"bookID\":" << JsonUtil::quote(bookID) << ","
             << "\"movie\":" << JsonUtil::quote(movieTitle) << ","
             << "\"showTime\":" << JsonUtil::quote(showTime) << ","
             << "\"seats\":" << JsonUtil::quote(cleanSeats) << ","
             << "\"total\":" << JsonUtil::formatDouble(total)
             << "}";
        return resp.str();
    });

    w.bind("cpp_getUserBookings", [&](const string&) -> string {
        if (!userAccount.isLoggedIn()) {
            return R"({"ok":false,"bookings":[]})";
        }
        string email = toLowerStr(userAccount.current->email);
        auto rows = loadAllBookingsCSV();

        ostringstream oss;
        oss << R"({"ok":true,"bookings":[)";
        bool first = true;
        for (const auto& r : rows) {
            if (toLowerStr(r.email) == email) {
                if (!first) oss << ",";
                first = false;
                oss << bookingRowToJson(r);
            }
        }
        oss << "]}";
        return oss.str();
    });

    w.bind("cpp_cancelBooking", [&](const string& req) -> string {
        auto args = JsonUtil::parseArgs(req);
        string targetID = toLowerStr(trimStr(JsonUtil::argAt(args, 0)));
        if (targetID.empty()) {
            return R"({"ok":false,"message":"Missing booking ID."})";
        }
        if (!userAccount.isLoggedIn() && !admin.isLoggedIn()) {
            return R"({"ok":false,"message":"Not authorized."})";
        }

        auto rows = loadAllBookingsCSV();
        vector<BookingRow> kept;
        string affectedEmail;
        bool removed = false;

        for (const auto& r : rows) {
            bool matchId = (toLowerStr(r.bookID) == targetID);
            bool allowed = admin.isLoggedIn() ||
                           (userAccount.isLoggedIn() && toLowerStr(r.email) == toLowerStr(userAccount.current->email));
            if (matchId && allowed) {
                removed = true;
                affectedEmail = r.email;
            } else {
                kept.push_back(r);
            }
        }

        if (!removed) {
            return R"({"ok":false,"message":"Booking not found."})";
        }

        writeAllBookingsCSV(kept);
        if (!affectedEmail.empty()) {
            rebuildUserHistoryFromBookings(userAccount, affectedEmail);
        }
        return R"({"ok":true,"message":"Booking cancelled."})";
    });

    w.bind("cpp_clearUserBookings", [&](const string&) -> string {
        if (!userAccount.isLoggedIn()) {
            return R"({"ok":false,"message":"Please login first."})";
        }
        string email = toLowerStr(userAccount.current->email);
        auto rows = loadAllBookingsCSV();
        vector<BookingRow> kept;
        for (const auto& r : rows) {
            if (toLowerStr(r.email) != email) {
                kept.push_back(r);
            }
        }
        writeAllBookingsCSV(kept);
        userAccount.setHistory("");
        return R"({"ok":true,"message":"All your bookings have been cleared."})";
    });

    // =========================================================
    // 4. CONTACT FORM (data/contacts.csv)
    // =========================================================
    w.bind("cpp_submitContact", [&](const string& req) -> string {
        auto args = JsonUtil::parseArgs(req);
        string name    = trimStr(JsonUtil::argAt(args, 0));
        string email   = trimStr(JsonUtil::argAt(args, 1));
        string message = trimStr(JsonUtil::argAt(args, 2));

        if (name.empty() || email.empty() || message.empty()) {
            return R"({"ok":false,"message":"Please fill in your name, email, and message."})";
        }

        string path = "data/contacts.csv";
        bool needHeader = !fs::exists(path) || fs::file_size(path) == 0;
        ofstream out(path, ios::app);
        if (!out.is_open()) {
            return R"({"ok":false,"message":"Could not save contact message to data/contacts.csv."})";
        }
        if (needHeader) {
            out << "Date,Name,Email,Message\n";
        }
        out << quoteCSVField(getNowTimestamp()) << ","
            << quoteCSVField(name) << ","
            << quoteCSVField(email) << ","
            << quoteCSVField(message) << "\n";
        out.close();

        return R"({"ok":true,"message":"Thank you! Your message has been saved to data/contacts.csv."})";
    });

    // =========================================================
    // 5. ADMIN PANEL (data/admins.csv, movies.csv, users.csv, bookings.csv)
    // =========================================================
    w.bind("cpp_getCurrentAdmin", [&](const string&) -> string {
        if (!admin.isLoggedIn()) {
            return R"({"loggedIn":false})";
        }
        ostringstream oss;
        oss << "{"
            << "\"loggedIn\":true,"
            << "\"username\":" << JsonUtil::quote(admin.getCurrentUsername()) << ","
            << "\"email\":" << JsonUtil::quote(admin.getCurrentEmail())
            << "}";
        return oss.str();
    });

    w.bind("cpp_adminLogin", [&](const string& req) -> string {
        auto args = JsonUtil::parseArgs(req);
        string email = trimStr(JsonUtil::argAt(args, 0));
        string pass  = JsonUtil::argAt(args, 1);

        if (admin.login(email, pass)) {
            ostringstream oss;
            oss << "{"
                << "\"ok\":true,"
                << "\"username\":" << JsonUtil::quote(admin.getCurrentUsername()) << ","
                << "\"email\":" << JsonUtil::quote(admin.getCurrentEmail())
                << "}";
            return oss.str();
        }
        return R"({"ok":false,"message":"Invalid admin email or password (check data/admins.csv)."})";
    });

    w.bind("cpp_adminLogout", [&](const string&) -> string {
        admin.logout();
        return R"({"ok":true})";
    });

    w.bind("cpp_adminGetDashboard", [&](const string&) -> string {
        if (!admin.isLoggedIn()) {
            return R"({"ok":false,"message":"Admin login required."})";
        }

        auto bookings = loadAllBookingsCSV();
        int totalBookings = static_cast<int>(bookings.size());
        int totalTickets = 0;
        double totalRevenue = 0.0;

        for (const auto& r : bookings) {
            if (!r.seats.empty()) {
                int c = 1;
                for (char ch : r.seats) if (ch == ';') c++;
                totalTickets += c;
            }
            try { totalRevenue += stod(r.payment); } catch (...) {}
        }

        ostringstream oss;
        oss << "{"
            << "\"ok\":true,"
            << "\"totalBookings\":" << totalBookings << ","
            << "\"totalTickets\":" << totalTickets << ","
            << "\"totalRevenue\":" << JsonUtil::formatDouble(totalRevenue) << ",";

        // Movies
        auto posters = loadMoviePostersCSV();
        oss << "\"movies\":[";
        MovieNode* m = movieList.head;
        int idx = 1;
        bool first = true;
        while (m != nullptr) {
            if (!first) oss << ",";
            first = false;
            string poster = posters.count(toLowerStr(trimStr(m->title))) ? posters[toLowerStr(trimStr(m->title))] : "";
            oss << "{"
                << "\"id\":" << idx << ","
                << "\"title\":" << JsonUtil::quote(m->title) << ","
                << "\"price\":" << JsonUtil::formatDouble(m->price) << ","
                << "\"duration\":" << m->duration << ","
                << "\"showTime\":" << JsonUtil::quote(m->showTime) << ","
                << "\"poster\":" << JsonUtil::quote(poster)
                << "}";
            m = m->next;
            idx++;
        }
        oss << "],";

        // Users
        oss << "\"users\":[";
        UserNode* u = userAccount.head;
        first = true;
        while (u != nullptr) {
            if (!first) oss << ",";
            first = false;
            oss << userToJson(u);
            u = u->next;
        }
        oss << "],";

        // Bookings
        oss << "\"bookings\":[";
        first = true;
        for (const auto& r : bookings) {
            if (!first) oss << ",";
            first = false;
            oss << bookingRowToJson(r);
        }
        oss << "]}";
        return oss.str();
    });

    w.bind("cpp_adminAddMovie", [&](const string& req) -> string {
        if (!admin.isLoggedIn()) return R"({"ok":false,"message":"Admin login required."})";
        auto args = JsonUtil::parseArgs(req);
        string title    = trimStr(JsonUtil::argAt(args, 0));
        string priceStr = trimStr(JsonUtil::argAt(args, 1));
        string durStr   = trimStr(JsonUtil::argAt(args, 2));
        string showTime = trimStr(JsonUtil::argAt(args, 3));

        if (title.empty() || showTime.empty() || showTime.find(',') != string::npos) {
            return R"({"ok":false,"message":"Title and ShowTime are required (no commas in ShowTime)."})";
        }
        double price = 0.0;
        int duration = 0;
        try {
            price = stod(priceStr);
            duration = stoi(durStr);
        } catch (...) {
            return R"({"ok":false,"message":"Price and Duration must be valid numbers."})";
        }
        if (price < 0 || duration <= 0) {
            return R"({"ok":false,"message":"Price must be >= 0 and Duration must be > 0."})";
        }
        movieList.addMovie(title, price, duration, showTime);
        return R"({"ok":true,"message":"Movie added to data/movies.csv."})";
    });

    w.bind("cpp_adminEditMovie", [&](const string& req) -> string {
        if (!admin.isLoggedIn()) return R"({"ok":false,"message":"Admin login required."})";
        auto args = JsonUtil::parseArgs(req);
        int id = 0;
        double price = 0.0;
        int duration = 0;
        string title    = trimStr(JsonUtil::argAt(args, 1));
        string showTime = trimStr(JsonUtil::argAt(args, 4));
        try {
            id = stoi(JsonUtil::argAt(args, 0));
            price = stod(JsonUtil::argAt(args, 2));
            duration = stoi(JsonUtil::argAt(args, 3));
        } catch (...) {
            return R"({"ok":false,"message":"Invalid movie values."})";
        }
        if (title.empty() || showTime.empty() || showTime.find(',') != string::npos || price < 0 || duration <= 0) {
            return R"({"ok":false,"message":"Invalid movie details."})";
        }
        if (movieList.editMovie(id, title, price, duration, showTime)) {
            return R"({"ok":true,"message":"Movie updated in data/movies.csv."})";
        }
        return R"({"ok":false,"message":"Movie not found."})";
    });

    w.bind("cpp_adminDeleteMovie", [&](const string& req) -> string {
        if (!admin.isLoggedIn()) return R"({"ok":false,"message":"Admin login required."})";
        auto args = JsonUtil::parseArgs(req);
        int id = 0;
        try { id = stoi(JsonUtil::argAt(args, 0)); } catch (...) {
            return R"({"ok":false,"message":"Invalid movie ID."})";
        }
        if (movieList.deleteMovie(id)) {
            return R"({"ok":true,"message":"Movie deleted from data/movies.csv."})";
        }
        return R"({"ok":false,"message":"Movie not found."})";
    });

    w.bind("cpp_adminSaveMoviePoster", [&](const string& req) -> string {
        if (!admin.isLoggedIn()) return R"({"ok":false,"message":"Admin login required."})";
        auto args = JsonUtil::parseArgs(req);
        string title      = trimStr(JsonUtil::argAt(args, 0));
        string origName   = trimStr(JsonUtil::argAt(args, 1));
        string base64Data = JsonUtil::argAt(args, 2);

        if (title.empty() || base64Data.empty()) {
            return R"({"ok":false,"message":"Movie title and image file are required."})";
        }

        // Strip optional data URL prefix ("data:image/jpeg;base64,...")
        size_t commaPos = base64Data.find(',');
        if (commaPos != string::npos) {
            base64Data = base64Data.substr(commaPos + 1);
        }

        string bytes = decodeBase64(base64Data);
        if (bytes.empty()) {
            return R"({"ok":false,"message":"Invalid image data."})";
        }

        fs::create_directories("GUI/Picture");
        string safeFile = sanitizeFileName(title, origName);
        fs::path outPath = fs::path("GUI") / "Picture" / safeFile;

        ofstream out(outPath, ios::binary);
        if (!out.is_open()) {
            return R"({"ok":false,"message":"Could not save poster image to GUI/Picture/."})";
        }
        out.write(bytes.data(), static_cast<streamsize>(bytes.size()));
        out.close();

        string relPath = "Picture/" + safeFile;
        upsertMoviePosterCSV(title, relPath);

        return string(R"({"ok":true,"poster":)") + JsonUtil::quote(relPath) +
               R"(,"message":"Poster saved to GUI/Picture/ and linked in data/movie_posters.csv!"})";
    });

    w.bind("cpp_adminAddAdmin", [&](const string& req) -> string {
        if (!admin.isLoggedIn()) return R"({"ok":false,"message":"Admin login required."})";
        auto args = JsonUtil::parseArgs(req);
        string username = trimStr(JsonUtil::argAt(args, 0));
        string email    = trimStr(JsonUtil::argAt(args, 1));
        string password = JsonUtil::argAt(args, 2);

        string err;
        if (admin.addAdminAccount(username, email, password, err)) {
            return R"({"ok":true,"message":"New admin added to data/admins.csv."})";
        }
        return string(R"({"ok":false,"message":)") + JsonUtil::quote(err) + "}";
    });

    // Navigate to GUI/index.html
    fs::path entry = fs::current_path() / "GUI" / "index.html";
    if (!fs::exists(entry)) {
        w.set_html("<h2>Error: GUI/index.html not found in " + fs::current_path().string() + "</h2>");
    } else {
        w.navigate(encodeFileUrl(entry));
    }

    w.run();
    return 0;
}
