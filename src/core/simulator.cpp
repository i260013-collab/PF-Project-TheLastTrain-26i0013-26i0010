#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <string>

using namespace std;

static bool isEntityInRoom(char itemSymbol, int currentFloor, int currentRoom,
                           const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCount) {
    int floorIndex = currentFloor - 1;
    int roomIndex = currentRoom - 1;

    for (int index = 0; index < entityCount; index++) {
        if (roomEntities[floorIndex][roomIndex][index] == itemSymbol) {
            return true;
        }
    }
    return false;
}

static void removeEntity(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         int& entityCount, int currentFloor, int currentRoom,
                         char itemSymbol) {
    int floorIndex = currentFloor - 1;
    int roomIndex = currentRoom - 1;

    for (int index = 0; index < entityCount; index++) {
        if (roomEntities[floorIndex][roomIndex][index] == itemSymbol) {
            for (int nextIndex = index; nextIndex < entityCount - 1; nextIndex++) {
                roomEntities[floorIndex][roomIndex][nextIndex] =
                    roomEntities[floorIndex][roomIndex][nextIndex + 1];
            }
            entityCount--;
            roomEntities[floorIndex][roomIndex][entityCount] = ENT_NONE;
            return;
        }
    }
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {
    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) {
        cout << "F" << targetFloor << "-R" << targetRoom
             << " is not a valid location. Floors are 1-" << NUM_FLOORS
             << " and rooms are 1-" << ROOMS_PER_FLOOR << ".\n";
        return false;
    }

    if (targetFloor == currentFloor && targetRoom == currentRoom) {
        cout << "You are already at F" << currentFloor << "-R" << currentRoom << ".\n";
        return false;
    }

    char connectionType = CONN_NONE;
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom,
                             horizontalConn, connectionType)) {
        cout << "Cannot move directly from F" << currentFloor << "-R" << currentRoom
             << " to F" << targetFloor << "-R" << targetRoom
             << ". Move through connected rooms, stairs, or lifts.\n";
        return false;
    }
    if (!canTraverse(targetFloor, targetRoom, connectionType, inventory, inventoryCount,
                     emergencyTripsLeft, lift2Operational)) {
        if (connectionType == CONN_LOCKED_DOOR) {
            cout << "That door is locked. You need the Master Key.\n";
        } else if (connectionType == CONN_LIFT_2) {
            if (lift2Operational) {
                cout << "Lift 2 requires the Lift Pass.\n";
            } else if (emergencyTripsLeft <= 0) {
                cout << "Lift 2 is offline and no emergency trips remain.\n";
            } else {
                cout << "Lift 2 is offline. The Emergency Access Card is required.\n";
            }
        } else {
            cout << "That route cannot be used.\n";
        }
        return false;
    }

    if (connectionType == CONN_DOOR) {
        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY,
                           COST_MOVE_ORDINARY_TIME);
    } else if (connectionType == CONN_WINDOW) {
        applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY,
                           COST_MOVE_WINDOW_TIME);
    } else if (connectionType == CONN_STAIR) {
        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY,
                           COST_MOVE_ORDINARY_TIME);
    } else if (connectionType == CONN_LIFT_1 ||
               connectionType == CONN_LIFT_2) {
        applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY,
                           COST_MOVE_LIFT_TIME);
        bool normalLift2Access = lift2Operational &&
            hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
        if (connectionType == CONN_LIFT_2 && !normalLift2Access &&
            emergencyTripsLeft > 0) {
            emergencyTripsLeft--;
        }
    } else {
        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY,
                           COST_MOVE_ORDINARY_TIME);
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << "Moved to F" << currentFloor << "-R" << currentRoom << ".\n";
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score) {
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    cout << "You inspect F" << currentFloor << "-R" << currentRoom << ".\n";

    if (entityCount == 0) {
        cout << "There is nothing in this room.\n";
        return true;
    }

    bool discoveredClue4 = currentFloor == 3 && currentRoom == 2 &&
        isEntityInRoom(ENT_CLUE_4, currentFloor, currentRoom,
                       roomEntities, entityCount) &&
        !objectives[OBJ_CLUE_4];
    bool discoveredClue2 = currentFloor == 4 && currentRoom == 3 &&
        isEntityInRoom(ENT_CLUE_2, currentFloor, currentRoom,
                       roomEntities, entityCount) &&
        !objectives[OBJ_CLUE_2];
    bool discoveredClue7 = currentFloor == 5 && currentRoom == 1 &&
        isEntityInRoom(ENT_CLUE_7, currentFloor, currentRoom,
                       roomEntities, entityCount) &&
        !objectives[OBJ_CLUE_7];

    if (discoveredClue4) {
        objectives[OBJ_CLUE_4] = true;
        applyScoreDelta(score, SCORE_CLUE_FOUND);
    }
    if (discoveredClue2) {
        objectives[OBJ_CLUE_2] = true;
        applyScoreDelta(score, SCORE_CLUE_FOUND);
    }
    if (discoveredClue7) {
        objectives[OBJ_CLUE_7] = true;
        applyScoreDelta(score, SCORE_CLUE_FOUND);
    }

    int floorIndex = currentFloor - 1;
    int roomIndex = currentRoom - 1;
    for (int index = 0; index < entityCount; index++) {
        cout << "- " << getEntityName(roomEntities[floorIndex][roomIndex][index]) << "\n";
    }
    if (discoveredClue4) {
        cout << "Clue Digit 4 discovered: +10 score.\n";
    }
    if (discoveredClue2) {
        cout << "Clue Digit 2 discovered: +10 score.\n";
    }
    if (discoveredClue7) {
        cout << "Clue Digit 7 discovered: +10 score.\n";
    }

    if (objectives[OBJ_CLUE_4]) {
        removeEntity(roomEntities, entityCount, currentFloor, currentRoom,
                     ENT_CLUE_4);
    }
    if (objectives[OBJ_CLUE_2]) {
        removeEntity(roomEntities, entityCount, currentFloor, currentRoom,
                     ENT_CLUE_2);
    }
    if (objectives[OBJ_CLUE_7]) {
        removeEntity(roomEntities, entityCount, currentFloor, currentRoom,
                     ENT_CLUE_7);
    }
    return true;
}

