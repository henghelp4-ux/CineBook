CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude -Iinclude/user -Iinclude/admin
GUI_CXXFLAGS = $(CXXFLAGS) -Iwebview-master/core/include -Iwebview-master/compatibility/mingw/include -Iinclude/webview2
GUI_LDFLAGS = -mwindows -lole32 -lcomctl32 -loleaut32 -luuid -lgdi32 -lshlwapi -lversion -ladvapi32 -lshell32 -luser32

COMMON_SRCS = src/userSrc/Movie.cpp \
              src/userSrc/Auditorium.cpp \
              src/userSrc/SeatStack.cpp \
              src/userSrc/Ticket.cpp \
              src/userSrc/UserAccount.cpp \
              src/userSrc/BookingCSV.cpp \
              src/adminSrc/Admin.cpp \
              src/adminSrc/BookingReport.cpp

HDRS = $(wildcard include/*.h include/user/*.h include/admin/*.h)

GUI_TARGET = cinebook_gui.exe
CLI_TARGET = cinebook.exe

all: $(GUI_TARGET)

gui: $(GUI_TARGET)

console: $(CLI_TARGET)

$(GUI_TARGET): gui_main.cpp $(COMMON_SRCS) $(HDRS)
	$(CXX) $(GUI_CXXFLAGS) gui_main.cpp $(COMMON_SRCS) -o $(GUI_TARGET) $(GUI_LDFLAGS)

$(CLI_TARGET): main.cpp $(COMMON_SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) main.cpp $(COMMON_SRCS) -o $(CLI_TARGET)

run: $(GUI_TARGET)
	./$(GUI_TARGET)

run-console: $(CLI_TARGET)
	./$(CLI_TARGET)

clean:
	rm -f $(GUI_TARGET) $(CLI_TARGET) cinebook *.o src/userSrc/*.o src/adminSrc/*.o

.PHONY: all gui console run run-console clean
