#include "level.h"
#include "util.h"
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>

using namespace std;

static bool parseIntValue(const char* text, int& result) {
    if (text == nullptr || text[0] == '\0') {
        return false;
    }

    char* end = nullptr;
    errno = 0;
    long parsed = strtol(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0') {
        return false;
    }
    if (parsed < numeric_limits<int>::min() || parsed > numeric_limits<int>::max()) {
        return false;
    }

    result = static_cast<int>(parsed);
    return true;
}

static void clearRoomEntities(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                              int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    for (int floorIndex = 0; floorIndex < NUM_FLOORS; floorIndex++) {
        for (int roomIndex = 0; roomIndex < ROOMS_PER_FLOOR; roomIndex++) {
            entityCounts[floorIndex][roomIndex] = 0;
            for (int entityIndex = 0; entityIndex < MAX_ENTITIES_PER_ROOM; entityIndex++) {
                roomEntities[floorIndex][roomIndex][entityIndex] = ENT_NONE;
            }
        }
    }
}

static bool addEntity(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                      int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],
                      int floorNumber, int roomNumber, char entitySymbol) {
    int floorIndex = floorNumber - 1;
    int roomIndex = roomNumber - 1;

    if (floorIndex < 0 || floorIndex >= NUM_FLOORS ||
        roomIndex < 0 || roomIndex >= ROOMS_PER_FLOOR) {
        return false;
    }
    if (entityCounts[floorIndex][roomIndex] >= MAX_ENTITIES_PER_ROOM) {
        return false;
    }

    roomEntities[floorIndex][roomIndex][entityCounts[floorIndex][roomIndex]] = entitySymbol;
    entityCounts[floorIndex][roomIndex]++;
    return true;
}

bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (filename == nullptr) {
        return false;
    }

    ifstream inputFile(filename);
    if (!inputFile.is_open()) {
        return false;
    }

    clearRoomEntities(roomEntities, entityCounts);
    for (int floorIndex = 0; floorIndex < NUM_FLOORS; floorIndex++) {
        for (int connectionIndex = 0; connectionIndex < ROOMS_PER_FLOOR - 1; connectionIndex++) {
            horizontalConn[floorIndex][connectionIndex] = CONN_SOLID_WALL;
        }
    }

    char lines[MAX_LINE_LEN][MAX_LINE_LEN];
    int lineCount = 0;
    char line[MAX_LINE_LEN];
    while (inputFile.getline(line, MAX_LINE_LEN) && lineCount < MAX_LINE_LEN) {
        strcpy(lines[lineCount], line);
        lineCount++;
    }
    inputFile.close();

    if (lineCount == 0) {
        return false;
    }

    bool allFloorsFound = true;
    for (int floor = 1; floor <= NUM_FLOORS; floor++) {
        bool foundHeader = false;

        for (int lineIndex = 0; lineIndex < lineCount; lineIndex++) {
            char firstRoom[16];
            char secondRoom[16];
            sprintf(firstRoom, "F%d-R1", floor);
            if (strstr(lines[lineIndex], firstRoom) == nullptr) {
                continue;
            }

            foundHeader = true;
            for (int leftRoom = 1; leftRoom < ROOMS_PER_FLOOR; leftRoom++) {
                sprintf(firstRoom, "F%d-R%d", floor, leftRoom);
                sprintf(secondRoom, "F%d-R%d", floor, leftRoom + 1);

                char* firstPosition = strstr(lines[lineIndex], firstRoom);
                char* secondPosition = strstr(lines[lineIndex], secondRoom);
                char connection = CONN_SOLID_WALL;
                if (firstPosition != nullptr && secondPosition != nullptr &&
                    firstPosition < secondPosition) {
                    char* scan = firstPosition + strlen(firstRoom);
                    while (scan < secondPosition) {
                        if (*scan == CONN_LOCKED_DOOR &&
                            scan + 1 < secondPosition && scan[1] == '1') {
                            // L1 labels the lift, not a locked horizontal door.
                            connection = CONN_DOOR;
                            break;
                        }
                        if (*scan == CONN_DOOR ||
                            *scan == CONN_WINDOW ||
                            *scan == CONN_LOCKED_DOOR ||
                            *scan == CONN_SOLID_WALL) {
                            connection = *scan;
                            break;
                        }
                        scan++;
                    }
                }
                horizontalConn[floor - 1][leftRoom - 1] = connection;
            }

            char* entityLine = nullptr;
            if (lineIndex + 1 < lineCount) {
                entityLine = lines[lineIndex + 1];
            }
            if (entityLine != nullptr) {
                for (int room = 1; room <= ROOMS_PER_FLOOR; room++) {
                    char roomLabel[16];
                    sprintf(roomLabel, "F%d-R%d", floor, room);
                    char* roomPosition = strstr(lines[lineIndex], roomLabel);
                    if (roomPosition == nullptr) {
                        return false;
                    }

                    char* roomBoundary = nullptr;
                    char* nextBoundary = nullptr;
                    int roomColumn = static_cast<int>(roomPosition - lines[lineIndex]);
                    for (int column = 0; entityLine[column] != '\0'; column++) {
                        if (entityLine[column] != '|') {
                            continue;
                        }
                        if (column < roomColumn) {
                            roomBoundary = &entityLine[column];
                        } else if (column > roomColumn) {
                            nextBoundary = &entityLine[column];
                            break;
                        }
                    }
                    if (roomBoundary == nullptr || nextBoundary == nullptr) {
                        return false;
                    }

                    char* start = roomBoundary + 1;
                    char entitySymbols[] = {
                        ENT_MASTER_KEY, ENT_ENERGY_PACK, ENT_EMERGENCY_TOOLKIT,
                        ENT_CLUE_4, ENT_FUSE, ENT_CAT, ENT_CONTROL_PANEL,
                        ENT_LIFT_PASS, ENT_PASSENGER, ENT_MEDICAL_KIT,
                        ENT_EMERGENCY_CARD, ENT_CLUE_2, ENT_CLUE_7,
                        ENT_CABINET_TRAIN_KEY, ENT_CAT_CARRIER,
                        ENT_OBSERVATION_TOKEN
                    };
                    for (int symbolIndex = 0;
                         symbolIndex < static_cast<int>(sizeof(entitySymbols));
                         symbolIndex++) {
                        char* scan = start;
                        while (scan < nextBoundary) {
                            if (*scan == entitySymbols[symbolIndex]) {
                                addEntity(roomEntities, entityCounts,
                                          floor, room, entitySymbols[symbolIndex]);
                                break;
                            }
                            scan++;
                        }
                    }
                }
            }
            break;
        }

        if (!foundHeader) {
            allFloorsFound = false;
        }
    }

    return allFloorsFound;
}

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    if (filename == nullptr) {
        return false;
    }

    ifstream inputFile(filename);
    if (!inputFile.is_open()) {
        return false;
    }

    playerFloor = 1;
    playerRoom = 1;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    for (int index = 0; index < MAX_INVENTORY_CAPACITY; index++) {
        inventory[index] = ENT_NONE;
    }
    for (int index = 0; index < NUM_OBJECTIVES; index++) {
        objectives[index] = false;
    }

    char line[MAX_LINE_LEN];
    bool parsingSucceeded = true;
    while (inputFile.getline(line, MAX_LINE_LEN)) {
        trimWhitespace(line);
        if (line[0] == '\0') {
            continue;
        }

        char* colon = strchr(line, ':');
        if (colon == nullptr) {
            continue;
        }

        *colon = '\0';
        char* key = line;
        char* value = colon + 1;
        trimWhitespace(key);
        trimWhitespace(value);

        if (stringEquals(key, "INITIAL_ENERGY")) {
            int parsedValue = 0;
            if (!parseIntValue(value, parsedValue)) {
                parsingSucceeded = false;
            } else {
                energy = clampInt(parsedValue, 0, MAX_ENERGY);
            }
        } else if (stringEquals(key, "INITIAL_TIME")) {
            int parsedValue = 0;
            if (!parseIntValue(value, parsedValue)) {
                parsingSucceeded = false;
            } else {
                time = clampInt(parsedValue, 0, MAX_TIME);
            }
        } else if (stringEquals(key, "INITIAL_SCORE")) {
            int parsedValue = 0;
            if (!parseIntValue(value, parsedValue)) {
                parsingSucceeded = false;
            } else {
                score = clampInt(parsedValue, 0, 999999);
            }
        } else if (stringEquals(key, "PLAYER_FLOOR")) {
            int parsedValue = 0;
            if (!parseIntValue(value, parsedValue)) {
                parsingSucceeded = false;
            } else {
                playerFloor = parsedValue;
            }
        } else if (stringEquals(key, "PLAYER_ROOM")) {
            int parsedValue = 0;
            if (!parseIntValue(value, parsedValue)) {
                parsingSucceeded = false;
            } else {
                playerRoom = parsedValue;
            }
        } else if (stringEquals(key, "PASSENGER_RESCUED") ||
                   stringEquals(key, "CAT_RESCUED")) {
            bool rescued = stringEquals(value, "YES");
            if (stringEquals(key, "PASSENGER_RESCUED")) {
                objectives[OBJ_PASSENGER_RESCUED] = rescued;
            } else {
                objectives[OBJ_CAT_SECURED] = rescued;
            }
        } else if (stringEquals(key, "CABINET_UNLOCKED")) {
            objectives[OBJ_CABINET_UNLOCKED] = stringEquals(value, "YES");
        } else if (stringEquals(key, "TRAIN_KEY_COLLECTED")) {
            objectives[OBJ_TRAIN_KEY] = stringEquals(value, "YES");
        } else if (stringEquals(key, "FUSE_INSTALLED")) {
            objectives[OBJ_FUSE_INSTALLED] = stringEquals(value, "YES");
        } else if (stringEquals(key, "LIFT_PASS_COLLECTED")) {
            objectives[OBJ_LIFT_PASS] = stringEquals(value, "YES");
        } else if (stringEquals(key, "TRAIN_PREPARED")) {
            objectives[OBJ_TRAIN_PREPARED] = stringEquals(value, "YES");
        }
    }

    inputFile.close();
    return parsingSucceeded;
}

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (startFloor < 1 || startFloor > NUM_FLOORS ||
        startRoom < 1 || startRoom > ROOMS_PER_FLOOR) {
        return false;
    }

    int floorIndex = startFloor - 1;

    if (startRoom == 1) {
        return true;
    }
    if (startRoom == ROOMS_PER_FLOOR) {
        return true;
    }
    if (startRoom >= 2) {
        char leftConnection = horizontalConn[floorIndex][startRoom - 2];
        if (leftConnection != CONN_NONE && leftConnection != CONN_SOLID_WALL) {
            return true;
        }
    }
    if (startRoom <= ROOMS_PER_FLOOR - 1) {
        char rightConnection = horizontalConn[floorIndex][startRoom - 1];
        if (rightConnection != CONN_NONE && rightConnection != CONN_SOLID_WALL) {
            return true;
        }
    }

    return false;
}

