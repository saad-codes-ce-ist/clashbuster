#pragma once
// Optional local HTTP adapter. There are no scheduling rules in this file.
#include <map>
#include <ctime>
#ifndef __wasm__
#ifdef _WIN32
using Connection=SOCKET;
void disconnect(Connection s) { closesocket(s); }
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <csignal>
using Connection=int;
const int INVALID_SOCKET=-1;
void disconnect(Connection s) { close(s); }
#endif
#endif
using Fields=map<string,string>;
string address;
string redirectTo;

int hexValue(char c) {
    if (c>='0' && c<='9') return c-'0';
    if (c>='a' && c<='f') return c-'a'+10;
    if (c>='A' && c<='F') return c-'A'+10;
    return -1;
}
string decode(const string &s) {
    string text;
    for (size_t i=0;i<s.size();i++) {
        if (s[i]=='+') text+=' ';
        else if (s[i]=='%' && i+2<s.size() && hexValue(s[i+1])>=0 && hexValue(s[i+2])>=0) {
            text+=char(16*hexValue(s[i+1])+hexValue(s[i+2]));
            i+=2;
        } else text+=s[i];
    }
    return text;
}
Fields parseForm(string form) {
    Fields result;
    stringstream stream(form);
    string pair;
    while (getline(stream,pair,'&')) {
        size_t pos=pair.find('=');
        if (pos!=string::npos) result[decode(pair.substr(0,pos))]=decode(pair.substr(pos+1));
    }
    return result;
}
string renderPage(string path, Fields form, bool post);

#ifndef __wasm__
void respond(Connection client, string status, string body, string mime="text/html") {
    string headers="HTTP/1.1 "+status+"\r\nConnection: close\r\nContent-Type: "+mime+
        "; charset=utf-8\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\n"
        "Content-Security-Policy: default-src 'self'; script-src 'none'; frame-ancestors 'none'; "
        "form-action 'self'; base-uri 'none'\r\n";
    if (!redirectTo.empty()) headers+="Location: "+redirectTo+"\r\n";
    string response=headers+"Content-Length: "+to_string(body.size())+"\r\n\r\n"+body;
    size_t sent=0;
    while (sent<response.size()) {
        int n=send(client,response.data()+sent,int(response.size()-sent),0);
        if (n<=0) break;
        sent+=n;
    }
}

void handleRequest(Connection client) {
    redirectTo="";
#ifdef _WIN32
    DWORD timeout=900;
#else
    timeval timeout={0,900000};
#endif
    setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,(const char*)&timeout,sizeof(timeout));
    setsockopt(client,SOL_SOCKET,SO_SNDTIMEO,(const char*)&timeout,sizeof(timeout));
    char buffer[4096];
    string request;
    while (request.find("\r\n\r\n")==string::npos) {
        int n=recv(client,buffer,sizeof(buffer),0);
        if (n<=0 || request.size()+n>32768) return;
        request.append(buffer,n);
    }
    size_t split=request.find("\r\n\r\n");
    stringstream lines(request.substr(0,split));
    string line, method, target;
    getline(lines,line);
    stringstream(line)>>method>>target;
    Fields header;
    while (getline(lines,line)) {
        if (!line.empty() && line.back()=='\r') line.pop_back();
        size_t pos=line.find(':');
        if (pos==string::npos) continue;
        size_t begin=line.find_first_not_of(" \t",pos+1);
        if (begin!=string::npos) header[lowerText(line.substr(0,pos))]=line.substr(begin);
    }
    bool post=method=="POST";
    if ("http://"+header["host"]!=address || (post && header["origin"]!=address) ||
        (method!="GET" && !post)) {
        respond(client,"403 Forbidden","Open the local URL printed by Clash Buster."); return;
    }
    size_t pos=target.find('?');
    string path=target.substr(0,pos);
    string params=pos==string::npos?"":target.substr(pos+1);
    if (post) {
        int length=number(header["content-length"]);
        if (length<0 || length>8192) { respond(client,"400 Bad Request","Invalid form."); return; }
        params=request.substr(split+4);
        while ((int)params.size()<length) {
            int n=recv(client,buffer,sizeof(buffer),0);
            if (n<=0) return;
            params.append(buffer,n);
        }
        params.resize(length);
    }
    if (path=="/support/style.css") {
        ifstream css("support/style.css");
        ostringstream sheet;
        sheet<<css.rdbuf();
        respond(client,"200 OK",sheet.str(),"text/css");
    } else if (path=="/favicon.ico") respond(client,"204 No Content","");
    else {
        string page=renderPage(path,parseForm(params),post);
        respond(client,redirectTo.empty()?"200 OK":"303 See Other",page);
    }
}

