# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`) and configuration (`initial-state.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Blueprint diagrams (`Project_Diagram.jpg`) and documentation.

## Build Instructions (g++ C++17)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```

## Commands

At startup, enter `N` to start a new game and choose a starting room, or `L` to resume `out/savegame.txt` without choosing a room.

- `move F R`: Move to a floor and room
- `inspect`: Inspect the current room
- `collect SYMBOL`: Collect an item from the current room
- `use SYMBOL`: Use an item in inventory
- `cabinet 427`: Enter the cabinet code
- `status`: Show location, resources, score, inventory, emergency trips, and objectives
- `map`: Show the building map
- `objectives`: Show the objective checklist
- `save`: Save to `out/savegame.txt`
- `load`: Load from `out/savegame.txt`
- `help`: Show the command list
- `quit`: End the game

## Input Test Files

Build the game first, then run these commands from the project folder:

```bash
./last_train < data/test-clues.txt
./last_train < data/test-invalid-actions.txt
./last_train < data/test-locked-door.txt
./last_train < data/test-save-load.txt
./last_train < data/test-load-game.txt
./last_train < data/test-cabinet.txt
./last_train < data/test-train-not-ready.txt
./last_train < data/test-train-victory.txt
```

- The save/load test needs to run before the startup-load test.
- The cabinet test needs to run before the train-not-ready test. The train-not-ready test checks that the train will not leave before the rescues are complete.
- The train-victory test starts a new game and plays through to the end. It collects the toolkit and energy pack to restore Energy, and the observation token to restore Time. Before leaving, it shows the objectives and saves the game.
- The victory test writes a completed sample report to `out/game_summary.txt`. Its save file is from just before departure, so the win can be replayed.

## Verify Deterministic File Outputs

Run the victory test twice and compare the files it creates:

```bash
./last_train < data/test-train-victory.txt
cp out/game_summary.txt summary1.txt
cp out/savegame.txt save1.txt

./last_train < data/test-train-victory.txt
diff summary1.txt out/game_summary.txt
diff save1.txt out/savegame.txt
```

No output from `diff` means the files match.
