#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <iostream>// used for input output in terminal to show errors
#include <string>//to use string data type 
#include <algorithm>//   makes code robust(case sensitive) 
#include <sstream>
#include <vector>
#include <chrono>//used for entry time,reservationtime,parking duration
#include <thread>
#include <iomanip>//
#include <ctime>//used to convert system time into readable clock time 
using namespace std;
using namespace sf;

const int FLOORS = 2;//amount of floors
const int SPOTS = 6;
const int WINDOW_WIDTH = 1200;
const int WINDOW_HEIGHT = 800;

// Parking status: 0 = empty, 1 = car, 2 = reserved, 3 = handicap, 4 = bike
int parking[FLOORS][SPOTS] = {0};
int bikeCount[FLOORS][SPOTS] = {0};
chrono::system_clock::time_point entryTime[FLOORS][SPOTS];
chrono::system_clock::time_point reserveTime[FLOORS][SPOTS];
int reserveDuration[FLOORS][SPOTS] = {0};
string vehicleNumber[FLOORS][SPOTS] = {""};
string vehicleType[FLOORS][SPOTS] = {""};

// GUI State
enum class AppState {
    MAIN_MENU,
    PARK_VEHICLE,
    REMOVE_VEHICLE,
    RESERVE_SPOT,
    SHOW_INFO
};

enum class ParkInputStep {
    NONE,
    ASK_HANDICAP,
    ASK_VEHICLE_TYPE,
    ASK_VEHICLE_NUMBER
};

AppState currentState = AppState::MAIN_MENU;
string inputText = "";
string statusMessage = "";
Color statusColor = Color::White;
int selectedFloor = -1;
int selectedSpot = -1;
bool waitingForInput = false;
string inputPrompt = "";
ParkInputStep parkStep = ParkInputStep::NONE;
bool isHandicapped = false;
string parkVehicleType = "";
string parkVehicleNumber = "";

// Initialize handicap spots
void initHandicapSpots() {
    for(int f = 0; f < FLOORS; f++) {
        parking[f][0] = 3;
        parking[f][1] = 3;
    }
    // Initialize entry times to epoch
    for(int f = 0; f < FLOORS; f++) {
        for(int s = 0; s < SPOTS; s++) {
            entryTime[f][s] = chrono::system_clock::time_point();
            reserveTime[f][s] = chrono::system_clock::time_point();
        }
    }
}

// Expire old reservations
void expireReservations() {
    auto now = chrono::system_clock::now();
    for(int f = 0; f < FLOORS; f++) {
        for(int s = 0; s < SPOTS; s++) {
            if(parking[f][s] == 2) {
                auto duration = chrono::duration_cast<chrono::hours>(now - reserveTime[f][s]).count();
                if(duration >= reserveDuration[f][s]) {
                    parking[f][s] = 0;
                    reserveTime[f][s] = chrono::system_clock::time_point();
                    reserveDuration[f][s] = 0;
                }
            }
        }
    }
}

// Get color for parking spot
Color getSpotColor(int status, int floor, int spot) {
    switch(status) {
        case 0: return Color(200, 200, 200); // Empty - Gray
        case 1: return Color(50, 200, 50);    // Car - Green
        case 2: return Color(200, 50, 200);   // Reserved - Magenta
        case 3: return Color(200, 50, 50);    // Handicap - Red
        case 4: return Color(200, 200, 50);   // Bike - Yellow
        default: return Color::White;
    }
}