int startServer() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2,2),&wsa)!=0) return 1;
    int len=sizeof(sockaddr_in);
#else
    signal(SIGPIPE,SIG_IGN);
    socklen_t len=sizeof(sockaddr_in);
#endif
    Connection server=socket(AF_INET,SOCK_STREAM,0);
    if (server==INVALID_SOCKET) return 1;
    sockaddr_in local={};
    local.sin_family=AF_INET;
    local.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    local.sin_port=0; // Let the operating system pick an unused port.
    if (::bind(server,(sockaddr*)&local,sizeof(local))!=0 || listen(server,16)!=0 ||
        getsockname(server,(sockaddr*)&local,&len)!=0) {
        disconnect(server);
        return 1;
    }
    address="http://127.0.0.1:"+to_string(ntohs(local.sin_port));
    cout<<"\n  CLASH BUSTER   /   Browser mode\n\n  Open "<<address<<"/\n\n"
        <<"  Leave this window open while booking.\n  Press Ctrl+C to stop the server.\n"<<endl;
#ifdef _WIN32
    ShellExecuteA(nullptr,"open",(address+"/").c_str(),nullptr,nullptr,SW_SHOWNORMAL);
#endif
    while (true) {
        Connection client=accept(server,nullptr,nullptr);
        if (client==INVALID_SOCKET) break;
        handleRequest(client);
        disconnect(client);
    }
    disconnect(server);
    return 0;
}

#endif

// HTML helpers for the optional browser. Escape all timetable and form text.
string html(string s) {
    string result;
    for (char c:s) {
        if (c=='&') result+="&amp;";
        else if (c=='<') result+="&lt;";
        else if (c=='>') result+="&gt;";
        else if (c=='"') result+="&quot;";
        else if (c=='\'') result+="&#39;";
        else result+=c;
    }
    return result;
}

string icon(string name) {
    string path;
    if (name=="calendar") path="M5 5h14q2 0 2 2v12q0 2-2 2H5q-2 0-2-2V7q0-2 2-2M7 3v4m10-4v4M3 10h18M8 15l3 3 5-5";
    if (name=="search") path="M17 17l4 4M18 10.5a7.5 7.5 0 1 1-15 0 7.5 7.5 0 1 1 15 0";
    if (name=="bookings") path="M6 3h12a1 1 0 0 1 1 1v17l-7-5-7 5V4a1 1 0 0 1 1-1M9 9l2 2 4-4";
    if (name=="room") path="M3 21h18M5 21V4l11-2v19M16 5h3v16m-7-9v1";
    if (name=="lab") path="M9 3h6M10 3v7L4 19q-1 2 2 2h12q3 0 2-2l-6-9V3M8 14h8M10 17h.2M13 18h.2";
    if (name=="arrow") path="M4 12h16m-6-6 6 6-6 6";
    if (name=="time") path="M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0M12 7v5l3 2";
    if (name=="campus") path="M2 8l10-5 10 5H2M5 11v7m5-7v7m4-7v7m5-7v7M2 21h20";
    return "<svg class='icon' aria-hidden='true' viewBox='0 0 24 24' fill='none' stroke='currentColor' "
           "stroke-width='1.8' stroke-linecap='round' stroke-linejoin='round'><path d='"+path+"'/></svg>";
}

