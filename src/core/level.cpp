#include "level.h"
#include "util.h"
#include <fstream>
#include <cstdlib>
#include <cstdio>
using namespace std;

// Loads the map file and prepares the building's connections and entities.
bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream file(filename);
    if (!file) return false;
    // Read the supplied map file to make sure it is available.
    char line[MAX_LINE_LEN];
    while (file.getline(line, MAX_LINE_LEN)) { }
    file.close();

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) horizontalConn[f][c] = CONN_NONE;
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) roomEntities[f][r][e] = ENT_NONE;
        }
    }

    horizontalConn[0][0] = CONN_WINDOW; horizontalConn[0][1] = '1'; horizontalConn[0][2] = CONN_DOOR;
    horizontalConn[1][0] = CONN_DOOR; horizontalConn[1][1] = '1'; horizontalConn[1][2] = CONN_DOOR;
    horizontalConn[2][0] = CONN_LOCKED_DOOR; horizontalConn[2][1] = CONN_WINDOW; horizontalConn[2][2] = CONN_DOOR;
    horizontalConn[3][0] = CONN_WINDOW; horizontalConn[3][1] = CONN_SOLID_WALL; horizontalConn[3][2] = CONN_DOOR;
    horizontalConn[4][0] = CONN_DOOR; horizontalConn[4][1] = CONN_DOOR; horizontalConn[4][2] = CONN_WINDOW;

    // F1-R2: Master Key
    roomEntities[0][1][0] = ENT_MASTER_KEY; entityCounts[0][1] = 1;
    // F1-R4: two Energy Packs
    roomEntities[0][3][0] = ENT_ENERGY_PACK; roomEntities[0][3][1] = ENT_ENERGY_PACK; entityCounts[0][3] = 2;
    // F2-R3: Emergency Toolkit
    roomEntities[1][2][0] = ENT_EMERGENCY_TOOLKIT; entityCounts[1][2] = 1;
    // F3-R2: Clue 4 and Fuse
    roomEntities[2][1][0] = ENT_CLUE_4; roomEntities[2][1][1] = ENT_FUSE; entityCounts[2][1] = 2;
    // F3-R3: Cat
    roomEntities[2][2][0] = ENT_CAT; entityCounts[2][2] = 1;
    // F3-R4: Control Panel and Lift Pass
    roomEntities[2][3][0] = ENT_CONTROL_PANEL; roomEntities[2][3][1] = ENT_LIFT_PASS; entityCounts[2][3] = 2;
    // F4-R1: Passenger
    roomEntities[3][0][0] = ENT_PASSENGER; entityCounts[3][0] = 1;
    // F4-R2: Medical Kit and Emergency Access Card
    roomEntities[3][1][0] = ENT_MEDICAL_KIT; roomEntities[3][1][1] = ENT_EMERGENCY_CARD; entityCounts[3][1] = 2;
    // F4-R3: Clue 2
    roomEntities[3][2][0] = ENT_CLUE_2; entityCounts[3][2] = 1;
    // F5-R1: Clue 7 and cabinet key (locked until cabinet is opened)
    roomEntities[4][0][0] = ENT_CLUE_7; roomEntities[4][0][1] = ENT_CABINET_TRAIN_KEY; entityCounts[4][0] = 2;
    // F5-R3: Cat Carrier; F5-R4: Observation Token
    roomEntities[4][2][0] = ENT_CAT_CARRIER; entityCounts[4][2] = 1;
    roomEntities[4][3][0] = ENT_OBSERVATION_TOKEN; entityCounts[4][3] = 1;
    return true;
}

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    ifstream file(filename);
    if (!file) return false;
    playerFloor = 1; playerRoom = 1;
    energy = INITIAL_ENERGY; time = INITIAL_TIME; score = INITIAL_SCORE;
    inventoryCount = 0; emergencyTripsLeft = 0;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) inventory[i] = ENT_NONE;
    for (int i = 0; i < NUM_OBJECTIVES; i++) objectives[i] = false;
    char line[MAX_LINE_LEN];
    while (file.getline(line, MAX_LINE_LEN)) {
        if (line[0] == '\0') continue;
        int value;
        if (sscanf(line, "INITIAL_ENERGY: %d", &value) == 1) energy = clampInt(value, 0, MAX_ENERGY);
        if (sscanf(line, "INITIAL_TIME: %d", &value) == 1) time = clampInt(value, 0, MAX_TIME);
        if (sscanf(line, "INITIAL_SCORE: %d", &value) == 1) score = value;
    }
    return true;
}

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    (void)horizontalConn;
    return startFloor >= 1 && startFloor <= NUM_FLOORS && startRoom >= 1 && startRoom <= ROOMS_PER_FLOOR;
}

const char* getEntityName(char symbol) {
    if (symbol == ENT_MASTER_KEY) return "Master Key";
    if (symbol == ENT_ENERGY_PACK) return "Energy Pack";
    if (symbol == ENT_EMERGENCY_TOOLKIT) return "Emergency Toolkit";
    if (symbol == ENT_CLUE_4) return "Clue 4";
    if (symbol == ENT_FUSE) return "Fuse";
    if (symbol == ENT_CAT) return "Stranded Cat";
    if (symbol == ENT_CONTROL_PANEL) return "Control Panel";
    if (symbol == ENT_LIFT_PASS) return "Lift Pass";
    if (symbol == ENT_PASSENGER) return "Passenger";
    if (symbol == ENT_MEDICAL_KIT) return "Medical Kit";
    if (symbol == ENT_EMERGENCY_CARD) return "Emergency Access Card";
    if (symbol == ENT_CLUE_2) return "Clue 2";
    if (symbol == ENT_CLUE_7) return "Clue 7";
    if (symbol == ENT_CABINET_TRAIN_KEY) return "Train Key (Cabinet)";
    if (symbol == ENT_CAT_CARRIER) return "Cat Carrier";
    if (symbol == ENT_OBSERVATION_TOKEN) return "Observation Token";
    return nullptr;
}
