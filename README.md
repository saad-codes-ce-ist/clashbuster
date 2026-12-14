# ClashBuster

Makeup class ka slot, ab zero clash.

ClashBuster is a makeup class slot booking system built in basic C++ as a Programming Fundamentals semester project (Group 4, Institute of Space Technology).

## The Problem
- Two teachers can book the same room at the same time through CR/GR and both arrive for the class.
- A makeup class can clash with another section's regular timetable class because nobody checks.
- It is hard to know which room is free at what time.

## Features
- Book a makeup class slot only after checking clashes with existing bookings and the regular timetable
- View all bookings and cancel a booking
- Search bookings by teacher or by room
- See which rooms are free at a given day and time
- Bookings are saved in a text file, so data is not lost when the program closes

## Concepts Used (Basic C++ Only)
- Structures (struct Booking)
- Pointers and dynamic array of bookings
- Functions
- File handling (ofstream / ifstream)
- Loops, arrays and if/else

## Group Members (Group 4)
- Member 1 (Clash Engine): Muhammad Saad Raza
- Member 2 (Booking Operations): Junaid Jahanzeb
- Member 3 (Search and Free Rooms): Ayesha Kanwal
- Member 4 (File Handling and Main): Aleena Naseer

## How to Run
Compile clashbuster.cpp in DevC++ or any C++ compiler and run it. Keep timetable.txt in the same folder as the program.