string beginPage(string current, string title, string subtitle) {
    string nav;
    string names[]={"Find rooms","Timetable","Bookings"};
    string links[]={"/","/timetable","/bookings"};
    string icons[]={"search","calendar","bookings"};
    for (int i=0; i<3; i++) {
        string active=current==links[i]?" aria-current='page'":"";
        nav+="<a href='"+links[i]+"'"+active+">"+icon(icons[i])+names[i]+"</a>";
    }
    return "<!doctype html><html lang='en'><head><meta charset='utf-8'>"
           "<meta name='viewport' content='width=device-width,initial-scale=1'><title>"+html(title)+
           " | Clash Buster</title><link rel='stylesheet' href='support/style.css'></head><body>"
           "<header><div class='wrap top'><a class='brand' href='"+string("/")+
           "'><span>"+icon("calendar")+"</span>Clash Buster</a><nav>"+nav+
           "</nav><div class='term'>"+icon("campus")+"IST <b>/</b> Fall 2026</div></div></header>"
           "<main><div class='hero'><div class='wrap'><div class='eyebrow'>EE, CE, CS, AI, DS &amp; SE &nbsp; / &nbsp; "
           "Institute of Space Technology</div><h1>"+html(title)+"</h1><p>"+html(subtitle)+
           "</p></div></div><div class='wrap body'>";
}
string endPage() {
    return "</div></main><footer class='wrap'>Clash Buster &nbsp; / &nbsp; IST"
           "<span>Fall 2026 &middot; Timetable v4 &middot; Effective 5 Oct</span></footer></body></html>";
}
string note(string message, bool warning=false) {
    return "<div role='status' class='note "+string(warning?"warning":"")+"'>"+html(message)+"</div>";
}
string hidden(string key,string v) {
    return "<input type='hidden' name='"+key+"' value='"+html(v)+"'>";
}
string input(string label,string key,string value,string type="text",string attrs="") {
    return "<label>"+label+"<input name='"+key+"' type='"+type+"' value='"+html(value)+"' "+attrs+"></label>";
}
string option(string value,string label,string selected) {
    return "<option value='"+html(value)+"'"+(value==selected?" selected":"")+">"+html(label)+"</option>";
}
string selectFrom(string label,string key,const string list[],int n,string value,string first,bool required=false) {
    string out="<label>"+label+"<select name='"+key+"'"+(required?" required":"")+">"+option("",first,value);
    for (int i=0;i<n;i++) out+=option(list[i],list[i],value);
    return out+"</select></label>";
}
string calendarInputs(Fields &p) {
    return input("First date","date",p["date"],"date","required min='2026-10-05' max='2099-12-31'")+
           input("Start time","start",p["start"],"time","required min='08:30' max='15:59'")+
           input("End time","end",p["end"],"time","required min='08:31' max='16:00'")+
           input("Weeks","weeks",p["weeks"],"number","required min='1' max='52'");
}
string people(Fields &p,bool required=false) {
    return selectFrom("Teacher","teacher",teachers,teacherCount,p["teacher"],required?"Leave blank for CS, AI, DS or SE":"Any teacher",false)+
           selectFrom("Section","section",sections,sectionCount,p["section"],required?"Choose section":"Any section",required);
}
string roomSelect(string id) {
    string out="<label>Room or lab<select name='room'>"+option("","All rooms & labs",id)+
               option("Room","Classrooms only",id)+option("Lab","Labs only",id);
    for (int i=0;i<roomCount;i++)
        if (rooms[i].bookable) out+=option(rooms[i].id,rooms[i].id+" · "+rooms[i].name,id);
    return out+"</select></label>";
}
string venue(const Room &r) {
    return "<div class='venue'><span class='symbol "+r.type+"'>"+icon(r.type=="Lab"?"lab":"room")+
        "</span><div><strong>"+html(r.id)+" &middot; "+html(r.name)+"</strong><small>"+html(r.location)+"</small></div></div>";
}