// Draw parking lot visualization
void drawParkingLot(RenderWindow& window, Font& font) {
    const int spotSize = 80;
    const int spacing = 10;
    const int startX = 50;
    const int startY = 150;
    
    // Draw title
    Text title(font, "PARKING LOT SIMULATION", 32);
    title.setFillColor(Color::Cyan);
    title.setStyle(Text::Bold);
    title.setPosition(Vector2f(400, 20));
    window.draw(title);
    
    // Draw real time
    auto now = chrono::system_clock::now();
    auto time_t = chrono::system_clock::to_time_t(now);
    tm* localTime = localtime(&time_t);
    stringstream timeText;
    timeText << "Current Time: " << setfill('0') << setw(2) << localTime->tm_hour 
             << ":" << setw(2) << localTime->tm_min << ":" << setw(2) << localTime->tm_sec;
    Text timeDisplay(font, timeText.str(), 24);
    timeDisplay.setFillColor(Color::Yellow);
    timeDisplay.setPosition(Vector2f(50, 70));
    window.draw(timeDisplay);
    
    // Draw legend
    int legendY = 100;
    vector<pair<Color, string>> legend = {
        {Color(200, 200, 200), "Empty"},
        {Color(50, 200, 50), "Car"},
        {Color(200, 50, 200), "Reserved"},
        {Color(200, 50, 50), "Handicap"},
        {Color(200, 200, 50), "Bike"}
    };
    
    Text legendTitle(font, "Legend:", 18);
    legendTitle.setFillColor(Color::White);
    legendTitle.setPosition(Vector2f(850, legendY));
    window.draw(legendTitle);
    
    for(size_t i = 0; i < legend.size(); i++) {
        RectangleShape legendBox(Vector2f(20, 20));
        legendBox.setFillColor(legend[i].first);
        legendBox.setPosition(Vector2f(850, legendY + 30 + i * 25));
        window.draw(legendBox);
        
        Text legendText(font, legend[i].second, 16);
        legendText.setFillColor(Color::White);
        legendText.setPosition(Vector2f(880, legendY + 28 + i * 25));
        window.draw(legendText);
    }
    
    // Draw parking spots
    for(int f = 0; f < FLOORS; f++) {
        // Floor label
        stringstream floorLabel;
        floorLabel << "Floor " << (f + 1);
        Text floorText(font, floorLabel.str(), 20);
        floorText.setFillColor(Color::Cyan);
        floorText.setStyle(Text::Bold);
        floorText.setPosition(Vector2f(startX, startY + f * (spotSize + spacing + 40)));
        window.draw(floorText);
        
        for(int s = 0; s < SPOTS; s++) {
            int x = startX + s * (spotSize + spacing);
            int y = startY + 30 + f * (spotSize + spacing + 40);
            
            // Draw spot rectangle
            RectangleShape spot(Vector2f(spotSize, spotSize));
            Color spotColor = getSpotColor(parking[f][s], f, s);
            
            // Highlight selected spot
            if(selectedFloor == f && selectedSpot == s) {
                spot.setOutlineThickness(3);
                spot.setOutlineColor(Color::Yellow);
            } else {
                spot.setOutlineThickness(2);
                spot.setOutlineColor(Color::White);
            }
            
            spot.setFillColor(spotColor);
            spot.setPosition(Vector2f(x, y));
            window.draw(spot);
            
            // Draw spot label
            stringstream spotLabel;
            spotLabel << "S" << (s + 1);
            Text spotText(font, spotLabel.str(), 14);
            spotText.setFillColor(Color::Black);
            spotText.setPosition(Vector2f(x + 5, y + 5));
            window.draw(spotText);
            
            // Draw status icon
            string statusIcon = "";
            if(parking[f][s] == 1) statusIcon = "C";
            else if(parking[f][s] == 2) statusIcon = "R";
            else if(parking[f][s] == 3) statusIcon = "H";
            else if(parking[f][s] == 4) {
                statusIcon = "B";
                if(bikeCount[f][s] == 2) statusIcon = "B2";
            }
            
            if(!statusIcon.empty()) {
                Text iconText(font, statusIcon, 20);
                iconText.setFillColor(Color::Black);
                iconText.setStyle(Text::Bold);
                iconText.setPosition(Vector2f(x + spotSize/2 - 10, y + spotSize/2 - 10));
                window.draw(iconText);
            }
        }
    }
}

