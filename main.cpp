// CLASH BUSTER | Programming Fundamentals | IST, Fall 2026
// Read main() at the end, then book(), findClash() and saveBookings().
// Terminal build: g++ -std=c++17 main.cpp -o Demo
// The included Windows program also has option 9 for the browser.
#include "support/tools.h"

// 1. DISPLAY AND VALIDATION  -  describe a class and check the input.

// A single class can use two labs or be shared by two sections.
bool containsItem(string list, string key) {
    if (key.empty()) return false;
    return (","+list+",").find(","+key+",") != string::npos;
}

int lastDate(const Slot &s) { return s.date + (s.weeks-1)*7; }

string period(const Slot &s) {
    return clockText(s.start)+"-"+clockText(s.finish);
}

string recurrence(const Slot &s) {
    if (s.weeks==1) return days[s.day]+" "+dateText(s.date)+" (once)";
    return "Every "+days[s.day]+", "+dateText(s.date)+" to "+dateText(lastDate(s))
           +" ("+to_string(s.weeks)+" weeks)";
}

string details(const Slot &s) {
    string info=s.subject;
    if (!s.code.empty() && s.code!="-") info+=" ["+s.code+"]";
    if (s.room!="-" && s.room!="*") info+=" | Room "+s.room;
    if (s.section!="-" && s.section!="*") info+=" | "+s.section;
    if (!s.teacher.empty()) info+=" | "+s.teacher;
    return info;
}

string validateWindow(const Slot &s) {
    if (s.date<0) return "Use YYYY-MM-DD, from 2026-10-05 onwards.";
    if (s.date%7>=5) return "Please select a weekday, Monday to Friday.";
    if (s.start<OPEN || s.finish>CLOSE || s.start>=s.finish)
        return "Use a start before the end, within 08:30-16:00.";
    if (s.weeks<1 || s.weeks>52) return "Enter 1 for once or 2 to 52 for weekly meetings.";
    if (lastDate(s)>dateNumber("2099-12-31")) return "The last date must be within 2099.";
    return "";
}

// Only the EE and CE lists require an instructor for a new booking.
// Empty names never count as a match between two teachers.
bool teacherOptional(string section) {
    string department=section.substr(0,2);
    return department=="CS" || department=="AI" || department=="SE" || department=="DS";
}

string validateBooking(const Slot &s) {
    string error=validateWindow(s);
    if (!error.empty()) return error;
    int index=roomIndex(s.room);
    if (index<0 || !rooms[index].bookable) return "Select a room with a complete timetable.";
    if (s.teacher.empty() && !teacherOptional(s.section)) return "Choose a teacher for CE or EE.";
    if (!s.teacher.empty() && positionOf(teachers,teacherCount,s.teacher)<0)
        return "Select a teacher from the directory.";
    if (positionOf(sections,sectionCount,s.section)<0) return "Select a valid section.";
    if (s.subject.size()>80 || s.subject.find_first_not_of(' ')==string::npos)
        return "Enter a subject between 1 and 80 characters.";
    for (unsigned char c : s.subject)
        if (c=='|' || c<32 || c==127) return "Remove vertical bars and control characters.";
    return "";
}

// 2. CLASH CHECKS  -  compare time ranges and resources.

// If the first meeting ends at 10:00, a new one can start at 10:00.
bool overlaps(const Slot &a, const Slot &b) {
    return a.start < b.finish && b.start < a.finish;
}

bool happensOn(const Slot &s, int date) {
    if (date%7 != s.day) return false;
    if (s.id==0) return true;       // regular class, every teaching week
    return date>=s.date && date<=lastDate(s);
}

string commonResource(const Slot &request, const Slot &old) {
    if (old.room=="*") return "Protected time";
    if (containsItem(old.room,request.room)) return "Room "+request.room;
    if (!request.teacher.empty() && request.teacher==old.teacher) return request.teacher;
    if (containsItem(old.section,request.section)) return request.section;
    return "";
}