string regularRows(int day,string section,string q) {
    string out;
    for (int d=0;d<5;d++) {
        if (day>=0 && day!=d) continue;
        string entries;
        for (int i=0;i<classCount;i++) {
            const Slot &s=timetable[i];
            if (!section.empty() && s.section!="*" && !containsItem(s.section,section)) continue;
            if (s.day!=d || !matches(s,q)) continue;
            string place;
            if (s.room!="*" && s.room!="-") {
                place=html(s.room);
                int ri=roomIndex(s.room);
                if (ri>=0 && rooms[ri].type=="Lab") place+="<small>"+html(rooms[ri].name)+"</small>";
            }
            string group=(s.section=="*"?"All sections":(s.section=="-"?"":html(s.section)));
            string teacher=html(s.teacher);
            if (s.code!="-") teacher+=" &middot; "+html(s.code);
            entries+="<div class='lesson'><strong>"+period(s)+"</strong><div>"+html(s.subject)+
                     "<small>"+teacher+"</small></div><span>"+group+"</span><strong>"+place+"</strong></div>";
        }
        if (!entries.empty()) out+="<h3>"+days[d]+"</h3>"+entries;
    }
    if (out.empty()) return "<p class='empty'>No matching classes. Try another filter.</p>";
    return out;
}

string firstWeekday() {
#ifdef __wasm__
    int date=dateNumber(deviceDay);
#else
    time_t now=time(nullptr);
    tm *t=localtime(&now);
    int date=0;
    if (t) date=dateNumber(to_string(t->tm_year+1900)+"-"+two(t->tm_mon+1)+"-"+two(t->tm_mday));
#endif
    if (date<0) date=0;
    while (date%7>=5) date++;
    return dateText(date);
}

Slot readSlot(Fields &p) {
    Slot s;
    s.date=dateNumber(p["date"]); s.day=s.date%7;
    s.start=minutesOf(p["start"]); s.finish=minutesOf(p["end"]);
    s.weeks=number(p["weeks"]); s.room=p["room"];
    s.teacher=p["teacher"]; s.section=p["section"]; s.subject=p["subject"];
    return s;
}

string searchPage(Fields p) {
    if (p.empty()) {
        p["date"]=firstWeekday(); p["start"]="11:00"; p["end"]="11:40"; p["weeks"]="1";
    }
    string out=beginPage("/","Find a free room","Search classrooms and labs for a single class or a weekly booking.");
    out+="<form class='panel search' action='/' method='get'><div class='primary'>"+calendarInputs(p)+
         "<button>"+icon("search")+"Find rooms</button></div><div class='secondary'>"+roomSelect(p["room"])+people(p)+
         "</div><p class='hint'>"+icon("time")+"Mon–Fri, 08:30–16:00 &nbsp; · &nbsp; 1 week for a single class &nbsp; · &nbsp; 2–52 weeks to repeat</p></form>";
    Slot s=readSlot(p);
    string error=validateWindow(s);
    if (!error.empty()) return out+note(error,true);
    string type;
    if (s.room=="Room" || s.room=="Lab") { type=s.room; s.room=""; }
    int chosen=roomIndex(s.room);
    if (!s.room.empty() && (chosen<0 || !rooms[chosen].bookable)) return out+note("Unknown or incomplete room schedule.",true);
    if ((!s.teacher.empty() && positionOf(teachers,teacherCount,s.teacher)<0) ||
        (!s.section.empty() && positionOf(sections,sectionCount,s.section)<0))
        return out+note("Please choose a listed teacher and section.",true);
    string clash=findClash(s);
    if (!clash.empty()) out+=note(clash,true);
    if (chosen>=0 || !s.teacher.empty() || !s.section.empty()) {
        if (clash.empty()) out+=note("Your selected resources are available for the full request.");
        out+="<p class='common'>Common free times on "+dateText(s.date)+" &nbsp; <b>"+freeTimes(s)+"</b></p>";
    }
    int freeIds[MAX_ROOMS], count=freeRooms(s,freeIds,type);
    string results;
    int shown=0;
    for (int i=0;i<count;i++) {
        int index=freeIds[i];
        if (chosen>=0 && index!=chosen) continue;
        Room r=rooms[index];
        Slot day;
        day.date=s.date;
        day.room=r.id;
        results+="<div class='item'>"+venue(r)+"<div class='ranges'><small>Free on "+days[s.day]+", "+dateText(s.date)+
                 "</small>"+freeTimes(day)+"</div><span class='badge'>Free</span>";
        if (clash.empty()) {
            results+="<form action='/reserve' method='get'>"+hidden("room",r.id);
            for (string key:{"date","start","end","weeks","teacher","section"}) results+=hidden(key,p[key]);
            results+="<button class='outline'>Book"+icon("arrow")+"</button></form>";
        }
        results+="</div>";
        shown++;
    }
    out+="<div class='results'><h2>Available rooms <span>"+to_string(shown)+"</span></h2><div>"+
         html(recurrence(s))+" &nbsp; · &nbsp; "+period(s)+"</div></div>";
    if (!clash.empty() && shown) out+="<p>These rooms are free. Change the conflicting teacher, section or time to book.</p>";
    if (results.empty()) results="<p class='empty'>No rooms match the full request. Try another time or remove the room filter.</p>";
    return out+"<section class='panel listing'>"+results+"</section>"
        "<p class='hint'>Wednesday activities 14:00–16:00 and Friday Juma break 13:30–14:20 are protected. Room 7309 has no complete schedule.</p>";
}

