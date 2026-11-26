#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>

using namespace std;

static const char* getRoomName(int floor, int room) {
    static const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] = {
        {"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
        {"Lounge", "Archive", "Lab", "Meeting Room"},
        {"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
        {"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
        {"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}
    };

    if (floor < 1 || floor > NUM_FLOORS ||
        room < 1 || room > ROOMS_PER_FLOOR) {
        return "Unknown Room";
    }
    return roomNames[floor - 1][room - 1];
}

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft) {
    cout << "\n========================================\n";
    cout << " LOCATION: F" << playerFloor << "-R" << playerRoom
         << " - " << getRoomName(playerFloor, playerRoom) << "\n";
    cout << " Energy: " << energy << "   Time: " << time << "   Score: " << score << "\n";
    cout << " Emergency trips: " << emergencyTripsLeft << "\n";
    cout << " Inventory (" << inventoryCount << "/" << MAX_INVENTORY_CAPACITY << "): ";
    if (inventoryCount == 0) {
        cout << "empty";
    } else {
        for (int index = 0; index < inventoryCount; index++) {
            if (index > 0) {
                cout << ", ";
            }
            cout << getEntityName(inventory[index]) << " [" << inventory[index] << "]";
        }
    }
    cout << "\n========================================\n";
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount,
                       const bool objectives[NUM_OBJECTIVES]) {
    cout << "\nF" << floor << "-R" << room << " contains:\n";
    if (entityCount == 0) {
        cout << "- nothing\n";
        return;
    }

    int floorIndex = floor - 1;
    int roomIndex = room - 1;
    int visibleEntityCount = 0;
    for (int index = 0; index < entityCount; index++) {
        char entity = roomEntities[floorIndex][roomIndex][index];
        bool isClue = entity == ENT_CLUE_4 ||
                      entity == ENT_CLUE_2 ||
                      entity == ENT_CLUE_7;
        bool clueDiscovered =
            (entity == ENT_CLUE_4 && objectives[OBJ_CLUE_4]) ||
            (entity == ENT_CLUE_2 && objectives[OBJ_CLUE_2]) ||
            (entity == ENT_CLUE_7 && objectives[OBJ_CLUE_7]);
        if (clueDiscovered) {
            continue;
        }

        visibleEntityCount++;
        if (isClue) {
            cout << "- Inspect to reveal\n";
        } else {
            cout << "- " << getEntityName(entity) << " [" << entity << "]\n";
        }
    }
    if (visibleEntityCount == 0) {
        cout << "- nothing\n";
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom) {
    cout << "\n========== BUILDING MAP ==========\n";
    for (int floor = NUM_FLOORS; floor >= 1; floor--) {
        cout << "F" << floor << ": ";
        for (int room = 1; room <= ROOMS_PER_FLOOR; room++) {
            if (playerFloor == floor && playerRoom == room) {
                cout << "[YOU]";
            } else {
                cout << "[R" << room << "]";
            }
            if (room < ROOMS_PER_FLOOR) {
                cout << "  ";
            }
        }
        cout << "\n";
    }
    cout << "Stairs: F1-R1-F2-R1-F3-R1 / F4-R1-F5-R1\n";
    cout << "Lift 1: F1-R3-F2-R3\n";
    cout << "Lift 2: F2-R4-F4-R4-F5-R4\n";
    cout << "=================================\n";
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    cout << "\n========== OBJECTIVES ==========\n";
    cout << "[0] " << (objectives[OBJ_MASTER_KEY] ? "[X]" : "[ ]") << " Master Key\n";
    cout << "[1] " << (objectives[OBJ_CLUE_4] ? "[X] Clue 4" : "[ ] Clue digit ?") << "\n";
    cout << "[2] " << (objectives[OBJ_CLUE_2] ? "[X] Clue 2" : "[ ] Clue digit ?") << "\n";
    cout << "[3] " << (objectives[OBJ_CLUE_7] ? "[X] Clue 7" : "[ ] Clue digit ?") << "\n";
    cout << "[4] " << (objectives[OBJ_CABINET_UNLOCKED] ? "[X]" : "[ ]") << " Cabinet unlocked\n";
    cout << "[5] " << (objectives[OBJ_TRAIN_KEY] ? "[X]" : "[ ]") << " Train key\n";
    cout << "[6] " << (objectives[OBJ_FUSE_COLLECTED] ? "[X]" : "[ ]") << " Fuse collected\n";
    cout << "[7] " << (objectives[OBJ_FUSE_INSTALLED] ? "[X]" : "[ ]") << " Fuse installed\n";
    cout << "[8] " << (objectives[OBJ_LIFT_PASS] ? "[X]" : "[ ]") << " Lift Pass\n";
    cout << "[9] " << (objectives[OBJ_LIFT2_ACTIVE] ? "[X]" : "[ ]") << " Lift 2 active\n";
    cout << "[10] " << (objectives[OBJ_PASSENGER_RESCUED] ? "[X]" : "[ ]") << " Passenger rescued\n";
    cout << "[11] " << (objectives[OBJ_CAT_CARRIER] ? "[X]" : "[ ]") << " Cat carrier collected\n";
    cout << "[12] " << (objectives[OBJ_CAT_SECURED] ? "[X]" : "[ ]") << " Cat secured\n";
    cout << "[13] " << (objectives[OBJ_TRAIN_PREPARED] ? "[X]" : "[ ]") << " Train prepared\n";
    cout << "[14] " << (objectives[OBJ_MISSION_WON] ? "[X]" : "[ ]") << " Mission won\n";
    cout << "[15] " << (objectives[OBJ_MISSION_FAILED] ? "[X]" : "[ ]") << " Mission failed\n";
    cout << "===============================\n";
}