static bool collectPassenger(int currentFloor, int currentRoom,
                             int& energy, int& time, int& score,
                             char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                             int& entityCount,
                             char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES]) {
    if (!hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT)) {
        cout << "The passenger needs the Medical Kit before rescue.\n";
        return false;
    }

    removeEntity(roomEntities, entityCount, currentFloor, currentRoom, ENT_PASSENGER);
    removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY,
                       COST_ITEM_PICKUP_TIME);
    if (!objectives[OBJ_PASSENGER_RESCUED]) {
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
    }
    cout << "Passenger rescued.\n";
    return true;
}

static bool collectCat(int currentFloor, int currentRoom,
                       int& energy, int& time, int& score,
                       char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int& entityCount,
                       char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                       bool objectives[NUM_OBJECTIVES]) {
    if (!hasItem(inventory, inventoryCount, ENT_CAT_CARRIER)) {
        cout << "You found the cat, but need the cat carrier first.\n";
        return false;
    }

    removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
    removeEntity(roomEntities, entityCount, currentFloor, currentRoom, ENT_CAT);
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY,
                       COST_ITEM_PICKUP_TIME);
    if (!objectives[OBJ_CAT_SECURED]) {
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
    }
    cout << "Cat secured in the carrier.\n";
    return true;
}

static bool collectResourceItem(char itemSymbol, int currentFloor, int currentRoom,
                                int& energy, int& time,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {
    removeEntity(roomEntities, entityCount, currentFloor, currentRoom, itemSymbol);
    if (itemSymbol == ENT_ENERGY_PACK) {
        applyResourceDelta(energy, time,
                           BONUS_ENERGY_PACK + COST_ITEM_PICKUP_ENERGY,
                           COST_ITEM_PICKUP_TIME);
        cout << "Energy Pack collected: restored 25 Energy.\n";
    } else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        applyResourceDelta(energy, time,
                           BONUS_EMERGENCY_TOOLKIT + COST_ITEM_PICKUP_ENERGY,
                           COST_ITEM_PICKUP_TIME);
        cout << "Emergency Toolkit collected: restored 15 Energy.\n";
    } else {
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY,
                           BONUS_OBSERVATION_TOKEN + COST_ITEM_PICKUP_TIME);
        cout << "Observation Token collected: restored 15 Time.\n";
    }
    return true;
}

