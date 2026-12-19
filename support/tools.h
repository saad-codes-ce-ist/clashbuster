#pragma once
// Optional operating-system details are kept out of the scheduling algorithm.
// A short lock lets the browser and terminal safely share one local file.
#include <cstdio>
#include <string>
#ifdef __wasm__
// File mode uses the browser's storage. The page holds the write lock.
std::string webBookings, deviceDay;
bool takeLock() { return true; }
void releaseLock() {}
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#include <shellapi.h>
HANDLE lockFile = INVALID_HANDLE_VALUE;
bool takeLock() {
    lockFile = CreateFileA("data/.lock", GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    return lockFile != INVALID_HANDLE_VALUE;
}
void releaseLock() { CloseHandle(lockFile); }
bool replaceFile(const char* tmp, const char* dest) {
    return MoveFileExA(tmp,dest,MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)!=0;
}
// A double-click or an absolute path in PowerShell should both find data/.
void useProjectFolder() {
    wchar_t path[32768];
    DWORD size=GetModuleFileNameW(nullptr,path,32768);
    if (size==0 || size>=32768) return;
    std::wstring folder(path);
    folder=folder.substr(0,folder.find_last_of(L"\\/"));
    if (GetFileAttributesW((folder+L"\\data\\timetable.txt").c_str())!=INVALID_FILE_ATTRIBUTES)
        SetCurrentDirectoryW(folder.c_str());
}
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
int lockFile = -1;
bool takeLock() {
    lockFile = open("data/.lock", O_WRONLY | O_CREAT,0600);
    if (lockFile < 0) return false;
    if (flock(lockFile,LOCK_EX | LOCK_NB)==0) return true;
    close(lockFile);
    return false;
}
void releaseLock() { close(lockFile); }
bool replaceFile(const char* tmp, const char* dest) { return std::rename(tmp,dest)==0; }
void useProjectFolder() {}
#endif

#include <string>
using namespace std;

// A date is the number of days since Monday, 5 October 2026.
// This makes "same time next week" just date + 7.
const string days[] = {"Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"};
const int OPEN = 8 * 60 + 30, CLOSE = 16 * 60;

int number(string s) {
    if (s.empty() || s.size() > 8) return -1;
    int n = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return -1;
        n = n * 10 + (c - '0');
    }
    return n;
}

string two(int n) {
    if (n < 10) return "0" + to_string(n);
    return to_string(n);
}

int minutesOf(string s) {
    // Accept 8:30, 08:30 or 0830.
    if (s.size() == 4 && s[1] == ':') s = "0" + s;
    if (s.size() == 5 && s[2] == ':') s.erase(2,1);
    if (s.size() != 4) return -1;
    int h = number(s.substr(0,2)), m = number(s.substr(2,2));
    if (h < 0 || h > 23 || m < 0 || m > 59) return -1;
    return h * 60 + m;
}

string clockText(int t) {
    return two(t / 60) + ":" + two(t % 60);
}

bool leap(int year) {
    return year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
}