// Draw button
bool drawButton(RenderWindow& window, Font& font, float x, float y, float width, float height, 
                string text, Color bgColor, Color textColor) {
    RectangleShape button(Vector2f(width, height));
    button.setFillColor(bgColor);
    button.setPosition(Vector2f(x, y));
    window.draw(button);
    
    Text buttonText(font, text, 18);
    buttonText.setFillColor(textColor);
    FloatRect textBounds = buttonText.getLocalBounds();
    buttonText.setPosition(Vector2f(x + width/2 - textBounds.size.x/2, y + height/2 - textBounds.size.y/2));
    window.draw(buttonText);
    
    // Check if mouse is over button
    Vector2i mousePos = Mouse::getPosition(window);
    return (mousePos.x >= x && mousePos.x <= x + width && 
            mousePos.y >= y && mousePos.y <= y + height);
}

// Start parking process - asks for input
void startParkVehicle() {
    expireReservations();
    
    if(selectedFloor == -1 || selectedSpot == -1) {
        statusMessage = "Please select a spot first!";
        statusColor = Color::Red;
        return;
    }

    if(parking[selectedFloor][selectedSpot] == 1 || parking[selectedFloor][selectedSpot] == 4) {
        statusMessage = "Spot already occupied!";
        statusColor = Color::Red;
        return;
    }
    
    if(parking[selectedFloor][selectedSpot] == 2) {
        statusMessage = "Spot is reserved!";
        statusColor = Color::Red;
        return;
    }
    
    // Check if handicap spot
    if(parking[selectedFloor][selectedSpot] == 3) {
        // Start input process for handicap
        parkStep = ParkInputStep::ASK_HANDICAP;
        waitingForInput = true;
        inputText = "";
        inputPrompt = "Are you handicapped? (Y/N): ";
        statusMessage = "Handicap spot selected. " + inputPrompt;
        statusColor = Color::Yellow;
        return;
    }
    
    // Regular spot - ask vehicle type first
    parkStep = ParkInputStep::ASK_VEHICLE_TYPE;
    waitingForInput = true;
    inputText = "";
    inputPrompt = "Enter vehicle type (CAR or BIKE): ";
    statusMessage = inputPrompt;
    statusColor = Color::Cyan;
}