static bool collectEmergencyCard(int currentFloor, int currentRoom,
                                 int& energy, int& time,
                                 char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                 int& entityCount,
                                 char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                                 bool objectives[NUM_OBJECTIVES],
                                 int& emergencyTripsLeft) {
    if (inventoryCount >= MAX_INVENTORY_CAPACITY) {
        cout << "Your inventory is full.\n";
        return false;
    }
    if (!addItem(inventory, inventoryCount, ENT_EMERGENCY_CARD)) {
        cout << "The item could not be collected.\n";
        return false;
    }

    removeEntity(roomEntities, entityCount, currentFloor, currentRoom,
                 ENT_EMERGENCY_CARD);
    if (objectives[OBJ_FUSE_INSTALLED]) {
        emergencyTripsLeft = 0;
        cout << "Emergency Access Card collected, but Lift 2 is already repaired; no emergency trips are available.\n";
    } else {
        emergencyTripsLeft = 3;
        cout << "Emergency Access Card collected: 3 emergency Lift 2 trips available.\n";
    }
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY,
                       COST_ITEM_PICKUP_TIME);
    return true;
}

static bool collectInventoryItem(char itemSymbol, int currentFloor, int currentRoom,
                                 int& energy, int& time, int& score,
                                 char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                 int& entityCount,
                                 char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                                 bool objectives[NUM_OBJECTIVES]) {
    if (inventoryCount >= MAX_INVENTORY_CAPACITY) {
        cout << "Your inventory is full.\n";
        return false;
    }
    if (!addItem(inventory, inventoryCount, itemSymbol)) {
        cout << "The item could not be collected.\n";
        return false;
    }

    removeEntity(roomEntities, entityCount, currentFloor, currentRoom, itemSymbol);
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY,
                       COST_ITEM_PICKUP_TIME);

    if (itemSymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY]) {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
    } else if (itemSymbol == ENT_FUSE && !objectives[OBJ_FUSE_COLLECTED]) {
        objectives[OBJ_FUSE_COLLECTED] = true;
    } else if (itemSymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS]) {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
    } else if (itemSymbol == ENT_CAT_CARRIER && !objectives[OBJ_CAT_CARRIER]) {
        objectives[OBJ_CAT_CARRIER] = true;
    } else if (itemSymbol == ENT_CABINET_TRAIN_KEY &&
               !objectives[OBJ_TRAIN_KEY]) {
        objectives[OBJ_TRAIN_KEY] = true;
        applyScoreDelta(score, SCORE_TRAIN_KEY);
    }

    cout << "Collected " << getEntityName(itemSymbol) << ".\n";
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    if (!isEntityInRoom(itemSymbol, currentFloor, currentRoom,
                        roomEntities, entityCount)) {
        cout << "That item is not in this room.\n";
        return false;
    }

    if (itemSymbol == ENT_CONTROL_PANEL) {
        cout << "The control panel is a fixed fixture, not a collectible. Use the fuse here.\n";
        return false;
    }

    if (itemSymbol == ENT_CLUE_4 ||
        itemSymbol == ENT_CLUE_2 ||
        itemSymbol == ENT_CLUE_7) {
        cout << "Clue digits are discovered by inspecting the room.\n";
        return false;
    }

    if (itemSymbol == ENT_PASSENGER) {
        return collectPassenger(currentFloor, currentRoom, energy, time, score,
                                roomEntities, entityCount, inventory,
                                inventoryCount, objectives);
    }

    if (itemSymbol == ENT_CAT) {
        return collectCat(currentFloor, currentRoom, energy, time, score,
                          roomEntities, entityCount, inventory,
                          inventoryCount, objectives);
    }

    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is locked. Enter the three-digit code first.\n";
        return false;
    }

    if (itemSymbol == ENT_ENERGY_PACK ||
        itemSymbol == ENT_EMERGENCY_TOOLKIT ||
        itemSymbol == ENT_OBSERVATION_TOKEN) {
        return collectResourceItem(itemSymbol, currentFloor, currentRoom,
                                   energy, time, roomEntities, entityCount);
    }

    if (itemSymbol == ENT_EMERGENCY_CARD) {
        return collectEmergencyCard(currentFloor, currentRoom, energy, time,
                                    roomEntities, entityCount, inventory,
                                    inventoryCount, objectives,
                                    emergencyTripsLeft);
    }

    return collectInventoryItem(itemSymbol, currentFloor, currentRoom,
                                energy, time, score, roomEntities,
                                entityCount, inventory, inventoryCount,
                                objectives);
}

