#include <iostream>
#include <string>
#include <limits>
using namespace std;

struct Booking {
    string room;
    string teacher;
    string subject;
    string day; // Monday, Tuesday, Wednesday, Thursday, Friday
    int start;
    int end;
};

int getInt(string msg) {
    int x;
    while (true) {
        cout << msg;
        if (cin >> x) {
            return x;
        }
        cout << "Invalid input! Please enter a number." << endl;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string getDay() {
    string d;
    while (true) {
        cout << "Enter day (Monday, Tuesday, Wednesday, Thursday, Friday): ";
        cin >> d;
        if (d == "Monday" || d == "Tuesday" || d == "Wednesday" || d == "Thursday" || d == "Friday") {
            return d;
        }
        cout << "Invalid day! Please enter a valid day." << endl;
    }
}

void showFreeRooms(Booking* list, int n, string day, int start, int end) {
    string rooms[14] = {"6102", "6108", "6110", "6111", "6112", "6113", "6002", "6215", "6216", "6311", "6312", "6324", "7215", "7408"};
    bool anyFree = false;
    cout << "Free Rooms at given time: " << endl;
    for (int i = 0; i < 14; i++) {
        bool isBusy = false;
        for (int j = 0; j < n; j++) {
            if (list[j].room == rooms[i] && list[j].day == day) {
                if (start < list[j].end && list[j].start < end) {
                    isBusy = true;
                    break;
                }
            }
        }
        if (!isBusy) {
            cout << rooms[i] << endl;
            anyFree = true;
        }
    }
    if (!anyFree) cout << "No free rooms at this time." << endl;
}

string suggestRoom(Booking* list, int n, string day, int start, int end) {
    string rooms[14] = {"6102", "6108", "6110", "6111", "6112", "6113", "6002", "6215", "6216", "6311", "6312", "6324", "7215", "7408"};
    for (int i = 0; i < 14; i++) {
        bool isBusy = false;
        for (int j = 0; j < n; j++) {
            if (list[j].room == rooms[i] && list[j].day == day) {
                if (start < list[j].end && list[j].start < end) {
                    isBusy = true;
                    break;
                }
            }
        }
        if (!isBusy) {
            return rooms[i];
        }
    }
    return "No free rooms available";
}

void showRoomSchedule(Booking* list, int n, string room) {
    bool found = false;
    cout << "Schedule for Room " << room << ":" << endl;
    for (int i = 0; i < n; i++) {
        if (list[i].room == room) {
            cout << list[i].day << " | " << list[i].start << "-" << list[i].end
                 << " | " << list[i].teacher << " | " << list[i].subject << endl;
            found = true;
        }
    }
    if (!found) cout << "No bookings found for this room." << endl;
}

bool isTeacherBusy(Booking* list, int n, string teacher, string day, int start, int end) {
    for (int i = 0; i < n; i++) {
        if (list[i].teacher == teacher && list[i].day == day) {
            if (start < list[i].end && list[i].start < end) {
                return true;
            }
        }
    }
    return false;
}

int main() {
    Booking list[300];
    int n = 0;

    
    list[n++] = {"6110", "Alishba Qazi", "Applied Physics", "Monday", 1040, 1130 };
    list[n++] = {"6110", "Bilal Sarwar", "Discrete Structures", "Monday", 1140, 1230};
    list[n++] = {"6102", "Adnan Jelani", "ICT Lab", "Wednesday", 830, 1100};
    list[n++] = {"6111", "Momina Naz", "Data Structures", "Tuesday", 1240, 1330};
    list[n++] = {"6215", "Mudassir", "DDL Lab", "Thursday", 1100, 1330};
    list[n++] = {"6324", "Sana", "Calculus", "Friday", 940, 1030};
    list[n++] = {"6102", "Umar", "VLSI Lab", "Thursday", 1100, 1330};
    list[n++] = {"7408", "Sara", "Engineering Drawing", "Monday", 1100, 1330};

    int choice;
    do {
        cout << "\n===== Make-Up Classes Management System =====\n";
        cout << "1. Book a Room\n";
        cout << "2. Find Free Rooms\n";
        cout << "3. Check Room Schedule\n";
        cout << "4. Exit\n";
        choice = getInt("Enter choice: ");

        if (choice == 1) {
            string teacher, subject, day;
            int start, end;

            cout << "Enter teacher name: ";
            cin.ignore();
            getline(cin, teacher);
            cout << "Enter subject: ";
            getline(cin, subject);
            day = getDay();
            start = getInt("Enter start time (e.g 940): ");
            end = getInt("Enter end time (e.g 1030): ");

            if (isTeacherBusy(list, n, teacher, day, start, end)) {
                cout << "Teacher is busy at this time. Please select a different time." << endl;
            } else {
                string room = suggestRoom(list, n, day, start, end);
                if (room != "No free rooms available") {
                    list[n++] = {room, teacher, subject, day, start, end};
                    cout << "Room booked successfully! Room number: " << room << endl;
                } else {
                    cout << "No free rooms available at this time." << endl;
                }
            }
        }
        else if (choice == 2) {
            string day = getDay();
            int start = getInt("Enter start time (e.g 940): ");
            int end = getInt("Enter end time (e.g 1030): ");
            showFreeRooms(list, n, day, start, end);
        }
        else if (choice == 3) {
            string room;
            cout << "Enter room number: ";
            cin >> room;
            showRoomSchedule(list, n, room);
        }
        else if (choice == 4) {
            cout << "Exiting... Allah Hafiz!" << endl;
        }
        else {
            cout << "Invalid choice! 1 se 4 tak likho." << endl;
        }
    } while (choice != 4);
    return 0;
}