string reservePage(Fields p,bool post) {
    string out=beginPage("/","Book a make-up class","Check the details before saving. Every meeting is checked for clashes.");
    Slot s=readSlot(p);
    int i=roomIndex(s.room);
    if (i<0 || !rooms[i].bookable) return out+note("Choose a room from the availability page.",true);
    string error;
    if (post) {
        error=makeBooking(s);
        if (error.empty()) { redirectTo="/bookings?new="+to_string(s.id); return ""; }
    }
    if (!error.empty()) out+=note(error,true);
    out+="<form class='panel reserve' method='post' action='/reserve'>"+hidden("room",s.room)+venue(rooms[i])+
         "<div class='primary'>"+calendarInputs(p)+"</div><div class='pair'>"+people(p,true)+"</div>"+
         input("Subject or purpose","subject",p["subject"],"text","required maxlength='80' placeholder='e.g. Programming Fundamentals'")+
         "<p>Choose a teacher for CE or EE. You may leave the teacher blank for CS, AI, DS and SE.</p>"
         "<div class='actions'><a href='/'>Back to search</a><button>"+icon("calendar")+"Confirm booking</button></div></form>";
    return out;
}

string timetablePage(Fields p) {
    string out=beginPage("/timetable","Regular timetable","Browse classes, labs and reserved times for a typical teaching week.");
    out+="<form class='panel filters' action='/timetable'>"+
         selectFrom("Day","day",days,5,p["day"],"All weekdays")+
         selectFrom("Section","section",sections,sectionCount,p["section"],"All sections")+
         input("Room, teacher or course","q",p["q"],"search","placeholder='e.g. 6102 or IT Lab 3' maxlength='80'")+
         "<button>Apply filters</button></form><div class='results'><h2>Weekly schedule</h2><a href='/timetable'>Clear filters</a></div>"
         "<section class='panel schedule'>"+regularRows(positionOf(days,5,p["day"]),p["section"],p["q"])+"</section>";
    return out;
}

