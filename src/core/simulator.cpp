
#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "viewer_iface.h"
#include "logger.h"
#include "util.h"
#include <iostream>

using namespace std;

void removeRoomEntity(
    int floor, int room, char item,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount)
{
    int f = floor - 1;
    int r = room - 1;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[f][r][i] == item)
        {
            for (int j = i; j < entityCount - 1; j++)
            {
                roomEntities[f][r][j] = roomEntities[f][r][j + 1];
            }

            entityCount--;
            roomEntities[f][r][entityCount] = ENT_NONE;
            return;
        }
    }
}

bool roomHasEntity(
    int floor, int room, char item,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCount)
{
    int f = floor - 1;
    int r = room - 1;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[f][r][i] == item)
        {
            return true;
        }
    }

    return false;
}

void runSimulation(
    int& playerFloor, int& playerRoom,
    int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    int gameRunning = 1;

    for (; gameRunning == 1;)
    {

        cout << "THE LAST TRAIN" << endl;
        

        renderDashboard(
            playerFloor, playerRoom, energy, time, score,
            inventory, inventoryCount, emergencyTripsLeft);

        renderAsciiBuilding(playerFloor, playerRoom);

        cout << "\n1. Move to another room\n";
        cout << "2. Inspect current room\n";
        cout << "3. Collect an item\n";
        cout << "4. Use an item\n";
        cout << "5. Unlock cabinet\n";
        cout << "6. View objectives\n";
        cout << "7. Save game\n";
        cout << "8. Load game\n";
        cout << "9. Quit game\n";

        int choice;
        cout << "\nEnter choice: ";
        cin >> choice;

        if (choice == 1)
        {
            int targetFloor, targetRoom;

            cout << "Enter target floor: ";
            cin >> targetFloor;

            cout << "Enter target room: ";
            cin >> targetRoom;

            handleMoveCommand(
                targetFloor, targetRoom,
                playerFloor, playerRoom,
                energy, time,
                horizontalConn,
                inventory, inventoryCount,
                emergencyTripsLeft,
                objectives[OBJ_FUSE_INSTALLED]);
        }
        else if (choice == 2)
        {
            int f = playerFloor - 1;
            int r = playerRoom - 1;

            handleInspectCommand(
                playerFloor, playerRoom,
                energy, time,
                roomEntities,
                entityCounts[f][r],
                objectives, score);
        }
        else if (choice == 3)
        {
            char item;

            cout << "Enter item symbol to collect: ";
            cin >> item;

            int f = playerFloor - 1;
            int r = playerRoom - 1;

            handleCollectCommand(
                item, playerFloor, playerRoom,
                energy, time, score,
                roomEntities,
                entityCounts[f][r],
                inventory, inventoryCount,
                objectives);
        }
        else if (choice == 4)
        {
            char item;

            cout << "Enter item symbol to use: ";
            cin >> item;

            handleUseCommand(
                item, playerFloor, playerRoom,
                energy, time, score,
                inventory, inventoryCount,
                objectives);
        }
        else if (choice == 5)
        {
            char code[32];

            cout << "Enter cabinet code: ";
            cin >> code;

            int f = playerFloor - 1;
            int r = playerRoom - 1;

            handleUnlockCabinetCommand(
                code, playerFloor, playerRoom,
                objectives, score,
                roomEntities,
                entityCounts[f][r]);
        }
        else if (choice == 6)
        {
            renderObjectivesChecklist(objectives);
        }
        else if (choice == 7)
        {
            if (saveGameStateToFile(
                "savegame.txt",
                playerFloor, playerRoom,
                energy, time, score,
                inventory, inventoryCount,
                objectives, emergencyTripsLeft,
                roomEntities, entityCounts))
            {
                cout << "\nGame saved successfully.\n";
            }
            else
            {
                cout << "\nCould not save the game.\n";
            }
        }
        else if (choice == 8)
        {
            if (loadGameStateFromFile(
                "savegame.txt",
                playerFloor, playerRoom,
                energy, time, score,
                inventory, inventoryCount,
                objectives, emergencyTripsLeft,
                roomEntities, entityCounts))
            {
                cout << "\nGame loaded successfully.\n";
            }
            else
            {
                cout << "\nCould not load the saved game.\n";
            }
        }
        else if (choice == 9)
        {
            cout << "\nLeaving the simulation.\n";
            gameRunning = 0;
        }
        else
        {
            cout << "\nInvalid choice. Try again.\n";
        }

        if (objectives[OBJ_MISSION_WON])
        {
            cout << "\nMISSION COMPLETED! You prepared the train.\n";

            writeGameSummaryReport(
                "game-summary.txt", score, energy, time,
                objectives, true);

            gameRunning = 0;
        }
        else if (energy <= 0 || time <= 0)
        {
            objectives[OBJ_MISSION_FAILED] = true;

            cout << "\nMISSION FAILED. You ran out of resources.\n";

            writeGameSummaryReport(
                "game-summary.txt", score, energy, time,
                objectives, false);

            gameRunning = 0;
        }
    }
}

