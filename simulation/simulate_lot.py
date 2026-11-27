"""
How well do the lot's rules work on a busy day?

This simulates a day of arrivals at the same lot the C++ program manages
(2 floors x 6 spots, first 2 spots per floor kept for handicapped drivers,
up to 2 bikes per spot, Rs 50/hour for cars and Rs 30/hour for bikes,
1-hour minimum), and compares a few versions of the rules:

  - current:        the rules as built (4 handicap spots, bikes share spots)
  - 2_handicap:     only 1 handicap spot per floor (2 in total)
  - no_bike_share:  each bike takes a whole spot

For each version it measures, averaged over many simulated days:
  - turned away:          vehicles that found no usable spot
  - handicapped turned away: handicapped drivers who found no handicap spot
  - handicap spot use:    how much of the time handicap spots are occupied
  - revenue per day

Arrival rates, vehicle mix and stay lengths are ASSUMPTIONS (see below),
not measured data. Change them to test other scenarios.
"""

import random
import statistics

# --- Lot settings (same as the C++ program) ---
FLOORS, SPOTS_PER_FLOOR = 2, 6
RATE = {"car": 50, "bike": 30}       # Rs per hour
BIKES_PER_SPOT = 2

# --- ASSUMPTIONS about demand ---
OPEN_HOURS = 14                      # lot open 8:00 to 22:00
ARRIVALS_PER_HOUR = [2, 4, 6, 6, 4, 3, 3, 4, 5, 5, 3, 2, 1, 1]  # busy morning and evening
P_BIKE = 0.30                        # share of arrivals that are bikes
P_HANDICAP = 0.05                    # share of car drivers who are handicapped
MEAN_STAY_HOURS = 2.5                # stays follow an exponential distribution
DAYS = 3000                          # simulated days per scenario


def make_lot(handicap_per_floor):
    """Each spot: kind ('normal'/'handicap') and a list of (vehicle, leave_time)."""
    lot = []
    for _ in range(FLOORS):
        for s in range(SPOTS_PER_FLOOR):
            kind = "handicap" if s < handicap_per_floor else "normal"
            lot.append({"kind": kind, "parked": []})
    return lot


def find_spot(lot, vehicle, handicapped, bike_share):
    """Same priorities as the program: handicapped drivers use handicap spots,
    everyone else uses normal spots, bikes can share a spot with one other bike."""
    if handicapped:
        for spot in lot:
            if spot["kind"] == "handicap" and not spot["parked"]:
                return spot
        return None
    if vehicle == "bike" and bike_share:
        for spot in lot:   # first try to pair up with a lone bike
            p = spot["parked"]
            if spot["kind"] == "normal" and len(p) == 1 and p[0][0] == "bike":
                return spot
    for spot in lot:
        if spot["kind"] == "normal" and not spot["parked"]:
            return spot
    return None


def simulate_day(handicap_per_floor, bike_share, rng):
    lot = make_lot(handicap_per_floor)
    turned_away = revenue = 0
    handicapped_arrivals = handicapped_away = 0
    handicap_busy_minutes = 0
    handicap_spots = [s for s in lot if s["kind"] == "handicap"]

    # Generate arrival times for the whole day (in minutes from opening)
    arrivals = []
    for hour, rate in enumerate(ARRIVALS_PER_HOUR):
        for _ in range(poisson(rng, rate)):
            arrivals.append(hour * 60 + rng.uniform(0, 60))
    arrivals.sort()

    # Step through the day minute by minute
    next_arrival = 0
    for minute in range(OPEN_HOURS * 60):
        # Vehicles whose time is up leave and pay
        for spot in lot:
            still_here = []
            for vehicle, leave, entered in spot["parked"]:
                if leave <= minute:
                    hours = max(1, -(-(leave - entered) // 60))   # round up, min 1 hour
                    revenue += hours * RATE[vehicle]
                else:
                    still_here.append((vehicle, leave, entered))
            spot["parked"] = still_here

        # New arrivals look for a spot
        while next_arrival < len(arrivals) and arrivals[next_arrival] <= minute:
            vehicle = "bike" if rng.random() < P_BIKE else "car"
            handicapped = vehicle == "car" and rng.random() < P_HANDICAP
            handicapped_arrivals += handicapped
            spot = find_spot(lot, vehicle, handicapped, bike_share)
            if spot is None:
                turned_away += 1
                handicapped_away += handicapped
            else:
                stay = rng.expovariate(1 / MEAN_STAY_HOURS) * 60
                spot["parked"].append((vehicle, minute + stay, minute))
            next_arrival += 1

        handicap_busy_minutes += sum(1 for s in handicap_spots if s["parked"])

    # Vehicles still parked at closing time pay up to closing
    close = OPEN_HOURS * 60
    for spot in lot:
        for vehicle, leave, entered in spot["parked"]:
            revenue += max(1, -(-(close - entered) // 60)) * RATE[vehicle]

    total_handicap_minutes = len(handicap_spots) * OPEN_HOURS * 60
    use = handicap_busy_minutes / total_handicap_minutes if handicap_spots else 0
    return turned_away, len(arrivals), use, revenue, handicapped_away, handicapped_arrivals


def poisson(rng, lam):
    """Poisson random number (Knuth's method), since `random` has no poisson()."""
    limit, k, p = 2.718281828459045 ** (-lam), 0, 1.0
    while True:
        p *= rng.random()
        if p <= limit:
            return k
        k += 1


def main():
    rng = random.Random(7)       # fixed seed so results are reproducible
    scenarios = {
        "current":       (2, True),
        "2_handicap":    (1, True),
        "no_bike_share": (2, False),
    }
    print(f"{'scenario':<14} | {'turned away':>11} | {'handicapped away':>16} | {'handicap use':>12} | {'revenue/day':>11}")
    print("-" * 77)
    for name, (hc, share) in scenarios.items():
        days = [simulate_day(hc, share, rng) for _ in range(DAYS)]
        away = sum(d[0] for d in days) / sum(d[1] for d in days)
        use = statistics.mean(d[2] for d in days)
        rev = statistics.mean(d[3] for d in days)
        h_away = sum(d[4] for d in days) / max(1, sum(d[5] for d in days))
        print(f"{name:<14} | {away:>10.1%} | {h_away:>15.1%} | {use:>11.1%} | Rs {rev:>8,.0f}")


if __name__ == "__main__":
    main()
