#include <iostream>
#include <string>
#include <algorithm>
#include <chrono>
#include <thread>
using namespace std;

const int FLOORS = 2;
const int SPOTS = 6;
const int SIMULATED_HOUR = 30; // 30 seconds = 1 hour for demo

// Parking status
// 0 = empty, 1 = car, 2 = reserved, 3 = handicap, 4 = bike
int parking[FLOORS][SPOTS] = {0};

// Bikes per spot
int bikeCount[FLOORS][SPOTS] = {0};

// Entry times
int entryTime[FLOORS][SPOTS] = {0};

// Reservation info
int reserveTime[FLOORS][SPOTS] = {0};
int reserveDuration[FLOORS][SPOTS] = {0};

// Vehicle info
string vehicleNumber[FLOORS][SPOTS] = {""};
string vehicleType[FLOORS][SPOTS] = {""};

// Current simulated time
int currentTime = 10;

// Initialize handicap spots (first 2 spots per floor)
void initHandicapSpots() {
    for(int f = 0; f < FLOORS; f++)
        parking[f][0] = 3, parking[f][1] = 3;
}

// Expire old reservations
void expireReservations() {
    for(int f = 0; f < FLOORS; f++) {
        for(int s = 0; s < SPOTS; s++) {
            if(parking[f][s] == 2) {
                int duration = currentTime - reserveTime[f][s];
                if(duration < 0) duration += 24;
                if(duration >= reserveDuration[f][s]) {
                    parking[f][s] = 0;
                    reserveTime[f][s] = 0;
                    reserveDuration[f][s] = 0;
                    cout << "Reservation expired at Floor " << f+1 << ", Spot " << s+1 << endl;
                }
            }
        }
    }
}

// Display parking map
void showParking() {
    expireReservations();
    cout << "\nParking Map:\n";
    cout << "[ ] Empty  [C] Car  [B1] 1 Bike  [B2] 2 Bikes  [R] Reserved  [H] Handicap\n";
    for(int f = 0; f < FLOORS; f++) {
        cout << "Floor " << f+1 << ": ";
        for(int s = 0; s < SPOTS; s++) {
            if(parking[f][s] == 0) cout << "[ ]";
            else if(parking[f][s] == 1) cout << "[C]";
            else if(parking[f][s] == 2) cout << "[R]";
            else if(parking[f][s] == 3) cout << "[H]";
            else if(parking[f][s] == 4) {
                if(bikeCount[f][s] == 1) cout << "[B1]";
                else cout << "[B2]";
            }
        }
        cout << endl;
    }
}

// Forward declaration (defined below)
int getValidatedInt(int minVal, int maxVal);

// Reserve a spot (fixed 1-hour reservation)
void reserveSpot() {
    int f, s;
    cout << "Enter floor to reserve (1-" << FLOORS << "): ";
    f = getValidatedInt(1, FLOORS) - 1;
    cout << "Enter spot to reserve (1-" << SPOTS << "): ";
    s = getValidatedInt(1, SPOTS) - 1;

    if(parking[f][s] != 0) {
        cout << "Cannot reserve this spot!\n";
        return;
    }

    parking[f][s] = 2;
    reserveTime[f][s] = currentTime;
    reserveDuration[f][s] = 1; // 1 simulated hour
    cout << "Spot reserved successfully for 1 hour.\n";
}

// Show free spaces
void showFreeSpaces() {
    expireReservations();
    cout << "\nFree Spaces:\n";
    for(int f = 0; f < FLOORS; f++)
        for(int s = 0; s < SPOTS; s++)
            if(parking[f][s] == 0)
                cout << "Floor " << f+1 << " Spot " << s+1 << endl;
}

// Show filled spaces
void showFilledSpaces() {
    cout << "\nFilled Spaces:\n";
    for(int f = 0; f < FLOORS; f++)
        for(int s = 0; s < SPOTS; s++)
            if(parking[f][s] == 1 || parking[f][s] == 4)
                cout << "Floor " << f+1 << " Spot " << s+1
                     << " (" << vehicleType[f][s]
                     << ", Number: " << vehicleNumber[f][s]
                     << ", Entry: " << entryTime[f][s] << " hrs)\n";
}

