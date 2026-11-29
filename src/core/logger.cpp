#include "logger.h"
#include "util.h"
#include <iostream>
#include <fstream>
using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables

// Saves the whole game to a text file. Returns false if the file can't be opened.
// Letters and symbols are saved as numbers so spaces and slashes can't cause problems.
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ofstream file(filename);
    if (!file) {
        return false;
    }

    // player information
    file << playerFloor << " " << playerRoom << "\n";
    file << energy << " " << time << " " << score << "\n";
    file << emergencyTripsLeft << "\n";

    // inventory: the count, then each item
    file << inventoryCount << "\n";
    for (int i = 0; i < inventoryCount; i++) {
        file << (int)inventory[i] << " ";
    }
    file << "\n";

    // objectives: 1 for done, 0 for not done
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        if (objectives[i]) {
            file << 1 << " ";
        } else {
            file << 0 << " ";
        }
    }
    file << "\n";

    // rooms: for each room write the count, then each entity
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            file << entityCounts[f][r];
            for (int e = 0; e < entityCounts[f][r]; e++) {
                file << " " << (int)roomEntities[f][r][e];
            }
            file << "\n";
        }
    }

        // close flushes everything to the disk, then check that all the writing worked
    file.close();
    if (file.fail()) {
        return false;
    }

    return true;
}

// Loads a saved game. Returns false if the file is missing or has bad data.
// Everything is read into temporary variables first, so the real game
// is only changed if the whole file is good.
bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream file(filename);
    if (!file) {
        return false;
    }

    int tFloor, tRoom, tEnergy, tTime, tScore, tTrips, tInvCount;
    char tInventory[MAX_INVENTORY_CAPACITY];
    bool tObjectives[NUM_OBJECTIVES];
    char tEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    // player information
    file >> tFloor >> tRoom;
    file >> tEnergy >> tTime >> tScore;
    file >> tTrips;
    if (!file) return false;

    if (tFloor < 1 || tFloor > NUM_FLOORS) return false;
    if (tRoom < 1 || tRoom > ROOMS_PER_FLOOR) return false;

    // inventory
    file >> tInvCount;
    if (!file) return false;
    if (tInvCount < 0 || tInvCount > MAX_INVENTORY_CAPACITY) return false;

    for (int i = 0; i < tInvCount; i++) {
        int code;
        file >> code;
        if (!file) return false;
        tInventory[i] = (char)code;
    }

    // objectives
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        int value;
        file >> value;
        if (!file) return false;
        if (value != 0 && value != 1) return false;
        tObjectives[i] = (value == 1);
    }

    // rooms
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            file >> tCounts[f][r];
            if (!file) return false;
            if (tCounts[f][r] < 0 || tCounts[f][r] > MAX_ENTITIES_PER_ROOM) return false;

            for (int e = 0; e < tCounts[f][r]; e++) {
                int code;
                file >> code;
                if (!file) return false;
                tEntities[f][r][e] = (char)code;
            }
        }
    }

    file.close();

    // the whole file was good, so now copy everything into the game
    playerFloor = tFloor;
    playerRoom = tRoom;
    energy = tEnergy;
    time = tTime;
    score = tScore;
    emergencyTripsLeft = tTrips;
    inventoryCount = tInvCount;

    for (int i = 0; i < tInvCount; i++) {
        inventory[i] = tInventory[i];
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = tObjectives[i];
    }
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = tCounts[f][r];
            for (int e = 0; e < tCounts[f][r]; e++) {
                roomEntities[f][r][e] = tEntities[f][r][e];
            }
        }
    }

    return true;
}

// Writes the final report (game_summary.txt) when the game ends
void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory) {
    ofstream file(filename);
    if (!file) {
        cout << "Could not write the summary report.\n";
        return;
    }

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

    file << "=== THE LAST TRAIN - GAME SUMMARY ===\n";
    if (victory) {
        file << "Result: VICTORY\n";
    } else {
        file << "Result: DEFEAT\n";
    }
    file << "Final score: " << score << "\n";
    file << "Energy remaining: " << remainingEnergy << "\n";
    file << "Time remaining: " << remainingTime << "\n";

    file << "\nObjectives:\n";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        if (objectives[i]) {
            file << "[X] ";
        } else {
            file << "[ ] ";
        }
        file << names[i] << "\n";
    }

    // close flushes everything to the disk, then check that all the writing worked
    file.close();
    if (file.fail()) {
        cout << "Error while writing the summary report.\n";
    }
}
