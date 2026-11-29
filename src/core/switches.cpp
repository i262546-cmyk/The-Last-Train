
#include "switches.h"
#include "util.h"
#include "physics.h"

// Door lock mechanics, lifts, and cabinet verification without structures

// Lift 1 connects Floors 1 and 2 only
bool canUseLift1(int fromFloor, int toFloor) {
    if (fromFloor == toFloor) return false;

    bool fromOk = (fromFloor == 1 || fromFloor == 2);
    bool toOk   = (toFloor == 1 || toFloor == 2);

    return fromOk && toOk;
}

// Lift 2 connects Floors 2, 4 and 5.
// It works if it has been repaired, or if an emergency trip is left.
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    if (fromFloor == toFloor) return false;

    bool fromOk = (fromFloor == 2 || fromFloor == 4 || fromFloor == 5);
    bool toOk   = (toFloor == 2 || toFloor == 4 || toFloor == 5);
    if (!fromOk || !toOk) return false;

    return lift2Operational || emergencyTripsLeft > 0;
}

// The locked door on Floor 3 needs the Master Key in the inventory
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

// Uses the Fuse on the control panel: removes it from the inventory,
// marks it installed and awards points
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score) {
    if (objectives[OBJ_FUSE_INSTALLED]){ return false;  
             }         // already done
    if (!hasItem(inventory, inventoryCount, ENT_FUSE)) {return false; // no fuse
    }

    removeItem(inventory, inventoryCount, ENT_FUSE);
    objectives[OBJ_FUSE_INSTALLED] = true;
    score += SCORE_INSTALL_FUSE;
    return true;
}

// The cabinet code is made from the 3 clue digits, in floor order: 4, 2, 7.
// All 3 clues must be collected and the entered code must match.
bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        return false;
    }
    return stringEquals(enteredCode, "427");
}