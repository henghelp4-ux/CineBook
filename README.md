# CineBook — C++ Console Cinema Booking System

![Language](https://img.shields.io/badge/Language-C%2B%2B17-blue)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)
![Storage](https://img.shields.io/badge/Storage-CSV%20Files-green)

**CineBook** is a terminal-based movie ticket booking and cinema management system written in **C++17**. It separates **customer** workflows (account management, movie selection, interactive seat booking, payment confirmation, and printable receipts) from **admin** workflows (email-based admin login, movie catalog CRUD with showtimes, auditorium seat resets, user directory, booking search, and sales revenue reports), with persistent storage in CSV files.

---

## Table of Contents

- [Features](#features)
- [Data Structures & Architecture](#data-structures--architecture)
- [Project Structure & File Paths](#project-structure--file-paths)
- [CSV Data Files](#csv-data-files)
- [Requirements](#requirements)
- [Installation, Build & Run](#installation-build--run)
- [Usage Guide](#usage-guide)
- [Sample Console Output](#sample-console-output)
- [Menu Reference](#menu-reference)
- [Troubleshooting](#troubleshooting)
- [Contributors](#contributors)

---

## Features

### Customer Features
- **User Accounts (18+ Verification):** Register with full name, age check (must be 18+), email format validation, phone number, username, and password.
- **Login & Profile History:** Log in with email and password, view profile details, and inspect past ticket purchases.
- **Browse Movies:** View all currently available movies with ticket prices, showtime hours, and durations.
- **Interactive Seat Selection & Payment:** Visual `5 × 10` auditorium map (Rows `A–E`, Columns `1–10`) showing available (`O`) and taken (`X`) seats, multi-seat booking with automatic rollback on cancellation, payment summary, printable receipt, and CSV saving.

### Admin Features
- **Admin Authentication (Email & Password):** Separate admin login and admin registration backed by `data/admins.csv`.
- **Movie Catalog Management (CRUD):** Add, edit, delete, and list movies with title, ticket price, showtime hour, and duration (automatically saved to `data/movies.csv`).
- **Auditorium Management:** View seat occupancy summary (`Booked / 50`, `Available / 50`) and reset all seats for a new showtime.
- **User Directory:** View all registered customers and their contact details.
- **Booking & Sales Reports:** View all saved bookings, perform case-insensitive search by Booking ID (e.g., `ID1001`), and view total bookings, tickets sold, and revenue.

---

## Data Structures & Architecture

| Module / Class | Data Structure / Concept | Role in CineBook |
| :--- | :--- | :--- |
| `MovieList` / `MovieNode` | **Singly Linked List** + CSV I/O | Stores movie catalog (title, price, duration, showtime) dynamically and syncs with `data/movies.csv` |
| `UserAccount` / `UserNode` | **Singly Linked List** + Exception Handling (`try`/`catch`) | Manages customer accounts, 18+ age check, login state, and `data/users.csv` |
| `Auditorium` | **2D Array** (`char seats[5][10]`) | Tracks seat availability (`O` / `X`) across 5 rows and 10 columns |
| `SeatStack` | **Array-based Stack (LIFO)** | Tracks selected seats during booking, rolls back on cancel, and formats seat lists |
| `BookingCSV` | **CSV Writer + `ctime`** | Generates incremental booking IDs (`ID1001`, …) with timestamps and CSV escaping |
| `BookingReport` | **CSV Parser (`vector<string>`)** | Reads quoted CSV rows for booking lists, ID search, and revenue calculation |
| `Admin` | **`std::vector` + File I/O** | Handles admin credentials (`data/admins.csv`) and coordinates admin actions |
| `Ticket` | **String Formatting (`stringstream`)** | Prints ticket receipts and builds booking history entries |

---

## Project Structure & File Paths

```text
CINEBOOK-/
├── main.cpp                          # Entry point & interactive menus (Main, User Account, Admin Panel)
├── Makefile                          # Automated build, run, and clean targets
├── .gitignore                        # Ignores compiled binaries and object files
├── README.md                         # Project documentation
│
├── include/
│   ├── user/
│   │   ├── Auditorium.h              # 5x10 seat grid (Rows A-E, Columns 1-10)
│   │   ├── BookingCSV.h              # Saves completed bookings to data/bookings.csv
│   │   ├── Movie.h                   # Linked list for movies (saved to data/movies.csv)
│   │   ├── SeatStack.h               # LIFO stack for managing selected seats
│   │   ├── Ticket.h                  # Prints ticket receipts & formats history records
│   │   └── UserAccount.h             # Registration (18+), login, profile & history (data/users.csv)
│   │
│   └── admin/
│       ├── Admin.h                   # Admin email login (data/admins.csv), movie CRUD, seat reset, user list
│       └── BookingReport.h           # Reads data/bookings.csv for reports, ID search & revenue totals
│
├── src/
│   ├── userSrc/
│   │   ├── Auditorium.cpp
│   │   ├── BookingCSV.cpp
│   │   ├── Movie.cpp
│   │   ├── SeatStack.cpp
│   │   ├── Ticket.cpp
│   │   └── UserAccount.cpp
│   │
│   └── adminSrc/
│       ├── Admin.cpp
│       └── BookingReport.cpp
│
└── data/                             # Persistent CSV storage
    ├── users.csv                     # Customer accounts & booking history
    ├── bookings.csv                  # Completed ticket bookings
    ├── admins.csv                    # Admin accounts (auto-seeded with admin@cinebook.com / admin123)
    └── movies.csv                    # Movies managed by Admin
```

---

## CSV Data Files

All data files live inside `data/` and are created automatically if missing:

| File | Columns | Example Row |
| :--- | :--- | :--- |
| `data/users.csv` | `Username,Password,FullName,Email,Phone,Age,BookingHistory` | `Loy,1122,loy,loy@gmail.com,0111111,19,[ID1001] Layla \| 9:00 pm \| Seats: A1;A2 (2) \| $4.00` |
| `data/bookings.csv` | `BookID,Name,Email,Phone,Age,Movie,ShowTime,Seats,Payment,PaymentDate` | `ID1001,"loy",loy@gmail.com,0111111,19,"Layla",9:00 pm,A1;A2,4.00,2026-12-09` |
| `data/admins.csv` | `Username,Email,Password` | `admin,admin@cinebook.com,admin123` |
| `data/movies.csv` | `Title,Price,Duration,ShowTime` | `Layla,2.00,120,9:00 pm` |

---

## Requirements

- **Compiler:** `g++` with **C++17** support (e.g., MinGW-w64 / w64devkit on Windows, GCC on Linux, Clang/GCC on macOS)
- **Build Tool:** `make` (optional; you can also compile directly with `g++`)

---

## Installation, Build & Run

### 1. Clone the Repository
```bash
git clone https://github.com/sothbunchhun4-maker/CINEBOOK-.git
cd CINEBOOK-
```

### 2. Build & Run Using `make` (Recommended)
```bash
# Compile cinebook.exe
make

# Compile and run immediately
make run

# Remove compiled executable and object files
make clean
```

You can also launch the compiled executable directly:
```powershell
.\cinebook.exe
```

### 3. Compile Manually with `g++` (Without `make`)
```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude -Iinclude/user -Iinclude/admin main.cpp src/userSrc/Movie.cpp src/userSrc/Auditorium.cpp src/userSrc/SeatStack.cpp src/userSrc/Ticket.cpp src/userSrc/UserAccount.cpp src/userSrc/BookingCSV.cpp src/adminSrc/Admin.cpp src/adminSrc/BookingReport.cpp -o cinebook.exe
```

Then run:
```powershell
.\cinebook.exe
```

---

## Usage Guide

### Default Admin Credentials
- **Email:** `admin@cinebook.com` — **Password:** `admin123`
- **Email:** `vitou@cinebook.com` — **Password:** `123`

*(Stored in `data/admins.csv`. You can register or add more admins from the Admin Panel.)*

### Step-by-Step Walkthrough
1. **Add Movies as Admin:**
   - From the Main Menu, choose **`4. Admin Panel`** → **`1. Admin Login (Email & Password)`** → enter `admin@cinebook.com` / `admin123`.
   - Choose **`2. Add a New Movie`** and enter the title, ticket price, showtime hour (e.g., `7:00 PM`), and duration (automatically saved to `data/movies.csv`).
   - Choose **`10. Logout & Back to Main Menu`**.
2. **Book a Movie & Pay as a Customer:**
   - Choose **`2. Show All Movies`** to browse available movies.
   - Choose **`3. Book Movie & Payment`**, select a movie, pick your seat(s) (`A–E`, `1–10`), log in or register (must be **18+** with a valid email), and confirm payment (`Y`).
   - Your ticket receipt prints on screen and saves to `data/bookings.csv` and your profile history.
3. **View Reports & Manage Seats (Admin):**
   - Log back into **`4. Admin Panel`** to edit/delete movies, view seat occupancy and reset seats, view registered users, inspect all bookings and total sales revenue, or search by Booking ID (`ID1001`).

---

## Sample Console Output

### Seat Map
```text
   [SCREEN]

1 2 3 4 5 6 7 8 9 10
A X X O O O O O O O O
B O O O O O O O O O O
C O O O O O O O O O O
D O O O O O O O O O O
E O O O O O O O O O O
( O = Available, X = Taken )
```

### Printed Ticket Receipt
```text
_____ CINEBOOK TICKET _____

Booking  : ID1001
Customer : loy
Movie    : Layla
Duration : 120 mins
ShowTime : 9:00 pm
Seats    : A1;A2 (2)
Total    : $4.00
___________________________

_____ Thank You! Enjoy _____
```

---

## Menu Reference

### Main Menu
| Option | Action |
| :---: | :--- |
| `1` | User Account (Register, Login, View Profile & Booking History, Logout) |
| `2` | Show All Movies |
| `3` | Book Movie & Payment |
| `4` | Admin Panel |
| `5` | Exit |

### Admin Panel
| Option | Action |
| :---: | :--- |
| `1` | Show All Movies |
| `2` | Add a New Movie (Title, Ticket Price, Hour, Duration) |
| `3` | Edit a Movie |
| `4` | Delete a Movie |
| `5` | View Seat Map & Reset Seats |
| `6` | View All Users |
| `7` | View All Bookings & Sales Summary |
| `8` | Search Booking by ID |
| `9` | Add New Admin |
| `10` | Logout & Back to Main Menu |

---

## Troubleshooting

- **`fatal error: BookingCSV.h: No such file or directory`**
  - Avoid using VS Code's single-file "Run Code" button (`g++ main.cpp -o main`), because it omits the `-Iinclude/...` folders and `src/` files. Run `make run` or the full `g++` command above instead.
- **`Permission denied` / `cannot open output file cinebook.exe`**
  - Close any currently running `cinebook.exe` window or terminal first (press `5` or `Ctrl+C`, or run `Stop-Process -Name cinebook -Force` in PowerShell), then run `make run` again.
- **`No movies available` during booking**
  - Log into `4. Admin Panel` (`admin@cinebook.com` / `admin123`) and add at least one movie (`2. Add a New Movie`), or add rows directly to `data/movies.csv`.

---

## Contributors

- **sothbunchhun4-maker (Bunchhun)**
- **ornvitou (Vitou)**

Repository: [github.com/sothbunchhun4-maker/CINEBOOK-](https://github.com/sothbunchhun4-maker/CINEBOOK-)