bool handleMoveCommand(
    int targetFloor, int targetRoom,
    int& currentFloor, int& currentRoom,
    int& energy, int& time,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
    int& emergencyTripsLeft, bool lift2Operational)
{
    char connType;

    if (!isDirectlyConnected(
        currentFloor, currentRoom,
        targetFloor, targetRoom,
        horizontalConn, connType))
    {
        cout << "\nThere is no direct connection to that room.\n";
        return false;
    }

    if (!canTraverse(
        targetFloor, targetRoom, connType,
        inventory, inventoryCount,
        emergencyTripsLeft, lift2Operational))
    {
        cout << "\nYou cannot use this connection yet.\n";
        return false;
    }

    int energyCost = COST_MOVE_ORDINARY_ENERGY;
    int timeCost = COST_MOVE_ORDINARY_TIME;

    if (connType == CONN_WINDOW)
    {
        energyCost = COST_MOVE_WINDOW_ENERGY;
        timeCost = COST_MOVE_WINDOW_TIME;
    }
    else if (connType == '1' || connType == '2')
    {
        energyCost = COST_MOVE_LIFT_ENERGY;
        timeCost = COST_MOVE_LIFT_TIME;
    }

    if (energy + energyCost < 0 || time + timeCost < 0)
    {
        cout << "\nNot enough energy or time to move.\n";
        return false;
    }

    applyResourceDelta(energy, time, energyCost, timeCost);

    if (connType == '2' && !lift2Operational &&
        hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD))
    {
        emergencyTripsLeft--;
        cout << "\nOne emergency lift trip has been used.\n";
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;

    cout << "\nYou moved to Floor " << currentFloor
         << ", Room " << currentRoom << ".\n";

    return true;
}

