#include "physics.h"
#include "switches.h"
#include "util.h"

// Checks whether two rooms are connected by a door, window or locked door.
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {
    outConnType = CONN_NONE;
    if (fromF < 1 || fromF > NUM_FLOORS || toF < 1 || toF > NUM_FLOORS ||
        fromR < 1 || fromR > ROOMS_PER_FLOOR || toR < 1 || toR > ROOMS_PER_FLOOR) return false;

    if (fromF == toF && (fromR - toR == 1 || toR - fromR == 1)) {
        int index = (fromR < toR) ? fromR - 1 : toR - 1;
        outConnType = horizontalConn[fromF - 1][index];
        return outConnType != CONN_NONE && outConnType != CONN_SOLID_WALL;
    }

    // Staircases
    if ((fromF == 1 && toF == 2 && fromR == 1 && toR == 1) ||
        (fromF == 2 && toF == 1 && fromR == 1 && toR == 1) ||
        (fromF == 2 && toF == 3 && fromR == 1 && toR == 1) ||
        (fromF == 3 && toF == 2 && fromR == 1 && toR == 1) ||
        (fromF == 4 && toF == 5 && fromR == 1 && toR == 1) ||
        (fromF == 5 && toF == 4 && fromR == 1 && toR == 1)) {
        outConnType = 'S'; return true;
    }

    // Lift 1 connects matching rooms 2 and 3 on Floors 1 and 2.
    if (((fromF == 1 && toF == 2) || (fromF == 2 && toF == 1)) &&
        fromR == toR && (fromR == 2 || fromR == 3)) {
        outConnType = '1'; return true;
    }

    // Lift 2 connects Room 4 on Floors 2, 4 and 5.
    if (fromR == 4 && toR == 4 &&
        (fromF == 2 || fromF == 4 || fromF == 5) &&
        (toF == 2 || toF == 4 || toF == 5)) {
        outConnType = '2'; return true;
    }
    return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    if (targetFloor < 1 || targetFloor > NUM_FLOORS || targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) return false;
    if (connType == CONN_LOCKED_DOOR) return unlockFloor3Door(inventory, inventoryCount);
    if (connType == '1') return targetFloor == 1 || targetFloor == 2;
    if (connType == '2') return (lift2Operational || emergencyTripsLeft > 0);
    if (connType == 'S' || connType == CONN_DOOR || connType == CONN_WINDOW) return true;
    return false;
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore) { score += deltaScore; }

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    inventoryCount = clampInt(inventoryCount, 0, MAX_INVENTORY_CAPACITY);
    for (int i = 0; i < inventoryCount; i++) if (inventory[i] == itemSymbol) return true;
    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount < 0 || inventoryCount >= MAX_INVENTORY_CAPACITY) return false;
    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) {
            for (int j = i; j < inventoryCount - 1; j++) inventory[j] = inventory[j + 1];
            inventoryCount--;
            return true;
        }
    }
    return false;
}
