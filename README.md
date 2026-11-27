# Parking Lot Management System

A two-floor parking lot simulator in C++. Group project for CS101 (Computing and AI) at GIKI, Fall 2025.

It comes in two versions:

- **`gui/`** is the final version: a clickable desktop app built with SFML 3.
- **`console/`** is the earlier text-menu version. It runs anywhere with just a C++ compiler.

The idea came from a physics project at the same time, where our group built a physical parking lot model on Arduino. We rebuilt the same logic in software.

## Features

- **Two floors, six spots each**, shown as a colour-coded grid (GUI) or a text map (console).
- **Cars and bikes:** a car takes a whole spot, and up to two bikes can share one.
- **Handicap spots:** the first two spots on each floor are kept for handicapped drivers only.
- **Reservations:** a spot can be reserved, and the reservation expires on its own once its time runs out.
- **Billing:** when a vehicle leaves, it gets a receipt based on how long it stayed. Cars pay Rs 50/hour and bikes Rs 30/hour, with a 1-hour minimum.
- **Price tools (console):** estimate a price before parking, or check what a parked vehicle owes so far.

## How it works

The lot is stored in 2D arrays indexed by `[floor][spot]`: one for each spot's status (empty, car, reserved, handicap, bike), plus arrays for bike count, vehicle number, vehicle type, entry time and reservation time.

- The **GUI version** uses `std::chrono` for real timestamps, and a small state machine (`AppState`, `ParkInputStep`) to walk the user through menus and input dialogs with mouse and keyboard events.
- The **console version** runs on a simulated clock. Pressing `T` moves time forward one hour, so you can test billing and reservation expiry without waiting.

## Build and run

**Console version** (any C++17 compiler):
```
g++ -std=c++17 console/parking_console.cpp -o parking_console
./parking_console
```

**GUI version** (needs SFML 3; on macOS: `brew install sfml`):
```
g++ -std=c++17 gui/parking_gui.cpp -o parking_gui -lsfml-graphics -lsfml-window -lsfml-system
./parking_gui
```
On macOS, add `-I/opt/homebrew/include -L/opt/homebrew/lib` if the compiler can't find SFML.

## Extension added after the course (Nov 2026): simulating a busy day

After the course I wrote a simulation to check whether the lot's rules actually work well. It was added later and wasn't part of the group coursework.

`simulation/simulate_lot.py` runs 3,000 simulated days under the same rules as the program: 2 floors of 6 spots, handicap spots, bikes sharing spots, and the same rates. Arrivals are random, peaking in the morning and evening, and stay lengths are random too. It compares three versions of the rules:

| Rules | Vehicles turned away | Handicapped drivers turned away | Handicap spots in use | Revenue/day |
|---|---|---|---|---|
| As built (4 handicap spots, bikes share) | 18.7% | 0.0% | 7.0% | Rs 4,796 |
| Only 2 handicap spots | 9.4% | 3.1% | 13.2% | Rs 5,361 |
| No bike sharing | 25.9% | 0.0% | 7.0% | Rs 4,405 |

**What this shows:** with these assumptions, the 4 handicap spots sit empty 93% of the time while almost 1 in 5 drivers is turned away. Halving them to 2 cuts turn-aways in half and raises revenue by about 12%, but about 3% of handicapped drivers then find no spot. That's a trade-off a parking operator has to decide on, not something code can settle. Letting bikes share spots clearly helps: without it, turn-aways rise to 26%.

**Limits:** arrival rates, the 30% bike share, the 5% handicapped share and the 2.5-hour average stay are assumptions, not measured data. They're all set at the top of the script, so other scenarios are easy to test.

```
python simulation/simulate_lot.py
```

## Possible next steps

More floors, saving the lot to a file between runs, variable reservation lengths, and separate admin and user roles.