string bookingsPage(Fields p) {
    string out=beginPage("/bookings","Make-up bookings","Find recorded classes by date, teacher, room, subject or section.");
    out+="<form class='panel filters' action='/bookings'>"+
         input("Meeting date","date",p["date"],"date","min='2026-10-05' max='2099-12-31'")+
         input("Search bookings","q",p["q"],"search","placeholder='Room, teacher, section or subject' maxlength='80'")+
         "<button>"+icon("search")+"Search</button></form>";
#ifdef __wasm__
    out+="<p class='hint' id='storage-mode'>"+icon("bookings")+"Saved in this browser</p>";
#endif
    int id=number(p["new"]);
    if (id>0 && findId(id)>=0) out+=note("Booking #"+to_string(id)+" is saved. All meetings are reserved.");
    if (number(p["removed"])>0 && findId(number(p["removed"]))<0) out+=note("Booking cancelled. Its time is available again.");
    int date=dateNumber(p["date"]);
    if (!p["date"].empty() && date<0) return out+note("Please enter a valid date.",true);
    string rows;
    int n=0;
    for (int i=bookingCount-1;i>=0;i--) {
        const Slot &s=bookings[i];
        if (date>=0 && !happensOn(s,date)) continue;
        if (!matches(s,p["q"])) continue;
        string idText=to_string(s.id);
        rows+="<div class='item record'><div><strong>#"+idText+" &middot; "+html(s.subject)+
              "</strong><small>"+(s.teacher.empty()?string(""):html(s.teacher)+" &middot; ")+html(s.section)+" &middot; Room "+html(s.room)+
              "</small></div><div><b>"+period(s)+"</b><small>"+recurrence(s)+"</small></div>"
              "<a class='danger' href='/cancel?id="+idText+"'>Cancel</a></div>";
        n++;
    }
    out+="<div class='results'><h2>Bookings <span>"+to_string(n)+"</span></h2><a href='/bookings'>Clear filters</a></div>";
    if (rows.empty()) rows="<p class='empty'>No matching bookings. <a href='/'>Find a free room</a></p>";
    return out+"<section class='panel listing'>"+rows+"</section>";
}

string cancelPage(Fields p,bool post) {
    string out=beginPage("/bookings","Cancel a booking","This releases every meeting under the selected booking ID.");
    int id=number(p["id"]), index=findId(id);
    if (index<0) return out+note("Booking not found.",true);
    if (post) {
        string error=cancelBooking(id);
        if (!error.empty()) return out+note(error,true);
        redirectTo="/bookings?removed="+to_string(id);
        return "";
    }
    Slot s=bookings[index];
    return out+"<form class='panel' method='post' action='/cancel'>"+hidden("id",to_string(id))+
        "<h2>Cancel booking #"+to_string(id)+"?</h2><p>"+html(details(s))+"</p><p>"+
        recurrence(s)+" &middot; "+period(s)+"</p><div class='actions'><a href='/bookings'>Keep booking</a>"
        "<button class='delete'>Cancel entire booking</button></div></form>";
}

string renderPage(string path, Fields form, bool post) {
    string page;
    if (!loadBookings()) page=beginPage("","Cannot read bookings","Your saved bookings could not be read.");
    else if (path=="/reserve") page=reservePage(form,post);
    else if (path=="/cancel") page=cancelPage(form,post);
    else if (path=="/bookings") page=bookingsPage(form);
    else if (path=="/timetable") page=timetablePage(form);
    else page=searchPage(form);
    return page+endPage();
}


#ifndef __wasm__
int openBrowser() {
    if (!ifstream("support/style.css") || startServer()!=0) {
        cerr<<"Check the support folder or use the terminal menu. Press Enter to exit.";
        cin.get();
        return 1;
    }
    return 0;
}

#else
// Direct HTML mode uses this same C++ router compiled to WebAssembly.
// The page passes UTF-8 form data, today's date and the last saved records.
#define WEB_EXPORT(name) extern "C" __attribute__((export_name(name)))
string responseBody, requestText;

WEB_EXPORT("buffer") char *webBuffer(unsigned length) {
    requestText.resize(length);
    return requestText.data();
}
WEB_EXPORT("setSchedule") bool setSchedule() {
    istringstream schedule(requestText);
    return readSchedule(schedule);
}
WEB_EXPORT("setDay") void setDay() { deviceDay=requestText; }
WEB_EXPORT("setBookings") void setBookings() { webBookings=requestText; }
WEB_EXPORT("bookings") const char *getBookings() { return webBookings.c_str(); }
WEB_EXPORT("redirect") const char *getRedirect() { return redirectTo.c_str(); }

string webPage(string route,bool post) {
    size_t at=route.find('?');
    string path=route.substr(0,at);
    string form=at==string::npos?"":route.substr(at+1);
    return renderPage(path,parseForm(form),post);
}
WEB_EXPORT("request") const char *webRequest(int post) {
    redirectTo.clear();
    responseBody=webPage(requestText,post!=0);
    if (!redirectTo.empty()) responseBody=webPage(redirectTo,false);
    return responseBody.c_str();
}
#endif