// Empty result means available. Otherwise return the first exact clash.
// Leave room, teacher or section empty to check just the other resources.
string findClash(const Slot &request) {
    for (int week=0; week<request.weeks; week++) {
        int date=request.date+7*week;
        for (int i=0; i<classCount+bookingCount; i++) {
            const Slot &old = (i<classCount) ? timetable[i] : bookings[i-classCount];
            if (!happensOn(old,date) || !overlaps(request,old)) continue;
            string who=commonResource(request,old);
            if (!who.empty()) {
                string source="timetable";
                if (old.id!=0) source="booking #"+to_string(old.id);
                return who+" unavailable on "+dateText(date)+" ("+source+"), "
                       +period(old)+" - "+details(old);
            }
        }
    }
    return "";
}

// Collect indexes so either screen can show the same list of free venues.
int freeRooms(Slot request, int result[], string type="") {
    int count=0;
    request.teacher="";
    request.section="";
    for (int i=0; i<roomCount; i++) {
        if (!rooms[i].bookable || (!type.empty() && type!=rooms[i].type)) continue;
        request.room=rooms[i].id;
        if (findClash(request).empty()) result[count++]=i;
    }
    return count;
}

// Mark busy minutes, then combine consecutive free minutes into time ranges.
string freeTimes(const Slot &request) {
    bool busy[CLOSE+1]={};
    for (int i=0; i<classCount+bookingCount; i++) {
        const Slot &old = (i<classCount) ? timetable[i] : bookings[i-classCount];
        if (happensOn(old,request.date) && !commonResource(request,old).empty())
            for (int t=old.start; t<old.finish; t++) busy[t]=true;
    }
    string result;
    for (int t=OPEN; t<CLOSE; ) {
        if (busy[t]) { t++; continue; }
        int start=t;
        while (t<CLOSE && !busy[t]) t++;
        if (!result.empty()) result+=", ";
        result+=clockText(start)+"-"+clockText(t);
    }
    if (result.empty()) return "No free time";
    return result;
}

bool matches(const Slot &s, string query) {
    if (query.empty()) return true;
    string text=days[s.day]+" "+details(s)+" "+period(s);
    for (int i=0; i<roomCount; i++)
        if (containsItem(s.room,rooms[i].id)) text+=" "+rooms[i].name;
    return lowerText(text).find(lowerText(query))!=string::npos;
}

// 3. FILE HANDLING  -  read and write the saved make-up classes.

// The first line stores the next ID, so cancelled IDs are never reused.
bool loadBookings() {
    bookingCount=0;
    nextId=1;
#ifdef __wasm__
    istringstream file(webBookings);
#else
    errno=0;
    ifstream file("data/bookings.txt");
    if (!file) return errno==ENOENT;  // first run
#endif
    string line, f[9];
    if (!nextLine(file,line)) return false;
    nextId=number(line);
    if (nextId<1) return false;
    while (nextLine(file,line)) {
        if (bookingCount==MAX_BOOKINGS || !fields(line,f,9,7)) return false;
        Slot s;
        s.id=number(f[0]);
        s.date=dateNumber(f[1]);
        s.day=s.date%7;
        s.start=minutesOf(f[2]); s.finish=minutesOf(f[3]);
        s.weeks=number(f[4]); s.room=f[5]; s.section=f[6];
        s.teacher=f[7]; s.subject=f[8];
        if (s.id<1 || s.id>=nextId || !validateBooking(s).empty()) return false;
        if (bookingCount>0 && bookings[bookingCount-1].id>=s.id) return false;
        bookings[bookingCount++]=s;
    }
    return file.eof();
}

bool saveBookings() {
#ifdef __wasm__
    ostringstream file;
#else
    const char* temp="data/bookings.tmp";
    ofstream file(temp);
    if (!file) return false;
#endif
    file << nextId << '\n';
    file << "# ID|First date|Start|End|Weeks|Room|Section|Teacher|Subject\n";
    for (int i=0; i<bookingCount; i++) {
        const Slot &s=bookings[i];
        file << s.id << '|' << dateText(s.date) << '|' << clockText(s.start) << '|'
             << clockText(s.finish) << '|' << s.weeks << '|' << s.room << '|'
             << s.section << '|' << s.teacher << '|' << s.subject << '\n';
    }
#ifdef __wasm__
    webBookings=file.str();
#else
    file.close();
    if (!file || !replaceFile(temp,"data/bookings.txt")) {
        remove(temp);
        return false;
    }
#endif
    return true;
}


