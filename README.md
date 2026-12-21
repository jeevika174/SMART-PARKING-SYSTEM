# Smart Parking Management System

A C++-based smart parking management application with a browser-based dashboard.

## Overview

This project manages an 8-space parking lot:
- 3 parking spaces are designated for bikes.
- 5 parking spaces are designated for cars.
- Vehicles are registered using their number plates.
- The system assigns an available space suitable for the vehicle type.
- Vehicles can be checked out, with parking fees calculated based on parking duration.
- A browser dashboard displays parking occupancy and vehicle details.

## Technologies Used

- C++
- Windows Sockets (Winsock)
- HTML
- CSS
- JavaScript
- Local HTTP server and JSON API

## Features

- Separate Bike and Car vehicle types using inheritance and polymorphism.
- Parking-space allocation and occupancy tracking.
- Duplicate vehicle-entry prevention.
- Vehicle checkout and parking-fee calculation:
  - Bike: Rs. 20/hour
  - Car: Rs. 40/hour
- Thread-safe access to parking-lot state.
- Browser dashboard with occupancy statistics, a parking-space map, vehicle details and activity display.
- Demo mode and reset option.

## Project Structure

```text
Smart-Parking-Management-System/
├── SmartParking.cpp
├── SmartParkingDashboard.html
├── SmartParkingConnected.dev
└── README.md
```

## Requirements

- Windows operating system
- A C++ compiler with Windows SDK and Winsock support
- A web browser

## How to Build and Run

The C++ source uses Windows-specific APIs (`windows.h` and `winsock2.h`) and requires the Winsock library (`ws2_32`).

1. Open `SmartParkingConnected.dev` in a compatible Dev-C++ installation, or create a C++ console project and add `SmartParking.cpp`.
2. Make sure the linker is configured to include `ws2_32`.
3. Build and run the C++ program.
4. Keep `SmartParkingDashboard.html` in the same working directory as the generated executable.
5. Open the following address in a browser:

   `http://127.0.0.1:8765`

The C++ program also provides a console menu for parking a vehicle, checking out, viewing the parking lot, running a demo and clearing the lot.

## Dashboard Communication

The dashboard communicates with the C++ application through local API endpoints, including:

- `/api/state`
- `/api/park`
- `/api/checkout`
- `/api/reset`

The server binds to `127.0.0.1`, so the application is intended for a local demonstration on the same computer.

## Notes and Limitations

- Parking information is stored in memory and is cleared when the program is restarted.
- The source code uses Windows-specific APIs and will not compile unchanged on Linux or macOS.

## Author

Add your name and any project/team details here.