// Process parking input based on current step
void processParkInput() {
    if(parkStep == ParkInputStep::ASK_HANDICAP) {
        string response = inputText;
        transform(response.begin(), response.end(), response.begin(), ::toupper);
        
        if(response == "Y" || response == "YES") {
            isHandicapped = true;
            // Auto-allocate handicap spot
        bool parked = false;
            for(int hf = 0; hf < FLOORS && !parked; hf++) {
                for(int hs = 0; hs < 2 && !parked; hs++) {
                if(parking[hf][hs] == 3) {
                        parkStep = ParkInputStep::ASK_VEHICLE_NUMBER;
                        inputPrompt = "Enter vehicle number: ";
                        statusMessage = inputPrompt;
                        statusColor = Color::Cyan;
                        selectedFloor = hf;
                        selectedSpot = hs;
                    parked = true;
                    }
                }
            }
            if(!parked) {
                statusMessage = "No handicap spots available!";
                statusColor = Color::Red;
                waitingForInput = false;
                parkStep = ParkInputStep::NONE;
            }
        } else if(response == "N" || response == "NO") {
            statusMessage = "Cannot park in handicap spot if not handicapped!";
            statusColor = Color::Red;
            waitingForInput = false;
            parkStep = ParkInputStep::NONE;
            selectedFloor = -1;
            selectedSpot = -1;
        } else {
            statusMessage = "Invalid input! Enter Y or N: ";
            statusColor = Color::Red;
            inputText = "";
        }
    }
    else if(parkStep == ParkInputStep::ASK_VEHICLE_TYPE) {
        string type = inputText;
        transform(type.begin(), type.end(), type.begin(), ::toupper);
        
        if(type == "CAR" || type == "BIKE") {
            parkVehicleType = type;
            parkStep = ParkInputStep::ASK_VEHICLE_NUMBER;
            inputPrompt = "Enter vehicle number: ";
            statusMessage = inputPrompt;
            statusColor = Color::Cyan;
            inputText = "";
        } else {
            statusMessage = "Invalid type! Enter CAR or BIKE: ";
            statusColor = Color::Red;
            inputText = "";
        }
    }
    else if(parkStep == ParkInputStep::ASK_VEHICLE_NUMBER) {
        if(inputText.empty()) {
            statusMessage = "Vehicle number cannot be empty! Enter vehicle number: ";
            statusColor = Color::Red;
            return;
        }
        
        parkVehicleNumber = inputText;
        
        // Complete parking
        auto now = chrono::system_clock::now();
        if(parkVehicleType == "BIKE") {
            if(parking[selectedFloor][selectedSpot] == 0 || parking[selectedFloor][selectedSpot] == 3) {
                parking[selectedFloor][selectedSpot] = 4;
                bikeCount[selectedFloor][selectedSpot] = 1;
                entryTime[selectedFloor][selectedSpot] = now;
            } else if(parking[selectedFloor][selectedSpot] == 4) {
                if(bikeCount[selectedFloor][selectedSpot] < 2) {
                    bikeCount[selectedFloor][selectedSpot]++;
                    if(bikeCount[selectedFloor][selectedSpot] == 1) {
                        entryTime[selectedFloor][selectedSpot] = now;
                    }
                } else {
                    statusMessage = "Bike spot full! Select another spot.";
                    statusColor = Color::Red;
                    waitingForInput = false;
                    parkStep = ParkInputStep::NONE;
                    selectedFloor = -1;
                    selectedSpot = -1;
                    return;
                }
            }
        } else {
            parking[selectedFloor][selectedSpot] = 1;
            entryTime[selectedFloor][selectedSpot] = now;
        }
        
        vehicleNumber[selectedFloor][selectedSpot] = parkVehicleNumber;
        vehicleType[selectedFloor][selectedSpot] = parkVehicleType;
        
        statusMessage = parkVehicleType + " (" + parkVehicleNumber + ") parked successfully at Floor " + 
                       to_string(selectedFloor + 1) + ", Spot " + to_string(selectedSpot + 1);
        statusColor = Color::Green;
        
        // Reset
        waitingForInput = false;
        parkStep = ParkInputStep::NONE;
        inputText = "";
        selectedFloor = -1;
        selectedSpot = -1;
    }
}

// Handle removing a vehicle
void handleRemoveVehicle() {
    if(selectedFloor == -1 || selectedSpot == -1) {
        statusMessage = "Please select a spot with a vehicle!";
        statusColor = Color::Red;
        return;
    }
    
    if(parking[selectedFloor][selectedSpot] != 1 && parking[selectedFloor][selectedSpot] != 4) {
        statusMessage = "No vehicle at this spot!";
        statusColor = Color::Red;
        return;
    }

    auto now = chrono::system_clock::now();
    auto durationHours = chrono::duration_cast<chrono::hours>(now - entryTime[selectedFloor][selectedSpot]).count();
    // Minimum charge is 1 hour
    int duration = (durationHours < 1) ? 1 : durationHours;
    int total = (parking[selectedFloor][selectedSpot] == 1) ? duration * 50 : duration * 30;
    
    stringstream receipt;
    receipt << "Receipt: " << vehicleType[selectedFloor][selectedSpot] 
            << " - Duration: " << duration << " hrs - Total: Rs " << total;
    statusMessage = receipt.str();
    statusColor = Color::Cyan;
    
    // Check if this is a handicap spot (first 2 spots on each floor)
    bool isHandicapSpot = (selectedSpot < 2);
    
    if(parking[selectedFloor][selectedSpot] == 4) {
        bikeCount[selectedFloor][selectedSpot]--;
        if(bikeCount[selectedFloor][selectedSpot] == 0) {
            // Restore to handicap spot if it was one, otherwise empty
            parking[selectedFloor][selectedSpot] = isHandicapSpot ? 3 : 0;
        }
    } else {
        // Restore to handicap spot if it was one, otherwise empty
        parking[selectedFloor][selectedSpot] = isHandicapSpot ? 3 : 0;
    }
    
    entryTime[selectedFloor][selectedSpot] = chrono::system_clock::time_point();
    vehicleNumber[selectedFloor][selectedSpot] = "";
    vehicleType[selectedFloor][selectedSpot] = "";
    
    selectedFloor = -1;
    selectedSpot = -1;
}