bool handleInspectCommand(
    int currentFloor, int currentRoom,
    int& energy, int& time,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCount,
    bool objectives[NUM_OBJECTIVES], int& score)
{
    if (energy < 1 || time < 1)
    {
        cout << "\nNot enough resources to inspect the room.\n";
        return false;
    }

    applyResourceDelta(
        energy, time,
        COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    cout << "\nInspecting Floor " << currentFloor
         << ", Room " << currentRoom << "...\n";

    renderRoomDetails(
        currentFloor, currentRoom,
        roomEntities, entityCount);

    cout << "\nInspection completed.\n";

    return true;
}

bool handleCollectCommand(
    char itemSymbol, int currentFloor, int currentRoom,
    int& energy, int& time, int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount,
    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES])
{
    if (!roomHasEntity(
        currentFloor, currentRoom,
        itemSymbol, roomEntities, entityCount))
    {
        cout << "\nThis item is not present in the room.\n";
        return false;
    }

    if (itemSymbol == ENT_CAT || itemSymbol == ENT_PASSENGER ||
        itemSymbol == ENT_CONTROL_PANEL)
    {
        cout << "\nThis object cannot be collected directly.\n";
        return false;
    }

    if (energy < 1 || time < 1)
    {
        cout << "\nNot enough resources to collect an item.\n";
        return false;
    }

    if (itemSymbol == ENT_ENERGY_PACK)
    {
        applyResourceDelta(
            energy, time,
            COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);

        removeRoomEntity(
            currentFloor, currentRoom,
            itemSymbol, roomEntities, entityCount);

        cout << "\nEnergy pack collected. Energy restored.\n";
        return true;
    }

    if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
    {
        applyResourceDelta(
            energy, time,
            COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);

        removeRoomEntity(
            currentFloor, currentRoom,
            itemSymbol, roomEntities, entityCount);

        cout << "\nEmergency toolkit collected. Energy restored.\n";
        return true;
    }

    if (itemSymbol == ENT_OBSERVATION_TOKEN)
    {
        applyResourceDelta(
            energy, time,
            COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

        applyResourceDelta(energy, time, BONUS_OBSERVATION_TOKEN, 0);

        removeRoomEntity(
            currentFloor, currentRoom,
            itemSymbol, roomEntities, entityCount);

        cout << "\nObservation token collected. Time restored.\n";
        return true;
    }

    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        cout << "\nYour inventory is full.\n";
        return false;
    }

    applyResourceDelta(
        energy, time,
        COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    if (!addItem(inventory, inventoryCount, itemSymbol))
    {
        cout << "\nCould not add item to inventory.\n";
        return false;
    }

    removeRoomEntity(
        currentFloor, currentRoom,
        itemSymbol, roomEntities, entityCount);

    if (itemSymbol == ENT_MASTER_KEY)
    {
        if (!objectives[OBJ_MASTER_KEY])
        {
            objectives[OBJ_MASTER_KEY] = true;
            score += SCORE_KEY_COLLECT;
        }
    }
    else if (itemSymbol == ENT_CLUE_4)
    {
        if (!objectives[OBJ_CLUE_4])
        {
            objectives[OBJ_CLUE_4] = true;
            score += SCORE_CLUE_FOUND;
        }
    }
    else if (itemSymbol == ENT_CLUE_2)
    {
        if (!objectives[OBJ_CLUE_2])
        {
            objectives[OBJ_CLUE_2] = true;
            score += SCORE_CLUE_FOUND;
        }
    }
    else if (itemSymbol == ENT_CLUE_7)
    {
        if (!objectives[OBJ_CLUE_7])
        {
            objectives[OBJ_CLUE_7] = true;
            score += SCORE_CLUE_FOUND;
        }
    }
    else if (itemSymbol == ENT_FUSE)
    {
        objectives[OBJ_FUSE_COLLECTED] = true;
    }
    else if (itemSymbol == ENT_LIFT_PASS)
    {
        if (!objectives[OBJ_LIFT_PASS])
        {
            objectives[OBJ_LIFT_PASS] = true;
            score += SCORE_LIFT_PASS;
        }
    }
    else if (itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        if (!objectives[OBJ_TRAIN_KEY])
        {
            objectives[OBJ_TRAIN_KEY] = true;
            score += SCORE_TRAIN_KEY;
        }
    }
    else if (itemSymbol == ENT_CAT_CARRIER)
    {
        objectives[OBJ_CAT_CARRIER] = true;
    }

    cout << "\nItem collected and added to inventory.\n";
    return true;
}

bool handleUseCommand(
    char itemSymbol, int currentFloor, int currentRoom,
    int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES])
{
    if (itemSymbol == ENT_FUSE)
    {
        if (currentFloor != 3 || currentRoom != 4)
        {
            cout << "\nYou must be at the control panel on Floor 3, Room 4.\n";
            return false;
        }

        if (energy < 1 || time < 1)
        {
            cout << "\nNot enough resources to install the fuse.\n";
            return false;
        }

        if (installFuseControlPanel(
            inventory, inventoryCount, objectives, score))
        {
            applyResourceDelta(
                energy, time,
                COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

            cout << "\nFuse installed. Lift 2 is now operational.\n";
            return true;
        }

        cout << "\nYou cannot install the fuse. Check your inventory and objectives.\n";
        return false;
    }

    if (itemSymbol == ENT_MEDICAL_KIT)
    {
        if (currentFloor != 4 || currentRoom != 1)
        {
            cout << "\nThe passenger is located on Floor 4, Room 1.\n";
            return false;
        }

        if (!hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT))
        {
            cout << "\nYou do not have a medical kit.\n";
            return false;
        }

        if (objectives[OBJ_PASSENGER_RESCUED])
        {
            cout << "\nThe passenger has already been rescued.\n";
            return false;
        }

        if (energy < 1 || time < 1)
        {
            cout << "\nNot enough resources to rescue the passenger.\n";
            return false;
        }

        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        applyResourceDelta(
            energy, time,
            COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        objectives[OBJ_PASSENGER_RESCUED] = true;
        score += SCORE_RESCUE_PASSENGER;

        cout << "\nPassenger rescued successfully!\n";
        return true;
    }

    if (itemSymbol == ENT_CAT_CARRIER)
    {
        if (currentFloor != 3 || currentRoom != 3)
        {
            cout << "\nThe cat is located on Floor 3, Room 3.\n";
            return false;
        }

        if (!hasItem(inventory, inventoryCount, ENT_CAT_CARRIER))
        {
            cout << "\nYou do not have the cat carrier.\n";
            return false;
        }

        if (objectives[OBJ_CAT_SECURED])
        {
            cout << "\nThe cat has already been secured.\n";
            return false;
        }

        if (energy < 1 || time < 1)
        {
            cout << "\nNot enough resources to secure the cat.\n";
            return false;
        }

        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        applyResourceDelta(
            energy, time,
            COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        objectives[OBJ_CAT_SECURED] = true;
        score += SCORE_SECURE_CAT;

        cout << "\nCat secured successfully!\n";
        return true;
    }

    if (itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        if (currentFloor != 5 || currentRoom != 1)
        {
            cout << "\nGo to Floor 5, Room 1 to prepare the train.\n";
            return false;
        }

        if (!objectives[OBJ_TRAIN_KEY])
        {
            cout << "\nYou need the train key first.\n";
            return false;
        }

        if (!objectives[OBJ_FUSE_INSTALLED] ||
            !objectives[OBJ_PASSENGER_RESCUED] ||
            !objectives[OBJ_CAT_SECURED])
        {
            cout << "\nThe train is not ready. Complete the remaining objectives first.\n";
            return false;
        }

        if (objectives[OBJ_TRAIN_PREPARED])
        {
            cout << "\nThe train is already prepared.\n";
            return false;
        }

        if (energy < 1 || time < 1)
        {
            cout << "\nNot enough resources to prepare the train.\n";
            return false;
        }

        applyResourceDelta(
            energy, time,
            COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        objectives[OBJ_TRAIN_PREPARED] = true;
        objectives[OBJ_MISSION_WON] = true;

        score += SCORE_PREPARE_TRAIN;
        score += SCORE_MISSION_VICTORY;

        cout << "\nThe train is ready! Mission completed.\n";
        return true;
    }

    cout << "\nThis item cannot be used here or for this action.\n";
    return false;
}

bool handleUnlockCabinetCommand(
    const char* code, int currentFloor, int currentRoom,
    bool objectives[NUM_OBJECTIVES], int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount)
{
    if (currentFloor != 5 || currentRoom != 1)
    {
        cout << "\nThe cabinet is located on Floor 5, Room 1.\n";
        return false;
    }

    if (objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "\nThe cabinet is already unlocked.\n";
        return false;
    }

    if (!verifyCabinetCode(code, objectives))
    {
        cout << "\nIncorrect code or missing clues. You need all three clues.\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    objectives[OBJ_TRAIN_KEY] = true;

    score += SCORE_CABINET_UNLOCK;
    score += SCORE_TRAIN_KEY;

    cout << "\nCabinet unlocked! Train key obtained.\n";

    return true;
}

bool checkEndConditions(
    int energy, int time,
    const bool objectives[NUM_OBJECTIVES])
{
    if (energy <= 0 || time <= 0)
    {
        return true;
    }

    if (objectives[OBJ_MISSION_WON] ||
        objectives[OBJ_MISSION_FAILED])
    {
        return true;
    }

    return false;
}
