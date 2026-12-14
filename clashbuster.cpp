// ClashBuster - Starter Skeleton (Group 4)
// Ye file abhi chalti hai, menu ready hai.
// Har member sirf apne functions ke andar ka code likhega.
// Submit se pehle ye instruction comments hata dena.

#include <iostream>
#include <string>
#include <fstream>
#include <iomanip>
using namespace std;

struct Booking {
    string room;
    string teacher;
    int day, start, end;
};

// ---------- Frozen prototypes (ye change nahi honge) ----------
// Member 1: Core / Clash Engine
bool timesOverlap(int s1, int e1, int s2, int e2);
bool hasClash(Booking* list, int n, Booking& req);
bool clashesWithTimetable(Booking* table, int tcount, Booking& req);
void printBooking(Booking& b);
// Member 2: Booking Operations
bool isValid(Booking& req, string rooms[], int rcount);
void addBooking(Booking* list, int& n, int capacity);
void cancelBooking(Booking* list, int& n);
void showAllBookings(Booking* list, int n);
// Member 3: Search & Free Rooms
void searchByTeacher(Booking* list, int n);
void searchByRoom(Booking* list, int n);
void showFreeRooms(Booking* list, int n, Booking* table, int tcount, string rooms[], int rcount);
// Member 4: Files + main
void saveToFile(Booking* list, int n);
int loadFromFile(Booking* list, int capacity);
void loadTimetable(Booking* table, int& tcount);
void growArray(Booking*& list, int& capacity);

// ================= MEMBER 1: Muhammad Saad Raza =================
bool timesOverlap(int s1, int e1, int s2, int e2){
    if(s1 < e2 && s2 < e1){
        return true;
    }
    return false;
}

bool hasClash(Booking* list, int n, Booking& req){
    for(int i = 0; i < n; i++){
        if(list[i].day == req.day){
            if(list[i].room == req.room || list[i].teacher == req.teacher){
                if(timesOverlap(list[i].start, list[i].end, req.start, req.end)){
                    return true;
                }
            }
        }
    }
    return false;
}

bool clashesWithTimetable(Booking* table, int tcount, Booking& req){
    return hasClash(table, tcount, req);
}

void printBooking(Booking& b){
    string days[] = {"", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday"};
    cout << "Room: " << b.room << " | Teacher: " << b.teacher << " | Day: ";
    if(b.day >= 1 && b.day <= 5){
        cout << days[b.day];
    }
    else{
        cout << b.day;
    }
    cout << " | Time: " << b.start << " - " << b.end << endl;
}

// ================= MEMBER 2 =================
bool isValid(Booking& req, string rooms[], int rcount){
    // TODO Member 2: day 1-5, start < end, room list me ho
    return true;
}
void addBooking(Booking* list, int& n, int capacity){
    // TODO Member 2: input lo, isValid + hasClash check, phir list[n]=req, n++
    cout << "Member 2 ka kaam baqi hai (addBooking)" << endl;
}
void cancelBooking(Booking* list, int& n){
    // TODO Member 2: number lo, peeche shift karo, n--
    cout << "Member 2 ka kaam baqi hai (cancelBooking)" << endl;
}
void showAllBookings(Booking* list, int n){
    // TODO Member 2: n==0 par message, warna printBooking har aik par
    if(n == 0){
        cout << "Koi booking nahi hai." << endl;
        return;
    }
    for(int i = 0; i < n; i++){
        cout << i + 1 << ". ";
        printBooking(list[i]);
    }
}

// ================= MEMBER 3 =================
void searchByTeacher(Booking* list, int n){
    // TODO Member 3: naam lo, match wali bookings print karo
    cout << "Member 3 ka kaam baqi hai (searchByTeacher)" << endl;
}
void searchByRoom(Booking* list, int n){
    // TODO Member 3: room lo, match wali bookings print karo
    cout << "Member 3 ka kaam baqi hai (searchByRoom)" << endl;
}
void showFreeRooms(Booking* list, int n, Booking* table, int tcount, string rooms[], int rcount){
    // TODO Member 3: har room ke liye dummy Booking bana kar hasClash check karo
    cout << "Member 3 ka kaam baqi hai (showFreeRooms)" << endl;
}

// ================= MEMBER 4 =================
void saveToFile(Booking* list, int n){
    // TODO Member 4: ofstream "bookings.txt", har booking aik line
}
int loadFromFile(Booking* list, int capacity){
    // TODO Member 4: ifstream se parho, tadaad return karo
    return 0;
}
void loadTimetable(Booking* table, int& tcount){
    // TODO Member 4: "timetable.txt" se regular classes parho
    tcount = 0;
}
void growArray(Booking*& list, int& capacity){
    // TODO Member 4: capacity dugni, new array, copy, delete[] purana
}

// ================= main (Member 4) =================
int main(){
    string rooms[] = {"R-101", "R-102", "R-103", "R-104", "R-105"};
    int rcount = 5;
    int capacity = 10;
    Booking* list = new Booking[capacity];
    int n = loadFromFile(list, capacity);
    Booking table[50];
    int tcount = 0;
    loadTimetable(table, tcount);

    int choice = 0;
    while(choice != 7){
        cout << endl << "===== ClashBuster =====" << endl;
        cout << "1. Booking karo" << endl;
        cout << "2. Saari bookings dekho" << endl;
        cout << "3. Booking cancel karo" << endl;
        cout << "4. Teacher se search" << endl;
        cout << "5. Room se search" << endl;
        cout << "6. Free rooms dekho" << endl;
        cout << "7. Exit" << endl;
        cout << "Choice: ";
        cin >> choice;
        if(choice == 1){
            if(n == capacity) growArray(list, capacity);
            addBooking(list, n, capacity);
            saveToFile(list, n);
        }
        else if(choice == 2) showAllBookings(list, n);
        else if(choice == 3){
            cancelBooking(list, n);
            saveToFile(list, n);
        }
        else if(choice == 4) searchByTeacher(list, n);
        else if(choice == 5) searchByRoom(list, n);
        else if(choice == 6) showFreeRooms(list, n, table, tcount, rooms, rcount);
        else if(choice != 7) cout << "Ghalat choice, 1 se 7 tak likho." << endl;
    }
    delete[] list;
    cout << "Allah Hafiz!" << endl;
    return 0;
}
