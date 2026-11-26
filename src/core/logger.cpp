#include "logger.h"
#include "util.h"
#include <fstream>
#include <cerrno>
#include <cstdlib>
#include <cstring>

using namespace std;

static bool parseLongValue(const char* text, long& value) {
    if (text == nullptr || text[0] == '\0') {
        return false;
    }

    char* end = nullptr;
    errno = 0;
    value = strtol(text, &end, 10);
    return errno != ERANGE && end != text && *end == '\0';
}

bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (filename == nullptr || playerFloor < 1 || playerFloor > NUM_FLOORS ||
        playerRoom < 1 || playerRoom > ROOMS_PER_FLOOR ||
        energy < 0 || energy > MAX_ENERGY || time < 0 || time > MAX_TIME ||
        score < 0 || inventoryCount < 0 ||
        inventoryCount > MAX_INVENTORY_CAPACITY ||
        emergencyTripsLeft < 0 || emergencyTripsLeft > 3) {
        return false;
    }
    for (int floorIndex = 0; floorIndex < NUM_FLOORS; floorIndex++) {
        for (int roomIndex = 0; roomIndex < ROOMS_PER_FLOOR; roomIndex++) {
            if (entityCounts[floorIndex][roomIndex] < 0 ||
                entityCounts[floorIndex][roomIndex] > MAX_ENTITIES_PER_ROOM) {
                return false;
            }
        }
    }

    ofstream outputFile(filename);
    if (!outputFile.is_open()) {
        return false;
    }

    outputFile << "PLAYER_FLOOR:" << playerFloor << "\n";
    outputFile << "PLAYER_ROOM:" << playerRoom << "\n";
    outputFile << "ENERGY:" << energy << "\n";
    outputFile << "TIME:" << time << "\n";
    outputFile << "SCORE:" << score << "\n";
    outputFile << "INVENTORY_COUNT:" << inventoryCount << "\n";
    for (int index = 0; index < inventoryCount; index++) {
        outputFile << "INVENTORY:" << inventory[index] << "\n";
    }
    outputFile << "EMERGENCY_TRIPS:" << emergencyTripsLeft << "\n";

    for (int index = 0; index < NUM_OBJECTIVES; index++) {
        outputFile << "OBJECTIVE:" << index << ":" << (objectives[index] ? "YES" : "NO") << "\n";
    }

    for (int floorIndex = 0; floorIndex < NUM_FLOORS; floorIndex++) {
        for (int roomIndex = 0; roomIndex < ROOMS_PER_FLOOR; roomIndex++) {
            outputFile << "ROOM:" << floorIndex + 1 << ":" << roomIndex + 1
                       << ":" << entityCounts[floorIndex][roomIndex] << "\n";
            for (int entityIndex = 0;
                 entityIndex < entityCounts[floorIndex][roomIndex];
                 entityIndex++) {
                outputFile << "ENTITY:" << roomEntities[floorIndex][roomIndex][entityIndex] << "\n";
            }
        }
    }

    outputFile.close();
    return outputFile.good();
}

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (filename == nullptr) {
        return false;
    }

    ifstream inputFile(filename);
    if (!inputFile.is_open()) {
        return false;
    }

    inventoryCount = 0;
    emergencyTripsLeft = 0;
    for (int index = 0; index < MAX_INVENTORY_CAPACITY; index++) {
        inventory[index] = ENT_NONE;
    }
    for (int index = 0; index < NUM_OBJECTIVES; index++) {
        objectives[index] = false;
    }
    for (int floorIndex = 0; floorIndex < NUM_FLOORS; floorIndex++) {
        for (int roomIndex = 0; roomIndex < ROOMS_PER_FLOOR; roomIndex++) {
            entityCounts[floorIndex][roomIndex] = 0;
            for (int entityIndex = 0; entityIndex < MAX_ENTITIES_PER_ROOM; entityIndex++) {
                roomEntities[floorIndex][roomIndex][entityIndex] = ENT_NONE;
            }
        }
    }

    int currentFloor = 1;
    int currentRoom = 1;
    bool invalidState = false;
    bool seenPlayerFloor = false;
    bool seenPlayerRoom = false;
    bool seenEnergy = false;
    bool seenTime = false;
    bool seenScore = false;
    bool seenInventoryCount = false;
    bool seenEmergencyTrips = false;
    int declaredInventoryCount = -1;
    int inventoryLines = 0;
    bool seenObjectives[NUM_OBJECTIVES] = { false };
    bool seenRooms[NUM_FLOORS][ROOMS_PER_FLOOR] = { { false } };
    int expectedEntityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { { 0 } };
    int loadedEntityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { { 0 } };
    char line[MAX_LINE_LEN];
    while (inputFile.getline(line, MAX_LINE_LEN)) {
        trimWhitespace(line);
        char* colon = strchr(line, ':');
        if (colon == nullptr) {
            continue;
        }

        *colon = '\0';
        char* key = line;
        char* value = colon + 1;
        trimWhitespace(key);
        trimWhitespace(value);

        if (strcmp(key, "PLAYER_FLOOR") == 0) {
            if (seenPlayerFloor) {
                invalidState = true;
            }
            seenPlayerFloor = true;
            long parsed = 0;
            if (!parseLongValue(value, parsed)) {
                invalidState = true;
            } else if (parsed >= 1 && parsed <= NUM_FLOORS) {
                playerFloor = static_cast<int>(parsed);
            } else {
                invalidState = true;
            }
        } else if (strcmp(key, "PLAYER_ROOM") == 0) {
            if (seenPlayerRoom) {
                invalidState = true;
            }
            seenPlayerRoom = true;
            long parsed = 0;
            if (!parseLongValue(value, parsed)) {
                invalidState = true;
            } else if (parsed >= 1 && parsed <= ROOMS_PER_FLOOR) {
                playerRoom = static_cast<int>(parsed);
            } else {
                invalidState = true;
            }
        } else if (strcmp(key, "ENERGY") == 0) {
            if (seenEnergy) {
                invalidState = true;
            }
            seenEnergy = true;
            long parsed = 0;
            if (!parseLongValue(value, parsed)) {
                invalidState = true;
            } else if (parsed < 0 || parsed > MAX_ENERGY) {
                invalidState = true;
            } else {
                energy = clampInt(static_cast<int>(parsed), 0, MAX_ENERGY);
            }
        } else if (strcmp(key, "TIME") == 0) {
            if (seenTime) {
                invalidState = true;
            }
            seenTime = true;
            long parsed = 0;
            if (!parseLongValue(value, parsed)) {
                invalidState = true;
            } else if (parsed < 0 || parsed > MAX_TIME) {
                invalidState = true;
            } else {
                time = clampInt(static_cast<int>(parsed), 0, MAX_TIME);
            }
        } else if (strcmp(key, "SCORE") == 0) {
            if (seenScore) {
                invalidState = true;
            }
            seenScore = true;
            long parsed = 0;
            if (!parseLongValue(value, parsed) || parsed < 0 ||
                parsed > 999999) {
                invalidState = true;
            } else {
                score = clampInt(static_cast<int>(parsed), 0, 999999);
            }
        } else if (strcmp(key, "INVENTORY_COUNT") == 0) {
            if (seenInventoryCount) {
                invalidState = true;
            }
            seenInventoryCount = true;
            long parsed = 0;
            if (!parseLongValue(value, parsed) ||
                parsed < 0 || parsed > MAX_INVENTORY_CAPACITY) {
                invalidState = true;
            } else {
                declaredInventoryCount = static_cast<int>(parsed);
            }
        } else if (strcmp(key, "INVENTORY") == 0) {
            if (value[0] == '\0' || value[1] != '\0' ||
                inventoryLines >= MAX_INVENTORY_CAPACITY) {
                invalidState = true;
            } else {
                inventory[inventoryCount] = value[0];
                inventoryCount++;
                inventoryLines++;
            }
        } else if (strcmp(key, "EMERGENCY_TRIPS") == 0) {
            if (seenEmergencyTrips) {
                invalidState = true;
            }
            seenEmergencyTrips = true;
            long parsed = 0;
            if (!parseLongValue(value, parsed) ||
                parsed < 0 || parsed > 3) {
                invalidState = true;
                emergencyTripsLeft = 0;
            } else {
                emergencyTripsLeft = static_cast<int>(parsed);
            }
        } else if (strcmp(key, "OBJECTIVE") == 0) {
            char* secondColon = strchr(value, ':');
            if (secondColon != nullptr) {
                *secondColon = '\0';
                long parsedIndex = 0;
                char* objectiveValue = secondColon + 1;
                if (parseLongValue(value, parsedIndex) &&
                    parsedIndex >= 0 && parsedIndex < NUM_OBJECTIVES &&
                    !seenObjectives[parsedIndex] &&
                    (strcmp(objectiveValue, "YES") == 0 ||
                     strcmp(objectiveValue, "NO") == 0)) {
                    int objectiveIndex = static_cast<int>(parsedIndex);
                    objectives[objectiveIndex] = strcmp(objectiveValue, "YES") == 0;
                    seenObjectives[objectiveIndex] = true;
                } else {
                    invalidState = true;
                }
            } else {
                invalidState = true;
            }
        } else if (strcmp(key, "ROOM") == 0) {
            char* secondColon = strchr(value, ':');
            if (secondColon != nullptr) {
                *secondColon = '\0';
                char* thirdColon = strchr(secondColon + 1, ':');
                if (thirdColon != nullptr) {
                    *thirdColon = '\0';
                    long parsedFloor = 0;
                    long parsedRoom = 0;
                    long parsedCount = 0;
                    if (!parseLongValue(value, parsedFloor) ||
                        !parseLongValue(secondColon + 1, parsedRoom) ||
                        !parseLongValue(thirdColon + 1, parsedCount)) {
                        invalidState = true;
                        continue;
                    }
                    if (parsedFloor < 1 || parsedFloor > NUM_FLOORS ||
                        parsedRoom < 1 || parsedRoom > ROOMS_PER_FLOOR ||
                        parsedCount < 0 || parsedCount > MAX_ENTITIES_PER_ROOM) {
                        invalidState = true;
                        currentFloor = 0;
                        currentRoom = 0;
                        continue;
                    }
                    currentFloor = static_cast<int>(parsedFloor);
                    currentRoom = static_cast<int>(parsedRoom);
                    int floorIndex = currentFloor - 1;
                    int roomIndex = currentRoom - 1;
                    if (seenRooms[floorIndex][roomIndex]) {
                        invalidState = true;
                        continue;
                    }
                    int count = static_cast<int>(parsedCount);
                    entityCounts[floorIndex][roomIndex] = count;
                    expectedEntityCounts[floorIndex][roomIndex] = count;
                    seenRooms[floorIndex][roomIndex] = true;
                } else {
                    invalidState = true;
                }
            } else {
                invalidState = true;
            }
        } else if (strcmp(key, "ENTITY") == 0) {
            if (value[0] != '\0' &&
                currentFloor >= 1 && currentFloor <= NUM_FLOORS &&
                currentRoom >= 1 && currentRoom <= ROOMS_PER_FLOOR) {
                int floorIndex = currentFloor - 1;
                int roomIndex = currentRoom - 1;
                if (!seenRooms[floorIndex][roomIndex] ||
                    value[1] != '\0' ||
                    loadedEntityCounts[floorIndex][roomIndex] >=
                        expectedEntityCounts[floorIndex][roomIndex]) {
                    invalidState = true;
                } else {
                    roomEntities[floorIndex][roomIndex]
                                [loadedEntityCounts[floorIndex][roomIndex]] = value[0];
                    loadedEntityCounts[floorIndex][roomIndex]++;
                }
            } else {
                invalidState = true;
            }
        }
    }

    inputFile.close();
    if (!inputFile.eof()) {
        invalidState = true;
    }
    if (!seenPlayerFloor || !seenPlayerRoom || !seenEnergy || !seenTime ||
        !seenScore || !seenInventoryCount || !seenEmergencyTrips ||
        declaredInventoryCount != inventoryLines) {
        invalidState = true;
    }
    for (int index = 0; index < NUM_OBJECTIVES; index++) {
        if (!seenObjectives[index]) {
            invalidState = true;
        }
    }
    for (int floorIndex = 0; floorIndex < NUM_FLOORS; floorIndex++) {
        for (int roomIndex = 0; roomIndex < ROOMS_PER_FLOOR; roomIndex++) {
            if (!seenRooms[floorIndex][roomIndex] ||
                expectedEntityCounts[floorIndex][roomIndex] !=
                    loadedEntityCounts[floorIndex][roomIndex]) {
                invalidState = true;
            }
        }
    }
    if (!invalidState && objectives[OBJ_FUSE_INSTALLED]) {
        emergencyTripsLeft = 0;
    }
    return !invalidState;
}

bool writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory) {
    if (filename == nullptr) {
        return false;
    }

    ofstream outputFile(filename);
    if (!outputFile.is_open()) {
        return false;
    }

    const char* gameStatus = "MISSION_ENDED";
    if (victory) {
        gameStatus = "MISSION_WON";
    } else if (objectives[OBJ_MISSION_FAILED]) {
        gameStatus = "MISSION_FAILED";
    }

    outputFile << "GAME_STATUS:" << gameStatus << "\n";
    outputFile << "SCORE:" << score << "\n";
    outputFile << "REMAINING_ENERGY:" << remainingEnergy << "\n";
    outputFile << "REMAINING_TIME:" << remainingTime << "\n";
    for (int index = 0; index < NUM_OBJECTIVES; index++) {
        outputFile << "OBJECTIVE:" << index << ":"
                   << (objectives[index] ? "YES" : "NO") << "\n";
    }
    outputFile.close();
    return outputFile.good();
}
