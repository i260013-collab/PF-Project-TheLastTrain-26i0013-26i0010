#include "physics.h"
#include "util.h"

using namespace std;

static bool liftCanConnectFloors(int fromFloor, int toFloor);

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {
    outConnType = CONN_NONE;

    if (fromF < 1 || fromF > NUM_FLOORS ||
        toF < 1 || toF > NUM_FLOORS ||
        fromR < 1 || fromR > ROOMS_PER_FLOOR ||
        toR < 1 || toR > ROOMS_PER_FLOOR) {
        return false;
    }

    // Staircase connections keep the player in room 1.
    if (fromR == 1 && toR == 1) {
        if (fromF == 1 && toF == 2) {
            outConnType = CONN_STAIR;
            return true;
        }
        if (fromF == 2 && toF == 1) {
            outConnType = CONN_STAIR;
            return true;
        }
        if (fromF == 2 && toF == 3) {
            outConnType = CONN_STAIR;
            return true;
        }
        if (fromF == 3 && toF == 2) {
            outConnType = CONN_STAIR;
            return true;
        }
        if (fromF == 4 && toF == 5) {
            outConnType = CONN_STAIR;
            return true;
        }
        if (fromF == 5 && toF == 4) {
            outConnType = CONN_STAIR;
            return true;
        }
    }

    // Lift 1 connects corresponding rooms 2 and 3 on floors 1 and 2.
    if ((fromR == 2 || fromR == 3) && fromR == toR) {
        if (fromF == 1 && toF == 2) {
            outConnType = CONN_LIFT_1;
            return true;
        }
        if (fromF == 2 && toF == 1) {
            outConnType = CONN_LIFT_1;
            return true;
        }
    }

    // Lift 2 connects floor 2, floor 4, and floor 5 through room 4.
    if (fromR == 4 && toR == 4 && liftCanConnectFloors(fromF, toF)) {
        outConnType = CONN_LIFT_2;
        return true;
    }

    // Ordinary horizontal movement uses the connection between rooms.
    if (fromF == toF) {
        int floorIndex = fromF - 1;

        if (fromR == toR + 1) {
            outConnType = horizontalConn[floorIndex][toR - 1];
            if (outConnType == CONN_NONE) {
                return false;
            }
            return true;
        }
        if (toR == fromR + 1) {
            outConnType = horizontalConn[floorIndex][fromR - 1];
            if (outConnType == CONN_NONE) {
                return false;
            }
            return true;
        }
    }

    return false;
}

static bool liftCanConnectFloors(int fromFloor, int toFloor) {
    if (fromFloor == 2 && (toFloor == 4 || toFloor == 5)) {
        return true;
    }
    if (fromFloor == 4 && (toFloor == 2 || toFloor == 5)) {
        return true;
    }
    if (fromFloor == 5 && (toFloor == 2 || toFloor == 4)) {
        return true;
    }
    return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) {
        return false;
    }
    if (connType == CONN_SOLID_WALL || connType == CONN_NONE) {
        return false;
    }
    if (connType == CONN_LOCKED_DOOR) {
        return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    }
    if (connType == CONN_LIFT_1) {
        return true;
    }
    if (connType == CONN_LIFT_2) {
        if (lift2Operational &&
            hasItem(inventory, inventoryCount, ENT_LIFT_PASS)) {
            return true;
        }
        return !lift2Operational &&
               emergencyTripsLeft > 0 &&
               hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD);
    }
    return true;
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore) {
    score = clampInt(score + deltaScore, 0, 999999);
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    for (int index = 0; index < inventoryCount; index++) {
        if (inventory[index] == itemSymbol) {
            return true;
        }
    }
    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount >= MAX_INVENTORY_CAPACITY) {
        return false;
    }
    if (itemSymbol == ENT_NONE) {
        return false;
    }

    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    for (int index = 0; index < inventoryCount; index++) {
        if (inventory[index] == itemSymbol) {
            for (int nextIndex = index; nextIndex < inventoryCount - 1; nextIndex++) {
                inventory[nextIndex] = inventory[nextIndex + 1];
            }
            inventoryCount--;
            inventory[inventoryCount] = ENT_NONE;
            return true;
        }
    }
    return false;
}
