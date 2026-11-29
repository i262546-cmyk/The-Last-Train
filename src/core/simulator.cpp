#include "level.h"
#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
#include <limits>
using namespace std;

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {
    char connection;
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connection)) {
        cout << "There is no direct connection to that room.\n"; return false;
    }
    if (!canTraverse(targetFloor, targetRoom, connection, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)) {
        cout << "This route is locked or unavailable.\n"; return false;
    }
    int de = COST_MOVE_ORDINARY_ENERGY, dt = COST_MOVE_ORDINARY_TIME;
    if (connection == CONN_WINDOW) { de = COST_MOVE_WINDOW_ENERGY; dt = COST_MOVE_WINDOW_TIME; }
    if (connection == '1' || connection == '2') { de = COST_MOVE_LIFT_ENERGY; dt = COST_MOVE_LIFT_TIME; }
    if (energy + de < 0 || time + dt < 0) {
        cout << "Not enough energy or time for this move.\n"; return false;
    }
    applyResourceDelta(energy, time, de, dt);
    if (connection == '2' && !lift2Operational && emergencyTripsLeft > 0) emergencyTripsLeft--;
    currentFloor = targetFloor; currentRoom = targetRoom;
    cout << "Moved to Floor " << currentFloor << ", Room " << currentRoom << ".\n";
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom, int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount, bool objectives[NUM_OBJECTIVES], int& score) {
    if (energy + COST_INSPECT_ENERGY < 0 || time + COST_INSPECT_TIME < 0) return false;
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    if (currentFloor == 3 && currentRoom == 2 && !objectives[OBJ_CLUE_4]) {
        objectives[OBJ_CLUE_4] = true; score += SCORE_CLUE_FOUND;
        cout << "You discovered clue digit 4.\n";
    }
    if (currentFloor == 4 && currentRoom == 3 && !objectives[OBJ_CLUE_2]) {
        objectives[OBJ_CLUE_2] = true; score += SCORE_CLUE_FOUND;
        cout << "You discovered clue digit 2.\n";
    }
    if (currentFloor == 5 && currentRoom == 1 && !objectives[OBJ_CLUE_7]) {
        objectives[OBJ_CLUE_7] = true; score += SCORE_CLUE_FOUND;
        cout << "You discovered clue digit 7.\n";
    }
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]) {
    int f = currentFloor - 1, r = currentRoom - 1;
    if (f < 0 || f >= NUM_FLOORS || r < 0 || r >= ROOMS_PER_FLOOR) return false;
    int index = -1;
    for (int i = 0; i < entityCount; i++) if (roomEntities[f][r][i] == itemSymbol) { index = i; break; }
    if (index == -1) { cout << "That item is not in this room.\n"; return false; }
    if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7) {
        cout << "Inspect this room to discover the clue.\n"; return false;
    }
    if (itemSymbol == ENT_CONTROL_PANEL || itemSymbol == ENT_CAT || itemSymbol == ENT_PASSENGER) {
        cout << "This object must be interacted with, not collected.\n"; return false;
    }
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is still locked.\n"; return false;
    }
    if (itemSymbol != ENT_ENERGY_PACK && itemSymbol != ENT_EMERGENCY_TOOLKIT && itemSymbol != ENT_OBSERVATION_TOKEN && inventoryCount >= MAX_INVENTORY_CAPACITY) {
        cout << "Your inventory is full.\n"; return false;
    }
    if (energy + COST_ITEM_PICKUP_ENERGY < 0 || time + COST_ITEM_PICKUP_TIME < 0) return false;

    if (itemSymbol == ENT_ENERGY_PACK) applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY + BONUS_ENERGY_PACK, COST_ITEM_PICKUP_TIME);
    else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY + BONUS_EMERGENCY_TOOLKIT, COST_ITEM_PICKUP_TIME);
    else if (itemSymbol == ENT_OBSERVATION_TOKEN) applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME + BONUS_OBSERVATION_TOKEN);
    else {
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        if (!addItem(inventory, inventoryCount, itemSymbol)) return false;
    }

    if (itemSymbol == ENT_MASTER_KEY) { objectives[OBJ_MASTER_KEY] = true; score += SCORE_KEY_COLLECT; }
    if (itemSymbol == ENT_CLUE_4) { objectives[OBJ_CLUE_4] = true; score += SCORE_CLUE_FOUND; }
    if (itemSymbol == ENT_CLUE_2) { objectives[OBJ_CLUE_2] = true; score += SCORE_CLUE_FOUND; }
    if (itemSymbol == ENT_CLUE_7) { objectives[OBJ_CLUE_7] = true; score += SCORE_CLUE_FOUND; }
    if (itemSymbol == ENT_FUSE) objectives[OBJ_FUSE_COLLECTED] = true;
    if (itemSymbol == ENT_LIFT_PASS) { objectives[OBJ_LIFT_PASS] = true; score += SCORE_LIFT_PASS; }
    if (itemSymbol == ENT_CAT_CARRIER) objectives[OBJ_CAT_CARRIER] = true;
    if (itemSymbol == ENT_CABINET_TRAIN_KEY) { objectives[OBJ_TRAIN_KEY] = true; score += SCORE_TRAIN_KEY; }

    for (int i = index; i < entityCount - 1; i++) roomEntities[f][r][i] = roomEntities[f][r][i + 1];
    entityCount--;
    roomEntities[f][r][entityCount] = ENT_NONE;
    cout << getEntityName(itemSymbol) << " collected.\n";
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]) {
    if (itemSymbol == ENT_FUSE && currentFloor == 3 && currentRoom == 4) {
        if (energy + COST_ITEM_USE_ENERGY < 0 || time + COST_ITEM_USE_TIME < 0) return false;
        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) { cout << "Cannot install the Fuse.\n"; return false; }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_LIFT2_ACTIVE] = true;
        cout << "Fuse installed. Lift 2 is now operational.\n"; return true;
    }
    if (itemSymbol == ENT_MEDICAL_KIT && currentFloor == 4 && currentRoom == 1) {
        if (!hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT) || objectives[OBJ_PASSENGER_RESCUED]) return false;
        if (energy + COST_ITEM_USE_ENERGY < 0 || time + COST_ITEM_USE_TIME < 0) return false;
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_PASSENGER_RESCUED] = true; score += SCORE_RESCUE_PASSENGER;
        cout << "Passenger rescued.\n"; return true;
    }
    if (itemSymbol == ENT_CAT_CARRIER && currentFloor == 3 && currentRoom == 3) {
        if (!hasItem(inventory, inventoryCount, ENT_CAT_CARRIER) || objectives[OBJ_CAT_SECURED]) return false;
        if (energy + COST_ITEM_USE_ENERGY < 0 || time + COST_ITEM_USE_TIME < 0) return false;
        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_CAT_SECURED] = true; score += SCORE_SECURE_CAT;
        cout << "Cat secured.\n"; return true;
    }
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && currentFloor == 5 && currentRoom == 2) {
        if (!hasItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY) || objectives[OBJ_TRAIN_PREPARED]) return false;
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]) {
            cout << "Rescue the passenger and secure the cat before preparing the train.\n"; return false;
        }
        if (energy + COST_ITEM_USE_ENERGY < 0 || time + COST_ITEM_USE_TIME < 0) return false;
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_TRAIN_PREPARED] = true; score += SCORE_PREPARE_TRAIN;
        cout << "Train prepared. Mission objectives completed!\n"; return true;
    }
    cout << "This item cannot be used here.\n";
    return false;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount) {
    (void)roomEntities; (void)entityCount;
    if (currentFloor != 5 || currentRoom != 1) { cout << "The cabinet is in Floor 5, Room 1.\n"; return false; }
    if (objectives[OBJ_CABINET_UNLOCKED]) return false;
    if (!verifyCabinetCode(code, objectives)) { cout << "Incorrect code or clues are incomplete.\n"; return false; }
    objectives[OBJ_CABINET_UNLOCKED] = true; score += SCORE_CABINET_UNLOCK;
    cout << "Cabinet unlocked! You can now collect the Train Key.\n"; return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    return energy <= 0 || time <= 0 || objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED];
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    int choice = 0;
    bool running = true;
    while (running && !checkEndConditions(energy, time, objectives)) {
        cout << "\n";
        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
        renderAsciiBuilding(playerFloor, playerRoom);
        cout << "\n1. Move\n2. Inspect room\n3. Collect item\n4. Use item\n5. Unlock cabinet\n6. Objectives\n7. Save game\n8. Load game\n9. Quit\nChoose: ";
        if (!(cin >> choice)) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); continue; }

        if (choice == 1) {
            int f, r; cout << "Target floor and room: "; cin >> f >> r;
            handleMoveCommand(f, r, playerFloor, playerRoom, energy, time, horizontalConn,
                              inventory, inventoryCount, emergencyTripsLeft,
                              (objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS]));
        } else if (choice == 2) {
            handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
                                 entityCounts[playerFloor - 1][playerRoom - 1], objectives, score);
        } else if (choice == 3) {
            char symbol; cout << "Enter item symbol to collect: "; cin >> symbol;
            if (handleCollectCommand(symbol, playerFloor, playerRoom, energy, time, score, roomEntities,
                                     entityCounts[playerFloor - 1][playerRoom - 1], inventory, inventoryCount, objectives)) {
                if (symbol == ENT_EMERGENCY_CARD) emergencyTripsLeft = 3;
            }
        } else if (choice == 4) {
            char symbol; cout << "Enter inventory item symbol to use: "; cin >> symbol;
            handleUseCommand(symbol, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives);
        } else if (choice == 5) {
            char code[20]; cout << "Enter cabinet code: "; cin >> code;
            if (handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score,
                                           roomEntities, entityCounts[playerFloor - 1][playerRoom - 1])) {
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            }
        } else if (choice == 6) {
            renderObjectivesChecklist(objectives);
        } else if (choice == 7) {
            if (saveGameStateToFile("out/savegame.txt", playerFloor, playerRoom, energy, time, score,
                                    inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts))
                cout << "Game saved.\n";
            else cout << "Could not save. Make sure the out folder exists.\n";
        } else if (choice == 8) {
            if (loadGameStateFromFile("out/savegame.txt", playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts))
                cout << "Game loaded.\n";
            else cout << "No valid saved game found.\n";
        } else if (choice == 9) {
            running = false;
        } else {
            cout << "Invalid choice.\n";
        }

        if (!objectives[OBJ_MISSION_WON] && (energy <= 0 || time <= 0)) objectives[OBJ_MISSION_FAILED] = true;
        if (objectives[OBJ_TRAIN_PREPARED] && playerFloor == 5 && playerRoom == 2) {
            objectives[OBJ_MISSION_WON] = true; score += SCORE_MISSION_VICTORY;
        }
    }

    if (objectives[OBJ_MISSION_WON]) cout << "\nMISSION COMPLETE! You saved the train.\n";
    else if (objectives[OBJ_MISSION_FAILED]) cout << "\nMISSION FAILED. Energy or time ran out.\n";
    else cout << "\nGame ended.\n";
    writeGameSummaryReport("out/game_summary.txt", score, energy, time, objectives, objectives[OBJ_MISSION_WON]);
}