// Re-read the latest file under a lock. Check all weeks BEFORE writing anything.
string makeBooking(Slot &s) {
    string error=validateBooking(s);
    if (!error.empty()) return error;
    if (!takeLock()) return "Data folder is busy or read-only. Please retry.";
    s.day=s.date%7;
    if (!loadBookings()) error="Cannot read bookings. Check the data file.";
    else if (bookingCount==MAX_BOOKINGS || nextId>=99999999) error="Booking limit reached.";
    else error=findClash(s);
    if (error.empty()) {
        s.id=nextId++;
        bookings[bookingCount++]=s;
        if (!saveBookings()) {
            bookingCount--;
            nextId--;
            s.id=0;
            error="Could not save. Check write access to the data folder.";
        }
    }
    releaseLock();
    return error;
}

int findId(int id) {
    for (int i=0; i<bookingCount; i++)
        if (bookings[i].id==id) return i;
    return -1;
}

string cancelBooking(int id) {
    if (!takeLock()) return "Data folder is busy or read-only. Please retry.";
    string error;
    if (!loadBookings()) error="Cannot read the booking file.";
    else {
        int index=findId(id);
        if (index==-1) error="This booking no longer exists.";
        else {
            for (int i=index; i<bookingCount-1; i++) bookings[i]=bookings[i+1];
            bookingCount--;
            if (!saveBookings()) {
                loadBookings();
                error="Cancellation could not be saved.";
            }
        }
    }
    releaseLock();
    return error;
}

// All controls below use the same C++ functions as the terminal.
#ifdef WITH_BROWSER
#include "support/browser.h"
#endif

#ifndef __wasm__
// 4. TERMINAL  -  ask for input and display the results.

string ask(string label) {
    cout << label;
    string s;
    if (!getline(cin,s)) exit(0);
    if (!s.empty() && s.back()=='\r') s.pop_back();
    size_t first=s.find_first_not_of(" \t");
    if (first==string::npos) return "";
    return s.substr(first,s.find_last_not_of(" \t")-first+1);
}

void listNames(const string names[], int count) {
    for (int i=0; i<count; i++) {
        cout << right << setw(3) << i+1 << "  " << left << setw(33) << names[i];
        if (i%2==1 || i==count-1) cout << '\n';
    }
}

string choose(const string names[], int count, string label, bool optional) {
    while (true) {
        string key=ask(label+" (name, number, ? for list"+(optional?", Enter to skip":"")+") > ");
        if (optional && key.empty()) return "";
        int n=number(key);
        if (n>=1 && n<=count) return names[n-1];
        int found=-1, hits=0;
        for (int i=0; i<count; i++) {
            if (lowerText(names[i])==lowerText(key)) return names[i];
            if (lowerText(names[i]).find(lowerText(key))!=string::npos) {
                found=i;
                hits++;
            }
        }
        if (hits==1 && !key.empty()) return names[found];
        if (key!="?") cout << "Please choose one entry from this list.\n";
        listNames(names,count);
    }
}

void showRoom(int i) {
    Room r=rooms[i];
    cout << "  " << r.id << "  " << left << setw(30) << r.name << "  " << r.location;
    if (!r.bookable) cout << " (reference only)";
    cout << '\n';
}

void directory() {
    cout << "\nROOMS AND LABS\n";
    for (int i=0; i<roomCount; i++) showRoom(i);
    cout << "\nTEACHERS (EE and CE)\n";
    listNames(teachers,teacherCount);
    cout << "\nSECTIONS\n";
    listNames(sections,sectionCount);
}