// Helper to validate integer input
int getValidatedInt(int minVal, int maxVal) {
    int x;
    while(true) {
        cin >> x;
        if(cin.fail() || x < minVal || x > maxVal) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid input! Try again: ";
        } else break;
    }
    return x;
}

// Helper to get vehicle type robustly
string getVehicleType() {
    string type;
    while(true) {
        cin >> type;
        transform(type.begin(), type.end(), type.begin(), ::toupper);
        if(type == "CAR" || type == "BIKE") break;
        cout << "Invalid type! Enter CAR or BIKE: ";
    }
    return type;
}

// Park a vehicle
void parkVehicle() {
    expireReservations();
    string num = "", type;
    int f, s;

    cout << "Are you handicapped? (Y/N): ";
    char handicapped;
    cin >> handicapped;
    handicapped = toupper(handicapped);

    if(handicapped == 'Y') {
        bool parked = false;
        for(int hf = 0; hf < FLOORS && !parked; hf++)
            for(int hs = 0; hs < 2 && !parked; hs++)
                if(parking[hf][hs] == 3) {
                    type = "CAR";
                    cout << "Enter vehicle number: ";
                    cin >> num;
                    parking[hf][hs] = 1;
                    entryTime[hf][hs] = currentTime;
                    vehicleNumber[hf][hs] = num;
                    vehicleType[hf][hs] = type;
                    cout << "Handicapped spot allocated at Floor " << hf+1 << ", Spot " << hs+1 << endl;
                    parked = true;
                }
        if(!parked) cout << "No handicap spots available!\n";
        return;
    }

    cout << "Enter your vehicle type (CAR or BIKE): ";
    type = getVehicleType();
    cout << "Enter your vehicle number: ";
    cin >> num;

    bool parked = false;
    while(!parked) {
        cout << "Enter desired floor (1-" << FLOORS << "): ";
        f = getValidatedInt(1, FLOORS)-1;
        cout << "Enter desired spot (1-" << SPOTS << "): ";
        s = getValidatedInt(1, SPOTS)-1;

        if(parking[f][s] == 3) {
            cout << "Handicap spot! Cannot park here.\n";
        } else if(parking[f][s] == 1) {
            cout << "Car already parked here! Select another spot.\n";
        } else if(parking[f][s] == 2) {
            cout << "Spot is reserved! Select another spot.\n";
        } else if(type == "BIKE" && parking[f][s] == 4 && bikeCount[f][s] == 2) {
            cout << "Bike spot full! Select another spot.\n";
        } else if(type == "CAR" && parking[f][s] != 0) {
            cout << "Spot unavailable! Select another spot.\n";
        } else {
            parked = true;
        }
    }

    if(type == "BIKE") {
        if(parking[f][s] == 0) {
            parking[f][s] = 4;
            bikeCount[f][s] = 1;
            entryTime[f][s] = currentTime; // only first bike sets time
        } else if(parking[f][s] == 4) {
            bikeCount[f][s]++;
            if(bikeCount[f][s] == 1) entryTime[f][s] = currentTime;
        }
    } else {
        parking[f][s] = 1;
        entryTime[f][s] = currentTime;
    }

    vehicleNumber[f][s] = num;
    vehicleType[f][s] = type;
    cout << type << " parked at Floor " << f+1 << ", Spot " << s+1 << endl;
}

// Remove vehicle
void removeVehicle() {
    int f, s;
    cout << "Enter floor (1-" << FLOORS << "): ";
    f = getValidatedInt(1, FLOORS)-1;
    cout << "Enter spot (1-" << SPOTS << "): ";
    s = getValidatedInt(1, SPOTS)-1;

    if(parking[f][s] != 1 && parking[f][s] != 4) {
        cout << "No vehicle parked here!\n";
        return;
    }

    int duration = currentTime - entryTime[f][s];
    if(duration < 0) duration += 24;
    if(duration < 1) duration = 1; // minimum charge is 1 hour

    int total = 0;
    if(parking[f][s] == 4) total = duration * 30;
    else total = duration * 50;

    cout << "\n========================\n";
    cout << "Vehicle: " << vehicleType[f][s] << "\n";
    cout << "Number: " << vehicleNumber[f][s] << "\n";
    cout << "Duration: " << duration << " hours\n";
    cout << "Total Amount: Rs " << total << "\n";
    cout << "========================\n";

    bool isHandicapSpot = (s < 2); // first 2 spots on each floor are handicap spots
    if(parking[f][s] == 4) {
        bikeCount[f][s]--;
        if(bikeCount[f][s] == 0) parking[f][s] = 0;
    } else parking[f][s] = isHandicapSpot ? 3 : 0;

    entryTime[f][s] = 0;
    vehicleNumber[f][s] = "";
    vehicleType[f][s] = "";
}

