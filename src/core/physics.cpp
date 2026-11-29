#include "physics.h"
#include "util.h"
#include "config.h"
using namespace std;


//  Check connection between two rooms

bool isDirectlyConnected(
    int fromF,
    int fromR,
    int toF,
    int toR,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char& outConnType)
{
    if (fromF < 1 || fromF > NUM_FLOORS ||
        toF < 1 || toF > NUM_FLOORS ||
        fromR < 1 || fromR > ROOMS_PER_FLOOR ||
        toR < 1 || toR > ROOMS_PER_FLOOR)
    {
        return false;
    }

    outConnType = '\0';

    // Horizontal connections

    if (fromF == toF &&
        (fromR + 1 == toR || toR + 1 == fromR))
    {
        int floorIndex = fromF - 1;

        int roomIndex;

        if (fromR < toR)
        {
            roomIndex = fromR - 1;
        }
        else
        {
            roomIndex = toR - 1;
        }

        outConnType = horizontalConn[floorIndex][roomIndex];

        if (outConnType == 'D' ||
            outConnType == 'L' ||
            outConnType == 'W')
        {
            return true;
        }

        return false;
    }


    // Staircases

    if ((fromF == 1 && fromR == 1 && toF == 2 && toR == 1) ||
        (fromF == 2 && fromR == 1 && toF == 1 && toR == 1) ||
        (fromF == 2 && fromR == 1 && toF == 3 && toR == 1) ||
        (fromF == 3 && fromR == 1 && toF == 2 && toR == 1) ||
        (fromF == 4 && fromR == 1 && toF == 5 && toR == 1) ||
        (fromF == 5 && fromR == 1 && toF == 4 && toR == 1))
    {
        outConnType = 'S';
        return true;
    }


    // Lift 1

    if ((fromF == 1 && toF == 2) ||
        (fromF == 2 && toF == 1))
    {
        if (fromR == toR &&
            (fromR == 2 || fromR == 3))
        {
            outConnType = '1';
            return true;
        }
    }


    // Lift 2

    if (fromR == 4 && toR == 4)
    {
        if ((fromF == 2 || fromF == 4 || fromF == 5) &&
            (toF == 2 || toF == 4 || toF == 5) &&
            fromF != toF)
        {
            outConnType = '2';
            return true;
        }
    }

    return false;
}


// 2. Check whether player can use the connection

bool canTraverse(
    int targetFloor,
    int targetRoom,
    char connType,
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    int emergencyTripsLeft,
    bool lift2Operational)
{
    // Check target room

    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }


    // Normal connections

    if (connType == 'D' ||
        connType == 'W' ||
        connType == 'S')
    {
        return true;
    }


    // Locked door requires Master Key

    if (connType == 'L')
    {
        return hasItem(inventory, inventoryCount, '<');
    }


    // Lift 1

    if (connType == '1')
    {
        if ((targetFloor == 1 || targetFloor == 2) &&
            (targetRoom == 2 || targetRoom == 3))
        {
            return true;
        }

        return false;
    }


    // Lift 2

    if (connType == '2')
    {
        if (targetRoom != 4 ||
            (targetFloor != 2 &&
             targetFloor != 4 &&
             targetFloor != 5))
        {
            return false;
        }

        if (lift2Operational &&
            hasItem(inventory, inventoryCount, '('))
        {
            return true;
        }

        if (hasItem(inventory, inventoryCount, '$') &&
            emergencyTripsLeft > 0)
        {
            return true;
        }
    }

    return false;
}


// 3. Update Energy and Time

void applyResourceDelta(
    int& energy,
    int& time,
    int deltaEnergy,
    int deltaTime)
{
    energy = energy + deltaEnergy;
    time = time + deltaTime;

    if (energy > MAX_ENERGY)
    {
        energy = MAX_ENERGY;
    }

    if (energy < 0)
    {
        energy = 0;
    }

    if (time > MAX_TIME)
    {
        time = MAX_TIME;
    }

    if (time < 0)
    {
        time = 0;
    }
}


// 4. Update Score

void applyScoreDelta(int& score, int deltaScore)
{
    score = score + deltaScore;
}


// 5. Check whether an item exists

bool hasItem(
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            return true;
        }
    }

    return false;
}


// 6. Add an item to inventory

bool addItem(
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    char itemSymbol)
{
    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        return false;
    }

    inventory[inventoryCount] = itemSymbol;

    inventoryCount++;

    return true;
}


// 7. Remove an item from inventory

bool removeItem(
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            for (int j = i; j < inventoryCount - 1; j++)
            {
                inventory[j] = inventory[j + 1];
            }

            inventoryCount--;

            inventory[inventoryCount] = '\0';

            return true;
        }
    }

    return false;
}


