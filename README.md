# ClashBuster

Makeup class ka slot, ab zero clash.

ClashBuster is a makeup class slot booking system built in basic C++ as a Programming Fundamentals semester project (Group 4, Institute of Space Technology). It checks a requested slot against the regular timetable and existing bookings before booking, so two classes never clash in the same room at the same time.

## Features
- Book a makeup class slot only after checking clashes with existing bookings and the regular timetable
- View all bookings and cancel a booking
- Search bookings by teacher or by room
- See which rooms are free at a given day and time
- Bookings are saved in a text file, so data is not lost when the program closes
- Browser-based layout (index.html) for viewing the timetable and bookings

## Concepts Used (Basic C++ Only)
- Structures (struct Booking)
- Pointers and dynamic array of bookings
- Functions
- File handling (ofstream / ifstream)
- Loops, arrays and if/else

## Group Members (Group 4)
- Member 1: Muhammad Saad Raza
- Member 2: Junaid Jahanzeb
- Member 3: Ayesha Kanwal
- Member 4: Aleena Naseer

## Project Structure

```
ClashBuster/
├── main.cpp            Main C++ program (booking, clash checking, search)
├── index.html          Browser layout page
├── ClashBuster.exe     Compiled program
├── main.exe            Compiled program
├── data/
│   ├── timetable.txt   Regular timetable data (rooms, sections, slots)
│   └── bookings.txt    Saved makeup class bookings
└── support/            (on Junaid-Jahanzeb branch)
    ├── tools.h         Helper functions used by main.cpp
    ├── browser.h       Browser layout support used by main.cpp
    └── style.css       Styling for the layout page
```

## Who Did What

| Member | Contribution |
|---|---|
| Muhammad Saad Raza | Data files: `data/timetable.txt` and `data/bookings.txt` |
| Junaid Jahanzeb | Support files on `Junaid-Jahanzeb` branch: `support/tools.h`, `support/browser.h`, `support/style.css` |
| Ayesha Kanwal | Main code through PR #8 "CODE": `main.cpp` and `ClashBuster.exe` |
| Aleena Naseer | Layout through PR #7 "Added Layout": `index.html` and `main.exe` |

## Current Status

The project is almost complete. All four members have pushed their work:
- Data files are in the `data/` folder on main
- Layout (`index.html`) is merged on main
- Main code (`main.cpp`) is merged on main
- Support files are pushed on the `Junaid-Jahanzeb` branch and will be merged into main

## How to Run
Compile `main.cpp` in DevC++ or any C++ compiler and run it, or run `ClashBuster.exe` directly. Keep the `data/` folder with the program, because the timetable and bookings are read from `data/timetable.txt` and `data/bookings.txt`.