int monthLength(int y, int m) {
    int lengths[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    if (m == 2 && leap(y)) return 29;
    return lengths[m];
}

// January 1 is 277 days before October 5 in 2026.
int dateNumber(string s) {
    if (s.size()!=10 || s[4]!='-' || s[7]!='-') return -1;
    int y=number(s.substr(0,4)), m=number(s.substr(5,2)), d=number(s.substr(8,2));
    if (y < 2026 || y > 2099 || m < 1 || m > 12) return -1;
    if (d < 1 || d > monthLength(y,m)) return -1;
    int n = d - 1 - 277;
    for (int i=2026; i<y; i++) n += 365 + leap(i);
    for (int i=1; i<m; i++) n += monthLength(y,i);
    if (n < 0) return -1;
    return n;
}

string dateText(int date) {
    int y=2026, m=1, n=date+277;
    while (n >= 365 + leap(y)) {
        n -= 365 + leap(y);
        y++;
    }
    while (n >= monthLength(y,m)) {
        n -= monthLength(y,m);
        m++;
    }
    return to_string(y)+"-"+two(m)+"-"+two(n+1);
}

#include <iostream>
#include <fstream>
#include <sstream>
#include <cctype>
#include <cerrno>
#include <iomanip>
#include <cstdlib>

struct Room {
    string id, type, name, location;
    bool bookable;
};

struct Slot {
    string room, teacher, section, subject, code;
    int start = -1, finish = -1;     // minutes since midnight
    int day = -1;                    // 0 = Monday, 4 = Friday
    int date = -1, weeks = 1;        // first date and number of meetings
    int id = 0;                      // 0 means a regular timetable entry
};

const int MAX_ROOMS=64, MAX_PEOPLE=200, MAX_CLASSES=600, MAX_BOOKINGS=1000;
Room rooms[MAX_ROOMS];
string teachers[MAX_PEOPLE], sections[MAX_PEOPLE];
Slot timetable[MAX_CLASSES], bookings[MAX_BOOKINGS];
int roomCount=0, teacherCount=0, sectionCount=0, classCount=0, bookingCount=0, nextId=1;

string lowerText(string s) {
    for (char &c : s) c = char(tolower((unsigned char)c));
    return s;
}

int positionOf(const string list[], int count, string key) {
    for (int i=0; i<count; i++)
        if (list[i]==key) return i;
    return -1;
}

int roomIndex(string id) {
    for (int i=0; i<roomCount; i++)
        if (rooms[i].id==id) return i;
    return -1;
}

// Each text record is one line. The | character separates fields.
bool nextLine(istream &file, string &line) {
    while (getline(file,line)) {
        if (!line.empty() && line.back()=='\r') line.pop_back();
        if (!line.empty() && line[0]!='#') return true;
    }
    return false;
}

bool fields(string line, string part[], int count, int blankColumn=-1) {
    stringstream row(line);
    for (int i=0; i<count; i++)
        if (!getline(row,part[i],'|') || (part[i].empty() && i!=blankColumn)) return false;
    return row.eof();
}

bool knownItems(string list, bool isRoom) {
    if (list=="*" || list=="-") return true;
    stringstream input(list);
    string item;
    while (getline(input,item,',')) {
        if (isRoom && roomIndex(item)<0) return false;
        if (!isRoom && positionOf(sections,sectionCount,item)<0) return false;
    }
    return !list.empty() && list.back()!=',';
}


// One input file keeps the directory and timetable together.
// Each title in square brackets starts a different part of the file.
bool readSchedule(istream &file) {
    string line, part, f[8];
    roomCount=teacherCount=sectionCount=classCount=0;
    while (nextLine(file,line)) {
        if (line[0]=='[') {
            part=line;
        } else if (part=="[Rooms]") {
            if (roomCount==MAX_ROOMS || !fields(line,f,5)) return false;
            if (roomIndex(f[0])>=0 || (f[4]!="0" && f[4]!="1")) return false;
            rooms[roomCount++]={f[0],f[1],f[2],f[3],f[4]=="1"};
        } else if (part=="[Teachers]" || part=="[Sections]") {
            if (line.find_first_of("|,")!=string::npos) return false;
            if (part=="[Teachers]") {
                if (teacherCount==MAX_PEOPLE || positionOf(teachers,teacherCount,line)>=0) return false;
                teachers[teacherCount++]=line;
            } else {
                if (sectionCount==MAX_PEOPLE || positionOf(sections,sectionCount,line)>=0) return false;
                sections[sectionCount++]=line;
            }
        } else if (part=="[Timetable]") {
            // Column 5 (counting from zero) is the optional instructor.
            if (classCount==MAX_CLASSES || !fields(line,f,8,5)) return false;
            Slot s;
            s.day=positionOf(days,5,f[0]);
            s.start=minutesOf(f[1]);
            s.finish=minutesOf(f[2]);
            s.room=f[3]; s.section=f[4]; s.teacher=f[5]; s.code=f[6]; s.subject=f[7];
            if (s.day<0 || s.start<OPEN || s.finish>CLOSE || s.start>=s.finish) return false;
            if (!s.teacher.empty() && positionOf(teachers,teacherCount,s.teacher)<0) return false;
            if (!knownItems(s.room,true) || !knownItems(s.section,false)) return false;
            timetable[classCount++]=s;
        } else return false;
    }
    return file.eof() && roomCount>0 && teacherCount>0 && sectionCount>0 && classCount>0;
}

#ifndef __wasm__
bool loadData() {
    ifstream file("data/timetable.txt");
    return readSchedule(file);
}
#endif
