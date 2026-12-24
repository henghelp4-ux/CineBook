// CINEBOOK WebView C++ <-> HTML Bridge
// Desktop mode: C++ backend with CSV storage
// Website mode: JavaScript with localStorage

(function () {
    "use strict";

    const isInSubfolder = window.location.pathname
        .replace(/\\/g, "/")
        .includes("/Movie/");

    const prefix = isInSubfolder ? "../" : "";

    const BOOKING_KEY = "cinebook_browser_bookings";

    // =====================================================
    // 1. DETECT C++ BACKEND
    // =====================================================

    function hasCppBridge() {
        return typeof window.cpp_getCurrentUser === "function";
    }

    async function callCpp(fnName, ...args) {
        if (typeof window[fnName] !== "function") {
            return {
                ok: false,
                message:
                    "C++ backend is not connected. " +
                    "Please launch the app using cinebook_gui.exe."
            };
        }

        try {
            return await window[fnName](...args);
        } catch (err) {
            return {
                ok: false,
                message:
                    "Backend error: " +
                    (err && err.message ? err.message : String(err))
            };
        }
    }

    // =====================================================
    // 2. BROWSER STORAGE
    // =====================================================

    function getBrowserBookings() {
        try {
            const data = JSON.parse(
                localStorage.getItem(BOOKING_KEY) || "[]"
            );

            return Array.isArray(data) ? data : [];
        } catch (err) {
            console.error("Cannot load bookings:", err);
            return [];
        }
    }

    function saveBrowserBookings(bookings) {
        try {
            localStorage.setItem(
                BOOKING_KEY,
                JSON.stringify(bookings)
            );

            return true;
        } catch (err) {
            console.error("Cannot save bookings:", err);
            return false;
        }
    }

    // =====================================================
    // 3. BROWSER BOOKING FUNCTIONS
    // =====================================================

    function browserGetBookedSeats(movie, showTime) {
        const bookings = getBrowserBookings();

        const seats = bookings
            .filter(
                booking =>
                    booking.movie === movie &&
                    booking.showTime === showTime
            )
            .flatMap(booking =>
                String(booking.seats).split(";")
            );

        return {
            ok: true,
            seats
        };
    }

    function browserBookTickets(movie, showTime, seatsArr) {
        const seats = (
            Array.isArray(seatsArr)
                ? seatsArr
                : String(seatsArr).split(";")
        )
            .map(seat => String(seat).trim().toUpperCase())
            .filter(Boolean);

        if (!movie || !showTime || seats.length === 0) {
            return {
                ok: false,
                message: "Please select a movie, showtime and seats."
            };
        }

        if (new Set(seats).size !== seats.length) {
            return {
                ok: false,
                message: "Duplicate seats were selected."
            };
        }

        const bookings = getBrowserBookings();

        const alreadyBooked = browserGetBookedSeats(
            movie,
            showTime
        ).seats.map(seat => seat.toUpperCase());

        const conflict = seats.some(
            seat => alreadyBooked.includes(seat)
        );

        if (conflict) {
            return {
                ok: false,
                message:
                    "One or more seats are already booked. " +
                    "Please choose different seats."
            };
        }

        const booking = {
            bookID:
                "WEB-" +
                Date.now() +
                "-" +
                Math.random().toString(36).slice(2, 7),

            movie,
            showTime,
            seats: seats.join(";"),
            total: seats.length * 5,
            createdAt: new Date().toISOString()
        };

        bookings.push(booking);

        if (!saveBrowserBookings(bookings)) {
            return {
                ok: false,
                message: "Unable to save booking in this browser."
            };
        }

        return {
            ok: true,
            ...booking
        };
    }

    function browserGetUserBookings() {
        return {
            ok: true,
            bookings: getBrowserBookings()
        };
    }

    function browserCancelBooking(bookID) {
        const bookings = getBrowserBookings();

        const updatedBookings = bookings.filter(
            booking => String(booking.bookID) !== String(bookID)
        );

        if (updatedBookings.length === bookings.length) {
            return {
                ok: false,
                message: "Booking not found."
            };
        }

        if (!saveBrowserBookings(updatedBookings)) {
            return {
                ok: false,
                message: "Unable to cancel booking."
            };
        }

        return {
            ok: true,
            message: "Booking cancelled successfully."
        };
    }

    function browserClearUserBookings() {
        if (!saveBrowserBookings([])) {
            return {
                ok: false,
                message: "Unable to clear bookings."
            };
        }

        return {
            ok: true,
            message: "All browser bookings cleared."
        };
    }

    // =====================================================
    // 4. CINEBOOK API
    // =====================================================

    window.CineBookAPI = {
        prefix,
        hasCppBridge,

        // USER FUNCTIONS

        getCurrentUser: () =>
            hasCppBridge()
                ? callCpp("cpp_getCurrentUser")
                : Promise.resolve({
                    ok: true,
                    loggedIn: false,
                    user: null
                }),

        loginUser: (email, password) =>
            callCpp("cpp_loginUser", email, password),

        registerUser: (
            fullName,
            age,
            phone,
            email,
            username,
            password
        ) =>
            callCpp(
                "cpp_registerUser",
                fullName,
                String(age),
                phone,
                email,
                username,
                password
            ),

        logoutUser: () =>
            callCpp("cpp_logoutUser"),

        // MOVIE FUNCTIONS

        getMovies: () =>
            callCpp("cpp_getMovies"),

        getMovieByTitle: title =>
            callCpp("cpp_getMovieByTitle", title),

        // BOOKING FUNCTIONS

        getBookedSeats: (movie, showTime) =>
            hasCppBridge()
                ? callCpp(
                    "cpp_getBookedSeats",
                    movie,
                    showTime || ""
                )
                : Promise.resolve(
                    browserGetBookedSeats(
                        movie,
                        showTime || ""
                    )
                ),

        bookTickets: (movie, showTime, seatsArr) =>
            hasCppBridge()
                ? callCpp(
                    "cpp_bookTickets",
                    movie,
                    showTime,
                    Array.isArray(seatsArr)
                        ? seatsArr.join(";")
                        : String(seatsArr)
                )
                : Promise.resolve(
                    browserBookTickets(
                        movie,
                        showTime,
                        seatsArr
                    )
                ),

        getUserBookings: () =>
            hasCppBridge()
                ? callCpp("cpp_getUserBookings")
                : Promise.resolve(
                    browserGetUserBookings()
                ),

        cancelBooking: bookID =>
            hasCppBridge()
                ? callCpp("cpp_cancelBooking", bookID)
                : Promise.resolve(
                    browserCancelBooking(bookID)
                ),

        clearUserBookings: () =>
            hasCppBridge()
                ? callCpp("cpp_clearUserBookings")
                : Promise.resolve(
                    browserClearUserBookings()
                ),

        // CONTACT

        submitContact: (name, email, message) =>
            callCpp(
                "cpp_submitContact",
                name,
                email,
                message
            ),

        // ADMIN FUNCTIONS

        getCurrentAdmin: () =>
            callCpp("cpp_getCurrentAdmin"),

        adminLogin: (email, password) =>
            callCpp(
                "cpp_adminLogin",
                email,
                password
            ),

        adminLogout: () =>
            callCpp("cpp_adminLogout"),

        adminGetDashboard: () =>
            callCpp("cpp_adminGetDashboard"),

        adminAddMovie: (
            title,
            price,
            duration,
            showTime
        ) =>
            callCpp(
                "cpp_adminAddMovie",
                title,
                String(price),
                String(duration),
                showTime
            ),

        adminEditMovie: (
            id,
            title,
            price,
            duration,
            showTime
        ) =>
            callCpp(
                "cpp_adminEditMovie",
                String(id),
                title,
                String(price),
                String(duration),
                showTime
            ),

        adminDeleteMovie: id =>
            callCpp(
                "cpp_adminDeleteMovie",
                String(id)
            ),

        adminSaveMoviePoster: (
            title,
            fileName,
            base64Data
        ) =>
            callCpp(
                "cpp_adminSaveMoviePoster",
                title,
                fileName,
                base64Data
            ),

        adminAddAdmin: (
            username,
            email,
            password
        ) =>
            callCpp(
                "cpp_adminAddAdmin",
                username,
                email,
                password
            )
    };

    // =====================================================
    // 5. NAVIGATION BAR
    // =====================================================

    async function enhanceNavbar() {
        const navList = document.querySelector(
            ".CONTAINER .list"
        );

        if (!navList) return;

        const links = Array.from(
            navList.querySelectorAll("a")
        );

        // ADD ADMIN LINK

        const hasAdminLink = links.some(a =>
            (a.getAttribute("href") || "")
                .toLowerCase()
                .includes("admin.html")
        );

        if (!hasAdminLink) {
            const li = document.createElement("li");
            const a = document.createElement("a");

            a.href = prefix + "Admin.html";
            a.textContent = "Admin";

            if (
                window.location.pathname
                    .toLowerCase()
                    .endsWith("admin.html")
            ) {
                a.classList.add("Red_Text");
            }

            li.appendChild(a);
            navList.appendChild(li);
        }

        // USER SESSION

        const session =
            await window.CineBookAPI.getCurrentUser();

        const userLink = Array.from(
            navList.querySelectorAll("a")
        ).find(a => {
            const href = (
                a.getAttribute("href") || ""
            ).toLowerCase();

            return (
                href.endsWith("user.html") ||
                href.endsWith("profile.html")
            );
        });

        const isLoggedIn = !!(
            session &&
            session.loggedIn &&
            session.user
        );

        if (userLink) {
            if (isLoggedIn) {
                userLink.href = prefix + "Profile.html";

                userLink.textContent =
                    session.user.username || "Profile";
            } else {
                userLink.href = prefix + "User.html";
                userLink.textContent = "Login";
            }
        }

        // SIGN UP LINK

        const hasSignUpLink = Array.from(
            navList.querySelectorAll("a")
        ).some(a =>
            (a.getAttribute("href") || "")
                .toLowerCase()
                .includes("register.html")
          if (!isLoggedIn && !hasSignUpLink) {
            const li = document.createElement("li");
            const a = document.createElement("a");

            a.href = prefix + "Register.html";
            a.textContent = "Sign Up";

            if (
                window.location.pathname
                    .toLowerCase()
                    .endsWith("register.html")
            ) {
                a.classList.add("Red_Text");
            }

            li.appendChild(a);

            if (userLink && userLink.parentElement) {
                userLink.parentElement.after(li);
            } else {
                navList.appendChild(li);
            }
        }
    }

    // =====================================================
    // 6. MOVIE BOOKING PAGE
    // =====================================================

    window.initMovieBookingPage = async function (options) {
        const opts = options || {};

        const titleEl = document.querySelector(
            ".Details_Info h2"
        );

        let movieName =
            opts.movieName ||
            (titleEl ? titleEl.textContent.trim() : "");

        let ticketPrice = 5.0;
        let defaultShowTime = "";

        // LOAD MOVIE INFORMATION FROM C++

        if (movieName && hasCppBridge()) {
            const res =
                await window.CineBookAPI.getMovieByTitle(
                    movieName
                );

            if (res && res.ok && res.movie) {
                movieName = res.movie.title;

                ticketPrice =
                    Number(res.movie.price) || 5.0;

                defaultShowTime =
                    res.movie.showTime || "";

                if (titleEl) {
                    titleEl.textContent = movieName;
                }
            }
        }

        // SEAT COUNT AND TOTAL PRICE

        const seatCountEl =
            document.getElementById("seatCount");

        const totalPriceEl =
            document.getElementById("totalPrice");

        if (
            seatCountEl &&
            !document.getElementById("unitPriceBadge")
        ) {
            const p = document.createElement("p");

            p.id = "unitPriceBadge";

            p.style.cssText =
                "color:#ccc;font-size:15px;" +
                "margin:0 0 8px 0;";

            p.textContent =
                "Ticket Price: $" +
                ticketPrice.toFixed(2) +
                " / seat";

            seatCountEl.parentNode.insertBefore(
                p,
                seatCountEl
            );
        }

        // SHOWTIME BUTTONS

        const timeContainer =
            document.querySelector(".Show_Time");

        const timeButtons = Array.from(
            document.querySelectorAll(".Time")
        );

        if (defaultShowTime && timeContainer) {
            const exists = timeButtons.some(
                button =>
                    button.textContent
                        .trim()
                        .toLowerCase() ===
                    defaultShowTime.toLowerCase()
            );

            if (!exists) {
                const button =
                    document.createElement("button");

                button.className = "Time";
                button.textContent = defaultShowTime;

                timeContainer.appendChild(button);
                timeButtons.push(button);
            }
        }

        // SEAT BUTTONS

        const seatButtons = Array.from(
            document.querySelectorAll(".seat")
        );

        function updateTotals() {
            const selected = document.querySelectorAll(
                ".seat.selected"
            );

            if (seatCountEl) {
                seatCountEl.textContent =
                    "Selected Seats: " +
                    selected.length;
            }

            if (totalPriceEl) {
                totalPriceEl.textContent =
                    "Total: $" +
                    (
                        selected.length * ticketPrice
                    ).toFixed(2);
            }
        }

        // REFRESH BOOKED SEATS

        async function refreshSeatsForShowtime(showTime) {
            seatButtons.forEach(seat => {
                seat.classList.remove(
                    "booked",
                    "selected"
                );

                seat.disabled = false;
            });

            if (movieName) {
                const res =
                    await window.CineBookAPI.getBookedSeats(
                        movieName,
                        showTime
                    );

                if (
                    res &&
                    res.ok &&
                    Array.isArray(res.seats)
                ) {
                    const bookedSet = new Set(
                        res.seats.map(seat =>
                            String(seat)
                                .trim()
                                .toUpperCase()
                        )
                    );

                    seatButtons.forEach(seat => {
                        const seatName =
                            seat.textContent
                                .trim()
                                .toUpperCase();

                        if (bookedSet.has(seatName)) {
                            seat.classList.add("booked");
                            seat.disabled = true;
                        }
                    });
                }
            }

            updateTotals();
        }

        // SHOWTIME SELECTION

        timeButtons.forEach(button => {
            button.removeAttribute("onclick");

            button.addEventListener(
                "click",
                async () => {
                    timeButtons.forEach(b =>
                        b.classList.remove("active")
                    );

                    button.classList.add("active");

                    await refreshSeatsForShowtime(
                        button.textContent.trim()
                    );
                }
            );
        });

        // SEAT SELECTION

        seatButtons.forEach(seat => {
            seat.addEventListener("click", () => {
                if (
                    seat.disabled ||
                    seat.classList.contains("booked")
                ) {
                    return;
                }

                seat.classList.toggle("selected");
                updateTotals();
            });
        });

        // =================================================
        // 7. BOOK NOW BUTTON
        // =================================================

        const bookBtn =
            document.querySelector(".Book_Btn");

        if (bookBtn) {
            bookBtn.removeAttribute("onclick");

            bookBtn.addEventListener(
                "click",
                async () => {
                    const activeTime =
                        document.querySelector(
                            ".Time.active"
                        );

                    const selectedSeats = Array.from(
                        document.querySelectorAll(
                            ".seat.selected"
                        )
                    );

                    if (!activeTime) {
                        alert(
                            "Please select a show time."
                        );
                        return;
                    }

                    if (selectedSeats.length === 0) {
                        alert(
                            "Please select at least one seat."
                        );
                        return;
                    }

                    const seatNames = selectedSeats.map(
                        seat => seat.textContent.trim()
                    );

                    const showTime =
                        activeTime.textContent.trim();

                    // USE C++ OR BROWSER STORAGE

                    const res =
                        await window.CineBookAPI.bookTickets(
                            movieName,
                            showTime,
                            seatNames
                        );

                    if (!res || !res.ok) {
                        alert(
                            res && res.message
                                ? res.message
                                : "Booking failed."
                        );

                        if (res && res.needLogin) {
                            window.location.href =
                                prefix + "User.html";
                        }

                        await refreshSeatsForShowtime(
                            showTime
                        );

                        return;
                    }

                    // MARK SEATS AS BOOKED

                    selectedSeats.forEach(seat => {
                        seat.classList.remove("selected");
                        seat.classList.add("booked");
                        seat.disabled = true;
                    });

                    updateTotals();

                    // CONFIRMATION MESSAGE

                    const storageMessage =
                        hasCppBridge()
                            ? "Booking Confirmed & Saved to CSV!\n\n"
                            : "Booking Confirmed & Saved in Browser!\n\n";

                    alert(
                        storageMessage +
                        "Booking ID: " +
                        res.bookID +
                        "\n" +
                        "Movie: " +
                        res.movie +
                        "\n" +
                        "Show Time: " +
                        res.showTime +
                        "\n" +
                        "Seats: " +
                        String(res.seats).replace(
                            /;/g,
                            ", "
                        ) +
                        "\n" +
                        "Total Paid: $" +
                        Number(res.total).toFixed(2)
                    );

                    // Desktop: open profile
                    // Website: remain on booking page

                    if (hasCppBridge()) {
                        window.location.href =
                            prefix + "Profile.html";
                    } else {
                        await refreshSeatsForShowtime(
                            showTime
                        );
                    }
                }
            );
        }

        // =================================================
        // 8. INITIAL SHOWTIME
        // =================================================

        const initialBtn =
            timeButtons.find(
                button =>
                    defaultShowTime &&
                    button.textContent
                        .trim()
                        .toLowerCase() ===
                    defaultShowTime.toLowerCase()
            ) || timeButtons[0];

        if (initialBtn) {
            initialBtn.classList.add("active");

            await refreshSeatsForShowtime(
                initialBtn.textContent.trim()
            );
        } else {
            await refreshSeatsForShowtime("");
        }
    };

    // =====================================================
    // 9. INITIALIZE NAVIGATION
    // =====================================================

    if (document.readyState === "loading") {
        document.addEventListener(
            "DOMContentLoaded",
            enhanceNavbar
        );
    } else {
        enhanceNavbar();
    }

})();