static bool useFuseAtControlPanel(int currentFloor, int currentRoom,
                                  int& score,
                                  char inventory[MAX_INVENTORY_CAPACITY],
                                  int& inventoryCount,
                                  bool objectives[NUM_OBJECTIVES],
                                  int& emergencyTripsLeft) {
    if (currentFloor != 3 || currentRoom != 4) {
        cout << "Use the fuse at the F3-R4 control panel.\n";
        return false;
    }

    if (!installFuseControlPanel(inventory, inventoryCount, objectives, score,
                                 emergencyTripsLeft)) {
        cout << "The fuse is already installed.\n";
        return false;
    }

    cout << "Fuse installed. Lift 2 is now active.\n";
    cout << "Unused emergency trips have expired.\n";
    return true;
}

static bool useTrainKeyToPrepareTrain(int currentFloor, int currentRoom,
                                      int& energy, int& time, int& score,
                                      char inventory[MAX_INVENTORY_CAPACITY],
                                      int& inventoryCount,
                                      bool objectives[NUM_OBJECTIVES]) {
    bool trainReady =
        objectives[OBJ_TRAIN_KEY] &&
        currentFloor == 5 && currentRoom == 2 &&
        objectives[OBJ_MASTER_KEY] &&
        objectives[OBJ_CLUE_4] &&
        objectives[OBJ_CLUE_2] &&
        objectives[OBJ_CLUE_7] &&
        objectives[OBJ_CABINET_UNLOCKED] &&
        objectives[OBJ_FUSE_COLLECTED] &&
        objectives[OBJ_FUSE_INSTALLED] &&
        objectives[OBJ_LIFT2_ACTIVE] &&
        objectives[OBJ_LIFT_PASS] &&
        objectives[OBJ_PASSENGER_RESCUED] &&
        objectives[OBJ_CAT_CARRIER] &&
        objectives[OBJ_CAT_SECURED];

    if (!trainReady) {
        cout << "The train is not ready. Board at F5-R2 and complete all rescue and puzzle objectives first.\n";
        return false;
    }
    if (objectives[OBJ_TRAIN_PREPARED]) {
        cout << "The train is already prepared.\n";
        return false;
    }

    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY,
                       COST_ITEM_USE_TIME);
    if (energy <= 0 || time <= 0) {
        cout << "Resources ran out before the train could depart.\n";
        return true;
    }

    objectives[OBJ_TRAIN_PREPARED] = true;
    objectives[OBJ_MISSION_WON] = true;
    applyScoreDelta(score, SCORE_PREPARE_TRAIN);
    applyScoreDelta(score, SCORE_MISSION_VICTORY);
    cout << "The train is prepared. Mission accomplished!\n";
    removeItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        cout << "That item is not in your inventory.\n";
        return false;
    }

    if (itemSymbol == ENT_ENERGY_PACK) {
        removeItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        cout << "Used an Energy Pack.\n";
    } else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        removeItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << "Used an Emergency Toolkit.\n";
    } else if (itemSymbol == ENT_MEDICAL_KIT) {
        cout << "The Medical Kit is used automatically when rescuing the passenger.\n";
        return false;
    } else if (itemSymbol == ENT_FUSE) {
        if (!useFuseAtControlPanel(currentFloor, currentRoom, score, inventory,
                                   inventoryCount, objectives,
                                   emergencyTripsLeft)) {
            return false;
        }
    } else if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        return useTrainKeyToPrepareTrain(currentFloor, currentRoom, energy,
                                         time, score, inventory,
                                         inventoryCount, objectives);
    } else {
        cout << "This item cannot be used by itself.\n";
        return false;
    }

    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY,
                       COST_ITEM_USE_TIME);
    return true;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                int& energy, int& time,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {
    (void)roomEntities;
    (void)entityCount;

    if (currentFloor != 5 || currentRoom != 1) {
        cout << "There is no cabinet in this room.\n";
        return false;
    }
    if (!verifyCabinetCode(code, objectives)) {
        cout << "The cabinet code is incorrect or clues are missing.\n";
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is already unlocked.\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

    cout << "Cabinet unlocked. The train key is now in this room.\n";
    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (energy <= 0 || time <= 0) {
        return true;
    }
    if (objectives[OBJ_MISSION_WON]) {
        return true;
    }
    if (objectives[OBJ_MISSION_FAILED]) {
        return true;
    }
    if (energy <= 0 || time <= 0) {
        return true;
    }
    return false;
}

static void printCommandHelp() {
    cout << "\nCommands:\n";
    cout << "  move F R       - move to a floor and room\n";
    cout << "  inspect        - inspect the current room\n";
    cout << "  collect SYMBOL - collect one item using its symbol\n";
    cout << "  use SYMBOL     - use an inventory item\n";
    cout << "  cabinet 427    - enter the cabinet code\n";
    cout << "  status         - show status and inventory\n";
    cout << "  map            - show the building map\n";
    cout << "  objectives     - show objective checklist\n";
    cout << "  save           - save the game\n";
    cout << "  load           - load the game\n";
    cout << "  help           - show commands\n";
    cout << "  quit           - end the game\n";
}

static bool initializeNewGame(
    int& playerFloor, int& playerRoom, int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (!loadBuildingMap("data/building.txt", horizontalConn,
                         roomEntities, entityCounts)) {
        cout << "Could not reload data/building.txt to start a new game.\n";
        return false;
    }
    if (!loadInitialState("data/initial-state.txt", playerFloor, playerRoom,
                          energy, time, score, inventory, inventoryCount,
                          objectives, emergencyTripsLeft)) {
        cout << "Could not reload data/initial-state.txt to start a new game.\n";
        return false;
    }
    return true;
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    bool canStart = true;
    bool loadedSavedGame = false;
    bool choiceMade = false;
    while (!choiceMade) {
        cout << "Start (N)ew game or (L)oad saved game? ";
        string choice;
        if (!(cin >> choice)) {
            cout << "Input ended before a game mode was selected.\n";
            return;
        }

        if (choice == "N" || choice == "n") {
            canStart = initializeNewGame(
                playerFloor, playerRoom, energy, time, score,
                inventory, inventoryCount, objectives, emergencyTripsLeft,
                horizontalConn, roomEntities, entityCounts);
            choiceMade = true;
            if (!canStart) {
                return;
            }
        } else if (choice == "L" || choice == "l") {
            if (loadGameStateFromFile(
                    "out/savegame.txt", playerFloor, playerRoom,
                    energy, time, score, inventory, inventoryCount,
                    objectives, emergencyTripsLeft, roomEntities, entityCounts)) {
                loadedSavedGame = true;
                choiceMade = true;
                cout << "Game loaded from out/savegame.txt.\n";
            } else {
                cout << "Could not load out/savegame.txt. Choose N to start a new game or L to retry.\n";
            }
        } else {
            cout << "Choose N for a new game or L to load a saved game.\n";
        }
    }

    int selectedRoom = 1;
    if (!loadedSavedGame) {
        cout << "Choose a starting room on floor 1 (1 to 4): ";
        if (!(cin >> selectedRoom)) {
            cout << "Input ended before a starting room was selected.\n";
            return;
        }
        while (selectedRoom < 1 || selectedRoom > ROOMS_PER_FLOOR ||
               !validateStartingRoom(1, selectedRoom, horizontalConn)) {
            cout << "Invalid room. Choose 1, 2, 3, or 4: ";
            cin.clear();
            cin.ignore(1000, '\n');
            if (!(cin >> selectedRoom)) {
                cout << "Input ended before a starting room was selected.\n";
                return;
            }
        }

        playerFloor = 1;
        playerRoom = selectedRoom;
        cout << "\nStarting at F" << playerFloor << "-R" << playerRoom << ".\n";
    } else {
        cout << "\nResuming saved game at F" << playerFloor << "-R"
             << playerRoom << ".\n";
    }

    printCommandHelp();

    bool running = true;
    bool quitRequested = false;
    while (running && canStart) {
        if (energy <= 0 || time <= 0) {
            objectives[OBJ_MISSION_FAILED] = true;
            objectives[OBJ_MISSION_WON] = false;
            running = false;
            break;
        }
        if (objectives[OBJ_MISSION_WON]) {
            running = false;
            break;
        }

        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);
        int floorIndex = playerFloor - 1;
        int roomIndex = playerRoom - 1;
        renderRoomDetails(playerFloor, playerRoom, roomEntities,
                          entityCounts[floorIndex][roomIndex], objectives);

        cout << "\nCommand: ";
        string commandLine;
        if (!getline(cin >> ws, commandLine)) {
            cout << "Input ended. The game will now stop.\n";
            objectives[OBJ_MISSION_FAILED] = true;
            running = false;
            continue;
        }

        istringstream commandInput(commandLine);
        string command;
        commandInput >> command;
        if (command == "move") {
            int targetFloor = 0;
            int targetRoom = 0;
            string extraArgument;
            if (!(commandInput >> targetFloor >> targetRoom) ||
                (commandInput >> extraArgument)) {
                cout << "Usage: move F R (for example: move 3 3).\n";
            } else {
                handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom,
                                  energy, time, horizontalConn, inventory,
                                  inventoryCount, emergencyTripsLeft,
                                  objectives[OBJ_LIFT2_ACTIVE]);
            }
        } else if (command == "inspect") {
            handleInspectCommand(playerFloor, playerRoom, energy, time,
                                 roomEntities, entityCounts[floorIndex][roomIndex],
                                 objectives, score);
        } else if (command == "collect") {
            string itemSymbolText;
            string extraArgument;
            if (!(commandInput >> itemSymbolText) || itemSymbolText.length() != 1 ||
                (commandInput >> extraArgument)) {
                cout << "Usage: collect SYMBOL (collect one item at a time).\n";
            } else {
                handleCollectCommand(itemSymbolText[0], playerFloor, playerRoom,
                                     energy, time, score, roomEntities,
                                     entityCounts[floorIndex][roomIndex],
                                     inventory, inventoryCount, objectives,
                                     emergencyTripsLeft);
            }
        } else if (command == "use") {
            string itemSymbolText;
            string extraArgument;
            if (!(commandInput >> itemSymbolText) || itemSymbolText.length() != 1 ||
                (commandInput >> extraArgument)) {
                cout << "Usage: use SYMBOL.\n";
            } else {
                handleUseCommand(itemSymbolText[0], playerFloor, playerRoom,
                                 energy, time, score, inventory,
                                 inventoryCount, objectives, emergencyTripsLeft);
            }
        } else if (command == "cabinet") {
            string code;
            string extraArgument;
            if (!(commandInput >> code) || (commandInput >> extraArgument)) {
                cout << "Usage: cabinet CODE (for example: cabinet 427).\n";
            } else {
                handleUnlockCabinetCommand(code.c_str(), playerFloor, playerRoom,
                                           energy, time,
                                           objectives, score, roomEntities,
                                           entityCounts[floorIndex][roomIndex]);
            }
        } else if (command == "status") {
            renderDashboard(playerFloor, playerRoom, energy, time, score,
                            inventory, inventoryCount, emergencyTripsLeft);
            renderObjectivesChecklist(objectives);
        } else if (command == "map") {
            renderAsciiBuilding(playerFloor, playerRoom);
        } else if (command == "objectives") {
            renderObjectivesChecklist(objectives);
        } else if (command == "save") {
            filesystem::create_directories("out");
            if (saveGameStateToFile("out/savegame.txt", playerFloor, playerRoom,
                                    energy, time, score, inventory, inventoryCount,
                                    objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts)) {
                cout << "Game saved to out/savegame.txt.\n";
            } else {
                cout << "Could not save the game.\n";
            }
        } else if (command == "load") {
            int previousFloor = playerFloor;
            int previousRoom = playerRoom;
            int previousEnergy = energy;
            int previousTime = time;
            int previousScore = score;
            int previousInventoryCount = inventoryCount;
            int previousEmergencyTrips = emergencyTripsLeft;
            char previousInventory[MAX_INVENTORY_CAPACITY];
            bool previousObjectives[NUM_OBJECTIVES];
            char previousRoomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
            int previousEntityCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

            for (int index = 0; index < MAX_INVENTORY_CAPACITY; index++) {
                previousInventory[index] = inventory[index];
            }
            for (int index = 0; index < NUM_OBJECTIVES; index++) {
                previousObjectives[index] = objectives[index];
            }
            for (int floorIndex = 0; floorIndex < NUM_FLOORS; floorIndex++) {
                for (int roomIndex = 0; roomIndex < ROOMS_PER_FLOOR; roomIndex++) {
                    previousEntityCounts[floorIndex][roomIndex] =
                        entityCounts[floorIndex][roomIndex];
                    for (int entityIndex = 0;
                         entityIndex < MAX_ENTITIES_PER_ROOM;
                         entityIndex++) {
                        previousRoomEntities[floorIndex][roomIndex][entityIndex] =
                            roomEntities[floorIndex][roomIndex][entityIndex];
                    }
                }
            }

            if (loadGameStateFromFile("out/savegame.txt", playerFloor, playerRoom,
                                      energy, time, score, inventory, inventoryCount,
                                      objectives, emergencyTripsLeft,
                                      roomEntities, entityCounts)) {
                cout << "Game loaded from out/savegame.txt.\n";
            } else {
                cout << "Could not load out/savegame.txt.\n";
                playerFloor = previousFloor;
                playerRoom = previousRoom;
                energy = previousEnergy;
                time = previousTime;
                score = previousScore;
                inventoryCount = previousInventoryCount;
                emergencyTripsLeft = previousEmergencyTrips;
                for (int index = 0; index < MAX_INVENTORY_CAPACITY; index++) {
                    inventory[index] = previousInventory[index];
                }
                for (int index = 0; index < NUM_OBJECTIVES; index++) {
                    objectives[index] = previousObjectives[index];
                }
                for (int floorIndex = 0; floorIndex < NUM_FLOORS; floorIndex++) {
                    for (int roomIndex = 0; roomIndex < ROOMS_PER_FLOOR; roomIndex++) {
                        entityCounts[floorIndex][roomIndex] =
                            previousEntityCounts[floorIndex][roomIndex];
                        for (int entityIndex = 0;
                             entityIndex < MAX_ENTITIES_PER_ROOM;
                             entityIndex++) {
                            roomEntities[floorIndex][roomIndex][entityIndex] =
                                previousRoomEntities[floorIndex][roomIndex][entityIndex];
                        }
                    }
                }
            }
        } else if (command == "help") {
            printCommandHelp();
        } else if (command == "quit") {
            quitRequested = true;
            running = false;
        } else {
            cout << "Unknown command. Type 'help' for the command list.\n";
        }

        if (checkEndConditions(energy, time, objectives)) {
            running = false;
        }
    }

    bool victory = objectives[OBJ_MISSION_WON] &&
                   energy > 0 && time > 0;
    if (!victory && (energy <= 0 || time <= 0)) {
        objectives[OBJ_MISSION_FAILED] = true;
        objectives[OBJ_MISSION_WON] = false;
    }
    filesystem::create_directories("out");
    bool summaryWritten = writeGameSummaryReport(
        "out/game_summary.txt", score, energy, time, objectives, victory);

    if (victory) {
        printHeader("MISSION SUCCESS");
    } else if (quitRequested) {
        printHeader("MISSION ENDED");
    } else {
        printHeader("MISSION FAILED");
    }
    cout << "Final score: " << score << "\n";
    cout << "Remaining energy: " << energy << "\n";
    cout << "Remaining time: " << time << "\n";
    if (summaryWritten) {
        cout << "Summary saved to out/game_summary.txt\n";
    } else {
        cout << "Could not write out/game_summary.txt.\n";
    }
}