// Pricing & timing
void showCarCharges() { cout << "\nCar: Rs 50 per hour\n"; }
void showBikeCharges() { cout << "\nBike: Rs 30 per hour\n"; }

void estimatePrice() {
    string type;
    int hours;
    cout << "Enter vehicle type (CAR or BIKE): ";
    type = getVehicleType();
    cout << "Enter expected parking time (hours): ";
    hours = getValidatedInt(1, 24);

    if(type == "CAR") cout << "Estimated Price: Rs " << hours * 50 << "\n";
    else cout << "Estimated Price: Rs " << hours * 30 << "\n";
}

void currentCharges() {
    int f, s;
    cout << "Enter floor (1-" << FLOORS << "): ";
    f = getValidatedInt(1, FLOORS)-1;
    cout << "Enter spot (1-" << SPOTS << "): ";
    s = getValidatedInt(1, SPOTS)-1;

    if(parking[f][s] != 1 && parking[f][s] != 4) {
        cout << "No vehicle parked here!\n";
        return;
    }

    int duration = currentTime - entryTime[f][s];
    if(duration < 0) duration += 24;
    if(duration < 1) duration = 1; // minimum charge is 1 hour
    int total = (parking[f][s]==1) ? duration*50 : duration*30;

    cout << "\nCurrent Charges:\n";
    cout << "Vehicle: " << vehicleType[f][s] << "\n";
    cout << "Number: " << vehicleNumber[f][s] << "\n";
    cout << "Duration: " << duration << " hours\n";
    cout << "Total Amount: Rs " << total << "\n";
}

// Main program
int main() {
    initHandicapSpots();
    char choice;

    while(true) {
        cout << "\n================================\n";
        cout << " Current Time: " << currentTime << ":00 hrs\n";
        cout << "================================\n";
        cout << "--- Parking Menu ---\n";
        cout << "M. Show Parking Map\n";
        cout << "P. Park Vehicle\n";
        cout << "R. Remove Vehicle\n";
        cout << "F. Show Free Spaces\n";
        cout << "L. Show Filled Spaces\n";
        cout << "S. Reserve Spot\n";
        cout << "C. Pricing & Timing Menu\n";
        cout << "T. Increase Time (simulate +1 hour)\n";
        cout << "E. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;
        choice = toupper(choice);

        switch(choice) {
            case 'M': showParking(); break;
            case 'P': parkVehicle(); break;
            case 'R': removeVehicle(); break;
            case 'F': showFreeSpaces(); break;
            case 'L': showFilledSpaces(); break;
            case 'S': reserveSpot(); break;
            case 'C': {
                int sub;
                cout << "\n--- Pricing & Timing Menu ---\n";
                cout << "1. Car Charges\n";
                cout << "2. Bike Charges\n";
                cout << "3. Price Estimator\n";
                cout << "4. Current Charges for Parked Vehicle\n";
                cout << "0. Back\n";
                cout << "Enter choice: ";
                sub = getValidatedInt(0,4);
                if(sub == 1) showCarCharges();
                else if(sub == 2) showBikeCharges();
                else if(sub == 3) estimatePrice();
                else if(sub == 4) currentCharges();
                break;
            }
            case 'T':
                currentTime = (currentTime + 1) % 24;
                cout << "\n[ Time Increased! ] Current Time = " << currentTime << ":00 hrs\n";
                break;
            case 'E': return 0;
            default: cout << "Invalid choice.\n";
        }
    }
}