void normalTimetable() {
    string day=choose(days,5,"Day",true);
    string key=ask("Room, lab, teacher, section or subject (Enter for all) > ");
    int count=0;
    for (int d=0; d<5; d++) {
        if (!day.empty() && day!=days[d]) continue;
        bool heading=false;
        for (int i=0; i<classCount; i++) {
            const Slot &s=timetable[i];
            if (s.day!=d || !matches(s,key)) continue;
            if (!heading) cout << "\n" << days[d] << "\n";
            heading=true;
            cout << "  " << period(s) << "  " << details(s) << '\n';
            count++;
        }
    }
    if (!count) cout << "No matching timetable entries.\n";
    cout << "Protected hours: Wed 14:00-16:00 and Fri 13:30-14:20.\n";
}

bool getDate(Slot &s) {
    string dayText=ask("Date (YYYY-MM-DD, Enter to go back) > ");
    if (dayText.empty()) return false;
    s.date=dateNumber(dayText);
    if (s.date<0) {
        cout << "Invalid date. The timetable begins 2026-10-05.\n";
        return false;
    }
    s.day=s.date%7;
    if (s.day>=5) {
        cout << "Choose Monday to Friday.\n";
        return false;
    }
    cout << days[s.day] << "  " << dateText(s.date) << '\n';
    return true;
}

bool getWindow(Slot &s) {
    if (!getDate(s)) return false;
    s.start=minutesOf(ask("Start (HH:MM, 24-hour) > "));
    s.finish=minutesOf(ask("End   (HH:MM, 24-hour) > "));
    string count=ask("Meetings (Enter or 1 for once, 2-52 for weekly) > ");
    s.weeks=count.empty()?1:number(count);
    string error=validateWindow(s);
    if (!error.empty()) {
        cout << error << '\n';
        return false;
    }
    cout << recurrence(s) << "  " << period(s) << '\n';
    return true;
}

int listFree(Slot s, string type) {
    int indexes[MAX_ROOMS];
    int n=freeRooms(s,indexes,type);
    cout << "\n" << n << " venue(s) free for the full request\n";
    for (int i=0; i<n; i++) showRoom(indexes[i]);
    if (n==0) {
        s.room=""; s.teacher=""; s.section="";
        string why=findClash(s);
        if (!why.empty()) cout << why << '\n';
    }
    return n;
}

void searchRooms() {
    Slot s;
    if (!getWindow(s)) return;
    string types[]={"Room","Lab"};
    string type=choose(types,2,"Venue type (1 = room, 2 = lab)",true);
    listFree(s,type);
}

bool resources(Slot &s) {
    s.room=ask("Room number (Enter to skip) > ");
    if (!s.room.empty()) {
        int index=roomIndex(s.room);
        if (index<0 || !rooms[index].bookable) {
            cout << "No complete schedule for this room. See option 8.\n";
            return false;
        }
        showRoom(index);
    }
    s.teacher=choose(teachers,teacherCount,"Teacher",true);
    s.section=choose(sections,sectionCount,"Section",true);
    if (s.teacher.empty() && s.section.empty() && s.room.empty()) {
        cout << "Select at least one room, teacher or section.\n";
        return false;
    }
    if (!s.teacher.empty()) cout << s.teacher << '\n';
    if (!s.section.empty()) cout << s.section << '\n';
    return true;
}

void checkAvailability(bool wholeDay) {
    Slot s;
    if (wholeDay) {
        if (!getDate(s) || !resources(s)) return;
        cout << "Common free times: " << freeTimes(s) << '\n';
    } else {
        if (!getWindow(s) || !resources(s)) return;
        string why=findClash(s);
        if (why.empty()) cout << "AVAILABLE for all requested meetings.\n";
        else cout << "BUSY - " << why << '\n';
    }
}

