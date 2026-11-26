#include "switches.h"
#include "util.h"
#include "physics.h"
#include <cstring>

using namespace std;

bool canUseLift1(int fromFloor, int toFloor) {
    if (fromFloor == 1 && toFloor == 2) {
        return true;
    }
    if (fromFloor == 2 && toFloor == 1) {
        return true;
    }
    return false;
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    if (!lift2Operational) {
        if (emergencyTripsLeft <= 0) {
            return false;
        }
    }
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

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score,
                             int& emergencyTripsLeft) {
    if (!hasItem(inventory, inventoryCount, ENT_FUSE)) {
        return false;
    }
    if (objectives[OBJ_FUSE_INSTALLED]) {
        return false;
    }

    if (!removeItem(inventory, inventoryCount, ENT_FUSE)) {
        return false;
    }

    objectives[OBJ_FUSE_COLLECTED] = true;
    objectives[OBJ_FUSE_INSTALLED] = true;
    objectives[OBJ_LIFT2_ACTIVE] = true;
    emergencyTripsLeft = 0;
    applyScoreDelta(score, SCORE_INSTALL_FUSE);
    return true;
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    if (enteredCode == nullptr) {
        return false;
    }

    if (!objectives[OBJ_CLUE_4]) {
        return false;
    }
    if (!objectives[OBJ_CLUE_2]) {
        return false;
    }
    if (!objectives[OBJ_CLUE_7]) {
        return false;
    }
    if (strcmp(enteredCode, "427") != 0) {
        return false;
    }
    return true;
}