const char* getEntityName(char entitySymbol) {
    if (entitySymbol == ENT_MASTER_KEY) return "Master Key";
    if (entitySymbol == ENT_ENERGY_PACK) return "Energy Pack";
    if (entitySymbol == ENT_EMERGENCY_TOOLKIT) return "Emergency Toolkit";
    if (entitySymbol == ENT_CLUE_4) return "Clue Digit 4";
    if (entitySymbol == ENT_FUSE) return "Fuse";
    if (entitySymbol == ENT_CAT) return "Cat";
    if (entitySymbol == ENT_CONTROL_PANEL) return "Control Panel";
    if (entitySymbol == ENT_LIFT_PASS) return "Lift Pass";
    if (entitySymbol == ENT_PASSENGER) return "Passenger";
    if (entitySymbol == ENT_MEDICAL_KIT) return "Medical Kit";
    if (entitySymbol == ENT_EMERGENCY_CARD) return "Emergency Access Card";
    if (entitySymbol == ENT_CLUE_2) return "Clue Digit 2";
    if (entitySymbol == ENT_CLUE_7) return "Clue Digit 7";
    if (entitySymbol == ENT_CABINET_TRAIN_KEY) return "Cabinet / Train Key";
    if (entitySymbol == ENT_CAT_CARRIER) return "Cat Carrier";
    if (entitySymbol == ENT_OBSERVATION_TOKEN) return "Observation Token";
    return "Unknown Entity";
}
