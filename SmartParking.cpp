#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <sstream>
#include <fstream>
#include <string>
#include <limits>
#include <cstdlib>

using namespace std;

const int BIKE_SPOT = 1;
const int CAR_SPOT = 2;
class StateLock {
    CRITICAL_SECTION section;
public:
    StateLock() { InitializeCriticalSection(&section); }
    ~StateLock() { DeleteCriticalSection(&section); }
    void enter() { EnterCriticalSection(&section); }
    void leave() { LeaveCriticalSection(&section); }
};
class LockGuard {
    StateLock& lock;
public:
    LockGuard(StateLock& value) : lock(value) { lock.enter(); }
    ~LockGuard() { lock.leave(); }
};
string jsonEscape(const string& value) {
    string out;
    for (size_t i = 0; i < value.size(); ++i) {
        char c = value[i];
        if (c == '"' || c == '\\') out += '\\';
        if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out;
}
// Abstraction: subclasses provide their own vehicle details.
class Vehicle {
    string plate;
public:
    Vehicle(const string& p) : plate(p) {}
    virtual ~Vehicle() {}
    string getPlate() const { return plate; }
    virtual string getType() const = 0;
    virtual int getSpotType() const = 0;
    virtual int getRate() const = 0;
};
// Inheritance and polymorphism: Bike and Car implement the Vehicle interface.
class Bike : public Vehicle {
public:
    Bike(const string& p) : Vehicle(p) {}
    string getType() const { return "Bike"; }
    int getSpotType() const { return BIKE_SPOT; }
    int getRate() const { return 20; }
};
class Car : public Vehicle {
public:
    Car(const string& p) : Vehicle(p) {}
    string getType() const { return "Car"; }
    int getSpotType() const { return CAR_SPOT; }
    int getRate() const { return 40; }
};
// Encapsulation: callers change spot state through park/remove methods.
class ParkingSpot {
    int number, kind;
    bool occupied;
    string plate, vehicleType;
public:
    ParkingSpot() : number(0), kind(CAR_SPOT), occupied(false) {}
    void configure(int n, int k) { number = n; kind = k; }
    int getNumber() const { return number; }
    int getKind() const { return kind; }
    bool isOccupied() const { return occupied; }
    string getPlate() const { return plate; }
    string getVehicleType() const { return vehicleType; }
    void park(const Vehicle& v) {
        occupied = true; plate = v.getPlate(); vehicleType = v.getType();
    }
    void remove() { occupied = false; plate.clear(); vehicleType.clear(); }
};

class ParkingLot {
    ParkingSpot spots[8];
    mutable StateLock stateLock;

    int findVehicle(const string& plate) const {
        for (int i = 0; i < 8; ++i)
            if (spots[i].isOccupied() && spots[i].getPlate() == plate) return i;
        return -1;
    }
public:
    ParkingLot() {
        for (int i = 0; i < 8; ++i)
            spots[i].configure(i + 1, i < 3 ? BIKE_SPOT : CAR_SPOT);
    }

    bool parkVehicle(const Vehicle& v) {
        LockGuard guard(stateLock);
        if (findVehicle(v.getPlate()) != -1) {
            cout << "That vehicle is already in the parking lot.\n"; return false;
        }
        int best = -1, bestScore = 100000;
        for (int i = 0; i < 8; ++i) {
            if (spots[i].isOccupied()) continue;
            int penalty = 0;
            if (v.getSpotType() == CAR_SPOT && spots[i].getKind() == BIKE_SPOT) penalty = 1000;
            else if (v.getSpotType() == BIKE_SPOT && spots[i].getKind() == CAR_SPOT) penalty = 10;
            int score = penalty + spots[i].getNumber();
            if (score < bestScore) { bestScore = score; best = i; }
        }
        if (best < 0 || bestScore >= 1000) {
            cout << "No suitable spot is available.\n"; return false;
        }
        spots[best].park(v);
        cout << v.getType() << " parked in spot #" << spots[best].getNumber() << ".\n";
        return true;
    }

    bool parkByType(const string& plate, const string& type) {
        if (type == "Bike") { Bike v(plate); return parkVehicle(v); }
        if (type == "Car") { Car v(plate); return parkVehicle(v); }
        return false;
    }

    bool checkoutVehicle(const string& plate, int hours) {
        LockGuard guard(stateLock);
        int i = findVehicle(plate);
        if (i < 0) { cout << "Vehicle not found.\n"; return false; }
        int rate = spots[i].getVehicleType() == "Bike" ? 20 : 40;
        cout << "Checked out from spot #" << spots[i].getNumber()
             << ". Parking fee: Rs. " << rate * hours << "\n";
        spots[i].remove();
        return true;
    }

    void reset() {
        LockGuard guard(stateLock);
        for (int i = 0; i < 8; ++i) spots[i].remove();
    }

    string getStateJson() {
        LockGuard guard(stateLock);
        ostringstream out;
        out << "{\"spots\":[";
        for (int i = 0; i < 8; ++i) {
            if (i) out << ",";
            out << "{\"number\":" << spots[i].getNumber()
                << ",\"kind\":\"" << (spots[i].getKind() == BIKE_SPOT ? "Bike" : "Car")
                << "\",\"occupied\":" << (spots[i].isOccupied() ? "true" : "false")
                << ",\"plate\":\"" << jsonEscape(spots[i].getPlate())
                << "\",\"vehicleType\":\"" << jsonEscape(spots[i].getVehicleType()) << "\"}";
        }
        out << "]}";
        return out.str();
    }

    void showStatus() {
        cout << "\n------ SMART PARKING LOT ------\n";
        for (int i = 0; i < 8; ++i) {
            cout << "Spot " << spots[i].getNumber() << " ("
                 << (spots[i].getKind() == BIKE_SPOT ? "Bike" : "Car") << "): ";
            if (spots[i].isOccupied()) cout << spots[i].getVehicleType() << " - " << spots[i].getPlate() << "\n";
            else cout << "Available\n";
        }
    }
};

string decode(const string& value) {
    string out;
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '+') out += ' ';
        else if (value[i] == '%' && i + 2 < value.size()) {
            unsigned int code = 0;
            istringstream hex(value.substr(i + 1, 2)); hex >> std::hex >> code;
            out += static_cast<char>(code); i += 2;
        } else out += value[i];
    }
    return out;
}