void book() {
    Slot s;
    if (!getWindow(s)) return;
    s.section=choose(sections,sectionCount,"Section",false);
    s.teacher=choose(teachers,teacherCount,"Teacher",teacherOptional(s.section));
    if (!s.teacher.empty()) cout << s.teacher << " | ";
    cout << s.section << '\n';
    string reason=findClash(s);
    if (!reason.empty()) {
        cout << "CLASH - " << reason << "\nNothing saved.\n";
        return;
    }
    if (!listFree(s,"")) return;
    s.room=ask("Choose room number (Enter to cancel) > ");
    if (s.room.empty()) return;
    int ri=roomIndex(s.room);
    if (ri<0 || !rooms[ri].bookable) { cout << "Unknown or incomplete room schedule.\n"; return; }
    reason=findClash(s);
    if (!reason.empty()) { cout << "CLASH - " << reason << "\nNothing saved.\n"; return; }
    s.subject=ask("Subject / purpose > ");
    cout << "\n" << recurrence(s) << "  " << period(s) << '\n' << details(s) << '\n';
    if (lowerText(ask("Confirm booking? (y/n) > "))!="y") { cout << "Nothing saved.\n"; return; }
    string error=makeBooking(s);
    if (error.empty()) cout << "BOOKED - ID #" << s.id << ". Saved in data/bookings.txt\n";
    else cout << "Not saved. " << error << '\n';
}

void printBooking(const Slot &s) {
    cout << "\n#" << s.id << "  " << recurrence(s) << "  " << period(s) << "\n    " << details(s) << '\n';
}

void viewBookings() {
    string day=ask("Date of a meeting (YYYY-MM-DD, Enter for all dates) > ");
    int date=dateNumber(day);
    if (!day.empty() && date<0) { cout << "Invalid date.\n"; return; }
    string key=ask("Room, teacher, weekday, section or subject (Enter for all) > ");
    int n=0;
    for (int i=0; i<bookingCount; i++) {
        if (date!=-1 && !happensOn(bookings[i],date)) continue;
        if (matches(bookings[i],key)) { printBooking(bookings[i]); n++; }
    }
    cout << n << " matching booking(s).\n";
}

void cancel() {
    int id=number(ask("Booking ID to cancel > "));
    int i=findId(id);
    if (i<0) { cout << "Booking not found.\n"; return; }
    printBooking(bookings[i]);
    if (lowerText(ask("Cancel this entire booking, including every week? (y/n) > "))=="y") {
        string error=cancelBooking(id);
        cout << (error.empty()?"Booking cancelled.":error) << '\n';
    }
}

// 5. MENU  -  start here when explaining the program.
int main() {
    useProjectFolder();
    if (!loadData()) {
        cout << "Cannot load the timetable. Extract all files and run from the ClashBuster folder.\n";
        ask("Press Enter to exit.");
        return 1;
    }
    cout << "\n   CLASH BUSTER  /  IST   EE, CE, CS, AI, DS, SE   /   Fall 2026\n"
         << "   Monday-Friday  08:30-16:00  |  Timetable v4 from 5 Oct 2026\n";
    while (true) {
        if (!loadBookings()) {
            cout << "Cannot read data/bookings.txt. Check the file before continuing.\n";
            ask("Press Enter to exit.");
            return 1;
        }
        cout << "\n-------------------------------------------------------------\n"
             << "  1  Regular timetable         5  View make-up bookings\n"
             << "  2  Find all free rooms       6  Cancel a booking\n"
             << "  3  Check availability        7  Find free times on a date\n"
             << "  4  Book a make-up class      8  Room and teacher directory\n"
#ifdef WITH_BROWSER
             << "  9  Open browser version\n"
#endif
             << "  0  Exit\n-------------------------------------------------------------\n";
        int option=number(ask("Select an option > "));
        switch (option) {
            case 1: normalTimetable(); break;
            case 2: searchRooms(); break;
            case 3: checkAvailability(false); break;
            case 4: book(); break;
            case 5: viewBookings(); break;
            case 6: cancel(); break;
            case 7: checkAvailability(true); break;
            case 8: directory(); break;
#ifdef WITH_BROWSER
            case 9: return openBrowser();
#endif
            case 0: return 0;
            default: cout << "Choose an option from the menu.\n";
        }
    }
}

#endif