// Handle reserving a spot
void handleReserveSpot() {
    if(selectedFloor == -1 || selectedSpot == -1) {
        statusMessage = "Please select a spot to reserve!";
        statusColor = Color::Red;
        return;
    }
    
    if(parking[selectedFloor][selectedSpot] == 1 || parking[selectedFloor][selectedSpot] == 4 || 
       parking[selectedFloor][selectedSpot] == 3) {
        statusMessage = "Cannot reserve this spot!";
        statusColor = Color::Red;
        return;
    }

    parking[selectedFloor][selectedSpot] = 2;
    reserveTime[selectedFloor][selectedSpot] = chrono::system_clock::now();
    reserveDuration[selectedFloor][selectedSpot] = 1;
    
    statusMessage = "Spot reserved for 1 hour!";
    statusColor = Color::Green;
    selectedFloor = -1;
    selectedSpot = -1;
}

// Handle spot click
void handleSpotClick(int floor, int spot) {
    selectedFloor = floor;
    selectedSpot = spot;
    
    stringstream info;
    info << "Selected: Floor " << (floor + 1) << ", Spot " << (spot + 1);
    
    if(parking[floor][spot] == 1 || parking[floor][spot] == 4) {
        auto now = chrono::system_clock::now();
        auto durationHours = chrono::duration_cast<chrono::hours>(now - entryTime[floor][spot]).count();
        int duration = (durationHours < 1) ? 1 : durationHours;
        int total = (parking[floor][spot] == 1) ? duration * 50 : duration * 30;
        info << " - " << vehicleType[floor][spot] << " (" << vehicleNumber[floor][spot] 
             << ") - Duration: " << duration << "h - Rs " << total;
    }
    
    statusMessage = info.str();
    statusColor = Color::White;
}