string getFormValue(const string& body, const string& key) {
    size_t start = 0;
    while (start < body.size()) {
        size_t end = body.find('&', start); if (end == string::npos) end = body.size();
        size_t eq = body.find('=', start);
        if (eq != string::npos && eq < end && body.substr(start, eq - start) == key)
            return decode(body.substr(eq + 1, end - eq - 1));
        start = end + 1;
    }
    return "";
}

void sendResponse(SOCKET client, const string& status, const string& type, const string& body) {
    ostringstream h;
    h << "HTTP/1.1 " << status << "\r\nContent-Type: " << type
      << "\r\nContent-Length: " << body.size()
      << "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
    string response = h.str() + body;
    size_t sent = 0;
    while (sent < response.size()) {
        int n = send(client, response.c_str() + sent, static_cast<int>(response.size() - sent), 0);
        if (n <= 0) break;
        sent += n;
    }
}

bool receiveRequest(SOCKET client, string& request) {
    char buffer[4096]; size_t headerEnd = string::npos; int length = 0;
    while (request.size() < 65536) {
        if (headerEnd != string::npos && request.size() >= headerEnd + 4 + length) return true;
        int n = recv(client, buffer, sizeof(buffer), 0); if (n <= 0) return false;
        request.append(buffer, n);
        if (headerEnd == string::npos) {
            headerEnd = request.find("\r\n\r\n");
            if (headerEnd != string::npos) {
                string headers = request.substr(0, headerEnd);
                size_t at = headers.find("Content-Length:");
                if (at != string::npos) length = atoi(headers.c_str() + at + 15);
            }
        }
    }
    return false;
}

void handleRequest(SOCKET client, ParkingLot& lot) {
    string request;
    if (!receiveRequest(client, request)) { sendResponse(client, "400 Bad Request", "text/plain", "Bad request"); return; }
    size_t split = request.find("\r\n\r\n");
    istringstream line(request.substr(0, split));
    string method, path, version; line >> method >> path >> version;
    string body = request.substr(split + 4);
    if (method == "GET" && (path == "/" || path == "/index.html")) {
        ifstream file("SmartParkingDashboard.html", ios::binary);
        if (!file) { sendResponse(client, "404 Not Found", "text/plain", "Keep SmartParkingDashboard.html beside the program."); return; }
        ostringstream page; page << file.rdbuf();
        sendResponse(client, "200 OK", "text/html; charset=utf-8", page.str());
    } else if (method == "GET" && path == "/api/state") {
        sendResponse(client, "200 OK", "application/json", lot.getStateJson());
    } else if (method == "POST" && path == "/api/park") {
        string plate = getFormValue(body, "plate"), type = getFormValue(body, "type");
        bool ok = !plate.empty() && lot.parkByType(plate, type);
        string result = string("{\"ok\":") + (ok ? "true" : "false") + ",\"state\":" + lot.getStateJson() + "}";
        sendResponse(client, "200 OK", "application/json", result);
    } else if (method == "POST" && path == "/api/checkout") {
        string plate = getFormValue(body, "plate"), textHours = getFormValue(body, "hours");
        int hours = atoi(textHours.c_str());
        bool ok = !plate.empty() && hours > 0 && hours <= 1000 && lot.checkoutVehicle(plate, hours);
        string result = string("{\"ok\":") + (ok ? "true" : "false") + ",\"state\":" + lot.getStateJson() + "}";
        sendResponse(client, "200 OK", "application/json", result);
    } else if (method == "POST" && path == "/api/reset") {
        lot.reset(); sendResponse(client, "200 OK", "application/json", "{\"ok\":true}");
    } else sendResponse(client, "404 Not Found", "text/plain", "Not found");
}

