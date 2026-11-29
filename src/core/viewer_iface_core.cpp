#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;

// Terminal UI and dashboard rendering using primitive parameters

// Shows the player's status: position, resources, score and inventory
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft) {
    printHeader("STATUS");
        // never read more items than the inventory can hold
    inventoryCount = clampInt(inventoryCount, 0, MAX_INVENTORY_CAPACITY);

    cout << "Location: Floor " << playerFloor << ", Room " << playerRoom << "\n";
    cout << "Energy: " << energy << "/" << MAX_ENERGY << "\n";
    cout << "Time: " << time << "/" << MAX_TIME << "\n";
    cout << "Score: " << score << "\n";
    cout << "Emergency trips left: " << emergencyTripsLeft << "\n";

    cout << "Inventory (" << inventoryCount << "/" << MAX_INVENTORY_CAPACITY << "): ";
    if (inventoryCount == 0) {
        cout << "empty";
    } else {
        for (int i = 0; i < inventoryCount; i++) {
            const char* name = getEntityName(inventory[i]);
            cout << "[" << inventory[i] << "]";
            if (name != nullptr) {
                cout << " " << name;
            }
            if (i < inventoryCount - 1) {
                cout << ", ";
            }
        }
    }
    cout << "\n";
}

// Lists everything that is in the room the player is standing in
void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount) {
    cout << "\n--- Room F" << floor << "-R" << room << " ---\n";

    // floors and rooms start at 1 for the player, but arrays start at 0
    int f = floor - 1;
    int r = room - 1;

    if (f < 0 || f >= NUM_FLOORS || r < 0 || r >= ROOMS_PER_FLOOR) {
        cout << "Invalid room.\n";
        return;
    }
        // never read more entities than a room can hold
    entityCount = clampInt(entityCount, 0, MAX_ENTITIES_PER_ROOM);
    int shown = 0;
    for (int i = 0; i < entityCount; i++) {
        char symbol = roomEntities[f][r][i];
        if (symbol == ENT_NONE) continue;

        const char* name = getEntityName(symbol);
        cout << "  [" << symbol << "]";
        if (name != nullptr) {
            cout << " " << name;
        }
        cout << "\n";
        shown++;
    }

    if (shown == 0) {
        cout << "  Nothing here.\n";
    }
}

// Draws a simple map of the building. P marks the player's room.
void renderAsciiBuilding(int playerFloor, int playerRoom) {
    cout << "\n--- BUILDING MAP ---\n";

    // top floor first, so Floor 5 is drawn at the top
    for (int floor = NUM_FLOORS; floor >= 1; floor--) {
        cout << "F" << floor << " ";
        for (int room = 1; room <= ROOMS_PER_FLOOR; room++) {
            if (floor == playerFloor && room == playerRoom) {
                cout << "[P]";
            } else {
                cout << "[ ]";
            }
        }
        cout << "\n";
    }
    cout << "    R1 R2 R3 R4 (rooms)\n";
}

// Shows each objective with [X] if done or [ ] if not done
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    const char* names[NUM_OBJECTIVES] = {
        "Master Key collected",
        "Clue 4 found",
        "Clue 2 found",
        "Clue 7 found",
        "Cabinet unlocked",
        "Train Key collected",
        "Fuse collected",
        "Fuse installed",
        "Lift Pass collected",
        "Lift 2 active",
        "Passenger rescued",
        "Cat Carrier collected",
        "Cat secured",
        "Train prepared",
        "Mission won",
        "Mission failed"
    };

    printHeader("OBJECTIVES");
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        if (objectives[i]) {
            cout << "[X] ";
        } else {
            cout << "[ ] ";
        }
        cout << names[i] << "\n";
    }
}