int main() {
    initHandicapSpots();
    
    RenderWindow window(VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Parking Management System");
    window.setFramerateLimit(60);
    
    Font font;
    // Try font paths for macOS, Windows and Linux
    vector<string> fontPaths = {
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "/Library/Fonts/Arial.ttf",
        "/System/Library/Fonts/Arial.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
    };
    
    bool fontLoaded = false;
    for(const string& path : fontPaths) {
        if(font.openFromFile(path)) {
            fontLoaded = true;
            break;
        }
    }
    
    if(!fontLoaded) {
        cerr << "Warning: Could not load font. Text may not display correctly." << endl;
    }
    
    while(window.isOpen()) {
        while(optional<Event> eventOpt = window.pollEvent()) {
            Event event = *eventOpt;
            if(event.getIf<Event::Closed>()) {
                window.close();
            }
            
            // Handle text input
            if(waitingForInput) {
                if(const auto* textEntered = event.getIf<Event::TextEntered>()) {
                    if(textEntered->unicode == '\b' && !inputText.empty()) {
                        // Backspace
                        inputText.pop_back();
                    } else if(textEntered->unicode == '\r' || textEntered->unicode == '\n') {
                        // Enter - submit input
                        processParkInput();
                    } else if(textEntered->unicode >= 32 && textEntered->unicode < 127) {
                        // Regular character
                        inputText += static_cast<char>(textEntered->unicode);
                    }
                }
            }
            
            if(const auto* mousePressed = event.getIf<Event::MouseButtonPressed>()) {
                if(mousePressed->button == Mouse::Button::Left && !waitingForInput) {
                    Vector2i mousePos = Mouse::getPosition(window);
                    
                    // Check parking spot clicks
                    const int spotSize = 80;
                    const int spacing = 10;
                    const int startX = 50;
                    const int startY = 180;
                    
                    for(int f = 0; f < FLOORS; f++) {
                        for(int s = 0; s < SPOTS; s++) {
                            int x = startX + s * (spotSize + spacing);
                            int y = startY + f * (spotSize + spacing + 40);
                            
                            if(mousePos.x >= x && mousePos.x <= x + spotSize &&
                               mousePos.y >= y && mousePos.y <= y + spotSize) {
                                handleSpotClick(f, s);
                                break;
                            }
                        }
                    }
                }
            }
        }
        
        window.clear(Color(30, 30, 50));
        
        // Expire old reservations periodically
        expireReservations();
        
        // Draw parking lot
        drawParkingLot(window, font);
        
        // Draw buttons
        float buttonY = 600;
        
        bool parkHover = drawButton(window, font, 50, buttonY, 150, 40, "Park Vehicle", 
                                   Color(50, 200, 50), Color::White);
        bool removeHover = drawButton(window, font, 220, buttonY, 150, 40, "Remove Vehicle", 
                                     Color(200, 50, 50), Color::White);
        bool reserveHover = drawButton(window, font, 390, buttonY, 150, 40, "Reserve Spot", 
                                       Color(200, 50, 200), Color::White);
        bool infoHover = drawButton(window, font, 560, buttonY, 150, 40, "Show Info", 
                                    Color(200, 150, 50), Color::White);
        
        // Handle button clicks (only if not waiting for input)
        if(Mouse::isButtonPressed(Mouse::Button::Left) && !waitingForInput) {
            if(parkHover) {
                startParkVehicle();
            } else if(removeHover) {
                handleRemoveVehicle();
            } else if(reserveHover) {
                handleReserveSpot();
            } else if(infoHover) {
                int freeCount = 0, filledCount = 0;
                for(int f = 0; f < FLOORS; f++) {
                    for(int s = 0; s < SPOTS; s++) {
                        if(parking[f][s] == 0) freeCount++;
                        if(parking[f][s] == 1 || parking[f][s] == 4) filledCount++;
                    }
                }
                stringstream info;
                info << "Free: " << freeCount << " | Filled: " << filledCount 
                     << " | Car: Rs50/hr | Bike: Rs30/hr";
                statusMessage = info.str();
                statusColor = Color::Cyan;
            }
        }
        
        // Draw input dialog if waiting for input
        if(waitingForInput) {
            // Draw semi-transparent overlay
            RectangleShape overlay(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
            overlay.setFillColor(Color(0, 0, 0, 180));
            window.draw(overlay);
            
            // Draw input box
            RectangleShape inputBox(Vector2f(600, 150));
            inputBox.setFillColor(Color(40, 40, 60));
            inputBox.setOutlineThickness(3);
            inputBox.setOutlineColor(Color::Cyan);
            inputBox.setPosition(Vector2f(300, 300));
            window.draw(inputBox);
            
            // Draw prompt
            Text promptText(font, inputPrompt, 20);
            promptText.setFillColor(Color::Yellow);
            promptText.setPosition(Vector2f(320, 320));
            window.draw(promptText);
            
            // Draw input text
            string displayText = inputText + "_"; // Cursor
            Text inputDisplay(font, displayText, 24);
            inputDisplay.setFillColor(Color::White);
            inputDisplay.setPosition(Vector2f(320, 360));
            window.draw(inputDisplay);
            
            // Draw instruction
            Text enterText(font, "Press ENTER to submit, BACKSPACE to delete", 16);
            enterText.setFillColor(Color(150, 150, 150));
            enterText.setPosition(Vector2f(320, 400));
            window.draw(enterText);
        }
        
        // Draw status message
        if(!statusMessage.empty()) {
            Text statusText(font, statusMessage, 18);
            statusText.setFillColor(statusColor);
            statusText.setPosition(Vector2f(50, 660));
            window.draw(statusText);
        }
        
        // Draw instructions (only if not waiting for input)
        if(!waitingForInput) {
            Text instructions(font, "Click on a parking spot to select it, then click an action button", 16);
            instructions.setFillColor(Color(150, 150, 150));
            instructions.setPosition(Vector2f(50, 720));
            window.draw(instructions);
        }
        
        window.display();
        
        // Small delay to prevent rapid button clicks
        this_thread::sleep_for(chrono::milliseconds(100));
    }
    
    return 0;
}