struct ServerContext { ParkingLot* lot; volatile LONG stop; };

DWORD WINAPI webServer(LPVOID data) {
    ServerContext* context = static_cast<ServerContext*>(data);
    WSADATA wsa; if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;
    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == INVALID_SOCKET) { WSACleanup(); return 1; }
    sockaddr_in address; address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); address.sin_port = htons(8765);
    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR || listen(server, 8) == SOCKET_ERROR) {
        closesocket(server); WSACleanup(); return 1;
    }
    cout << "Dashboard server ready at http://127.0.0.1:8765\n";
    while (InterlockedCompareExchange(&context->stop, 0, 0) == 0) {
        fd_set readers; FD_ZERO(&readers); FD_SET(server, &readers);
        timeval timeout; timeout.tv_sec = 0; timeout.tv_usec = 250000;
        int ready = select(0, &readers, NULL, NULL, &timeout);
        if (ready == 0) continue; if (ready == SOCKET_ERROR) break;
        SOCKET client = accept(server, NULL, NULL); if (client == INVALID_SOCKET) continue;
        handleRequest(client, *context->lot); shutdown(client, SD_SEND); closesocket(client);
    }
    closesocket(server); WSACleanup(); return 0;
}

int readNumber(const string& prompt, int minValue, int maxValue) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= minValue && value <= maxValue) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); return value;
        }
        cout << "Enter a number from " << minValue << " to " << maxValue << ".\n";
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

void waitForDemoStep() {
    string input;
    cout << "Press Enter to advance the live demo...";
    getline(cin, input);
}

void runLiveDemo(ParkingLot& lot) {
    Bike bike("DEMO-B1");
    Car car("DEMO-C1");
    cout << "\nLIVE DEMO: watch the browser map update after each action.\n";
    waitForDemoStep();
    cout << "Bike DEMO-B1 arrives.\n";
    lot.parkVehicle(bike);
    waitForDemoStep();
    cout << "Car DEMO-C1 arrives.\n";
    lot.parkVehicle(car);
    waitForDemoStep();
    cout << "Car DEMO-C1 checks out after two hours.\n";
    lot.checkoutVehicle("DEMO-C1", 2);
    cout << "Live demo complete.\n";
}

int main() {
    ParkingLot lot; ServerContext context; context.lot = &lot; context.stop = 0;
    HANDLE server = CreateThread(NULL, 0, webServer, &context, 0, NULL);
    cout << "SMART PARKING SYSTEM\nBrowser dashboard: http://127.0.0.1:8765\n";
    cout << "Keep SmartParkingDashboard.html beside this program.\n";
    if (server == NULL) cout << "Could not start the dashboard server.\n";
    int choice;
    do {
        cout << "\n1. Park vehicle\n2. Check out vehicle\n3. View lot\n4. Run live demo\n5. Clear lot\n6. Exit\n";
        choice = readNumber("Choose: ", 1, 6);
        if (choice == 1) {
            int type = readNumber("Vehicle (1 Bike, 2 Car): ", 1, 2);
            string plate; cout << "Plate number: "; getline(cin, plate);
            if (type == 1) { Bike v(plate); lot.parkVehicle(v); }
            else { Car v(plate); lot.parkVehicle(v); }
        } else if (choice == 2) {
            string plate; cout << "Plate number: "; getline(cin, plate);
            int hours = readNumber("Hours parked: ", 1, 1000); lot.checkoutVehicle(plate, hours);
        } else if (choice == 3) lot.showStatus();
        else if (choice == 4) runLiveDemo(lot);
        else if (choice == 5) lot.reset();
    } while (choice != 6);
    if (server != NULL) { InterlockedExchange(&context.stop, 1); WaitForSingleObject(server, 1000); CloseHandle(server); }
    return 0;
}
