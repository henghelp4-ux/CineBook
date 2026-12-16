// CINEBOOK WebView C++ <-> HTML Bridge
// Connects all GUI pages to C++ backend & data/*.csv files

(function () {
    const isInSubfolder = window.location.pathname.replace(/\\/g, "/").includes("/Movie/");
    const prefix = isInSubfolder ? "../" : "";

    function hasCppBridge() {
        return typeof window.cpp_getCurrentUser === "function";
    }

    async function callCpp(fnName, ...args) {
        if (typeof window[fnName] !== "function") {
            return {
                ok: false,
                message: "C++ backend is not connected. Please launch the app using cinebook_gui.exe."
            };
        }
        try {
            return await window[fnName](...args);
        } catch (err) {
            return { ok: false, message: "Backend error: " + (err && err.message ? err.message : String(err)) };
        }
    }

    window.CineBookAPI = {
        prefix,
        hasCppBridge,
        getCurrentUser: () => callCpp("cpp_getCurrentUser"),
        loginUser: (email, password) => callCpp("cpp_loginUser", email, password),
        registerUser: (fullName, age, phone, email, username, password) =>
            callCpp("cpp_registerUser", fullName, String(age), phone, email, username, password),
        logoutUser: () => callCpp("cpp_logoutUser"),

        getMovies: () => callCpp("cpp_getMovies"),
        getMovieByTitle: (title) => callCpp("cpp_getMovieByTitle", title),

        getBookedSeats: (movie, showTime) => callCpp("cpp_getBookedSeats", movie, showTime || ""),
        bookTickets: (movie, showTime, seatsArr) =>
            callCpp("cpp_bookTickets", movie, showTime, Array.isArray(seatsArr) ? seatsArr.join(";") : String(seatsArr)),
        getUserBookings: () => callCpp("cpp_getUserBookings"),
        cancelBooking: (bookID) => callCpp("cpp_cancelBooking", bookID),
        clearUserBookings: () => callCpp("cpp_clearUserBookings"),

        submitContact: (name, email, message) => callCpp("cpp_submitContact", name, email, message),

        getCurrentAdmin: () => callCpp("cpp_getCurrentAdmin"),
        adminLogin: (email, password) => callCpp("cpp_adminLogin", email, password),
        adminLogout: () => callCpp("cpp_adminLogout"),
        adminGetDashboard: () => callCpp("cpp_adminGetDashboard"),
        adminAddMovie: (title, price, duration, showTime) =>
            callCpp("cpp_adminAddMovie", title, String(price), String(duration), showTime),
        adminEditMovie: (id, title, price, duration, showTime) =>
            callCpp("cpp_adminEditMovie", String(id), title, String(price), String(duration), showTime),
        adminDeleteMovie: (id) => callCpp("cpp_adminDeleteMovie", String(id)),
        adminSaveMoviePoster: (title, fileName, base64Data) =>
            callCpp("cpp_adminSaveMoviePoster", title, fileName, base64Data),
        adminAddAdmin: (username, email, password) =>
            callCpp("cpp_adminAddAdmin", username, email, password)
    };

    // Enhance navigation bar on every page: add Admin link + sync User link
    async function enhanceNavbar() {
        const navList = document.querySelector(".CONTAINER .list");
        if (!navList) return;

        // Add Admin link if missing
        const hasAdminLink = Array.from(navList.querySelectorAll("a")).some(a =>
            (a.getAttribute("href") || "").toLowerCase().includes("admin.html")
        );
        if (!hasAdminLink) {
            const li = document.createElement("li");
            const a = document.createElement("a");
            a.href = prefix + "Admin.html";
            a.textContent = "Admin";
            if (window.location.pathname.toLowerCase().endsWith("admin.html")) {
                a.classList.add("Red_Text");
            }
            li.appendChild(a);
            navList.appendChild(li);
        }

        // Update User/Login link and show Sign Up link when logged out
        const session = hasCppBridge() ? await window.CineBookAPI.getCurrentUser() : { loggedIn: false };
        const userLink = Array.from(navList.querySelectorAll("a")).find(a => {
            const href = (a.getAttribute("href") || "").toLowerCase();
            return href.endsWith("user.html") || href.endsWith("profile.html");
        });
        const isLoggedIn = !!(session && session.loggedIn && session.user);

        if (userLink) {
            if (isLoggedIn) {
                userLink.href = prefix + "Profile.html";
                userLink.textContent = session.user.username || "Profile";
            } else {
                userLink.href = prefix + "User.html";
                userLink.textContent = "Login";
            }
        }

        const hasSignUpLink = Array.from(navList.querySelectorAll("a")).some(a =>
            (a.getAttribute("href") || "").toLowerCase().includes("register.html")
        );
        if (!isLoggedIn && !hasSignUpLink) {
            const li = document.createElement("li");
            const a = document.createElement("a");
            a.href = prefix + "Register.html";
            a.textContent = "Sign Up";
            if (window.location.pathname.toLowerCase().endsWith("register.html")) {
                a.classList.add("Red_Text");
            }
            li.appendChild(a);
            if (userLink && userLink.parentElement && userLink.parentElement.nextSibling) {
                navList.insertBefore(li, userLink.parentElement.nextSibling);
            } else {
                navList.appendChild(li);
            }
        }
    }

    // Shared controller for Movie/*.html and Bookings.html
    window.initMovieBookingPage = async function (options) {
        const opts = options || {};
        const titleEl = document.querySelector(".Details_Info h2");
        let movieName = opts.movieName || (titleEl ? titleEl.textContent.trim() : "");
        let ticketPrice = 5.0;

        // Fetch movie metadata (price, showTime, duration) from data/movies.csv
        let defaultShowTime = "";
        if (movieName && hasCppBridge()) {
            const res = await window.CineBookAPI.getMovieByTitle(movieName);
            if (res && res.ok && res.movie) {
                movieName = res.movie.title;
                ticketPrice = Number(res.movie.price) || 5.0;
                defaultShowTime = res.movie.showTime || "";
                if (titleEl) titleEl.textContent = movieName;
            }
        }

        // Show unit price next to seatCount if not already displayed
        const seatCountEl = document.getElementById("seatCount");
        const totalPriceEl = document.getElementById("totalPrice");
        if (seatCountEl && !document.getElementById("unitPriceBadge")) {
            const p = document.createElement("p");
            p.id = "unitPriceBadge";
            p.style.cssText = "color:#ccc;font-size:15px;margin:0 0 8px 0;";
            p.textContent = "Ticket Price: $" + ticketPrice.toFixed(2) + " / seat";
            seatCountEl.parentNode.insertBefore(p, seatCountEl);
        }

        const timeContainer = document.querySelector(".Show_Time");
        let timeButtons = Array.from(document.querySelectorAll(".Time"));

        // If the CSV showtime isn't among the static buttons, add it!
        if (defaultShowTime && timeContainer) {
            const exists = timeButtons.some(b => b.textContent.trim().toLowerCase() === defaultShowTime.toLowerCase());
            if (!exists) {
                const btn = document.createElement("button");
                btn.className = "Time";
                btn.textContent = defaultShowTime;
                timeContainer.appendChild(btn);
                timeButtons.push(btn);
            }
        }

        const seatButtons = Array.from(document.querySelectorAll(".seat"));

        function updateTotals() {
            const selected = document.querySelectorAll(".seat.selected");
            if (seatCountEl) seatCountEl.textContent = "Selected Seats: " + selected.length;
            if (totalPriceEl) totalPriceEl.textContent = "Total: $" + (selected.length * ticketPrice).toFixed(2);
        }

        async function refreshSeatsForShowtime(showTime) {
            // Reset all seats first
            seatButtons.forEach(seat => {
                seat.classList.remove("booked", "selected");
                seat.disabled = false;
            });

            if (hasCppBridge() && movieName) {
                const res = await window.CineBookAPI.getBookedSeats(movieName, showTime);
                if (res && res.ok && Array.isArray(res.seats)) {
                    const bookedSet = new Set(res.seats.map(s => s.trim().toUpperCase()));
                    seatButtons.forEach(seat => {
                        if (bookedSet.has(seat.textContent.trim().toUpperCase())) {
                            seat.classList.add("booked");
                            seat.disabled = true;
                        }
                    });
                }
            }
            updateTotals();
        }

        // Cleanly wire showtime buttons (remove conflicting inline onclick)
        timeButtons.forEach(btn => {
            btn.removeAttribute("onclick");
            btn.addEventListener("click", async () => {
                timeButtons.forEach(b => b.classList.remove("active"));
                btn.classList.add("active");
                await refreshSeatsForShowtime(btn.textContent.trim());
            });
        });

        // Cleanly wire seat buttons
        seatButtons.forEach(seat => {
            seat.addEventListener("click", () => {
                if (seat.classList.contains("booked")) return;
                seat.classList.toggle("selected");
                updateTotals();
            });
        });

        // Wire Book Now button
        const bookBtn = document.querySelector(".Book_Btn");
        if (bookBtn) {
            bookBtn.removeAttribute("onclick");
            bookBtn.addEventListener("click", async () => {
                const activeTime = document.querySelector(".Time.active");
                const selectedSeats = Array.from(document.querySelectorAll(".seat.selected"));

                if (!activeTime) {
                    alert("Please select a show time.");
                    return;
                }
                if (selectedSeats.length === 0) {
                    alert("Please select at least one seat.");
                    return;
                }

                const seatNames = selectedSeats.map(s => s.textContent.trim());
                const showTime = activeTime.textContent.trim();

                const res = await window.CineBookAPI.bookTickets(movieName, showTime, seatNames);
                if (!res || !res.ok) {
                    alert(res && res.message ? res.message : "Booking failed.");
                    if (res && res.needLogin) {
                        window.location.href = prefix + "User.html";
                    }
                    return;
                }

                selectedSeats.forEach(seat => {
                    seat.classList.remove("selected");
                    seat.classList.add("booked");
                    seat.disabled = true;
                });
                updateTotals();

                alert(
                    "Booking Confirmed & Saved to CSV!\n\n" +
                    "Booking ID: " + res.bookID + "\n" +
                    "Movie: " + res.movie + "\n" +
                    "Show Time: " + res.showTime + "\n" +
                    "Seats: " + res.seats.replace(/;/g, ", ") + "\n" +
                    "Total Paid: $" + Number(res.total).toFixed(2)
                );

                window.location.href = prefix + "Profile.html";
            });
        }

        // Auto-select default showtime or first button
        const initialBtn =
            timeButtons.find(b => defaultShowTime && b.textContent.trim().toLowerCase() === defaultShowTime.toLowerCase()) ||
            timeButtons[0];
        if (initialBtn) {
            initialBtn.classList.add("active");
            await refreshSeatsForShowtime(initialBtn.textContent.trim());
        } else {
            await refreshSeatsForShowtime("");
        }
    };

    document.addEventListener("DOMContentLoaded", enhanceNavbar);
})();
