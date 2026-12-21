# Battleship

A terminal-based Battleship game in C, originally submitted for the first-semester Introduction to Computer and Programming course at Amirkabir University of Technology. This edition uses the original single-file submission as its starting point. The game keeps its original 10 × 10 board, fleet, and scoring rules, with English menus and prompts.

![Terminal game showing the opponent's board after DemoPlayer sinks a ship.](docs/terminal-demo.png)

## Problem

Implement a playable Battleship match for two local players or a player and a bot. Each side places its fleet on a private 10 × 10 board, takes shots using zero-based coordinates, and wins by sinking all opposing ships. The coursework also tracks profiles, scores and unfinished matches.

| Ship length | Ships per player | Points when sunk |
| ---: | ---: | ---: |
| 1 | 4 | 25 |
| 2 | 3 | 12 |
| 3 | 2 | 8 |
| 5 | 1 | 5 |

## Solution

- **Board and fleet.** Each player has two views of the same board and a linked list of ships. One board layer records the fleet and reserved water. The second records what an opponent learns from shooting. The linked-list nodes store the exact coordinates to check when deciding if a ship sank.
- **Placement.** Manual placement checks endpoints, axis alignment, length and available cells. Each successful placement reserves the surrounding eight-neighbor cells. Automatic placement uses the same check, retries complete layouts, and falls back to the bundled fleet layout if it exhausts those attempts.
- **Turns.** Validate an untried target, reveal the corresponding symbol in the opponent view, and advance the turn only on a miss. When every cell of a ship is hit, mark the cells as sunk, reveal its surrounding water, and remove that ship from the active fleet.
- **Persistence.** Saving records the boards and turn as well as the positions of the remaining ships in local binary files. Loading rebuilds the fleets before returning to the appropriate game mode.

```mermaid
flowchart LR
    target["Read row and column"] --> valid{"Untried cell?"}
    valid -->|No| target
    valid -->|Yes| hit{"Ship cell?"}
    hit -->|Yes| sink["Update ship and check for a win"]
    hit -->|No| pass["Pass the turn"]
    sink -->|Fleet remains| target
    pass --> target
```

[Main implementation](main.c)

## Build and run

Install CMake 3.16 or later, a C99 compiler, and Ninja. The commands below were tested on Windows with MinGW-w64 GCC and Ninja.

```powershell
cmake -S . -B build -G Ninja
cmake --build build
.\build\battleship.exe
```

On macOS or Linux, use the same build commands and run `./build/battleship`.

## Play

- Choose **Play with a Friend** for local two-player play or **Play with bot** for a single-player match.
- Create a profile or select one you have already created. Choose **Auto** for automatic placement or **Manual** to enter ship coordinates. Rows and columns run from **0** to **9**. Enter each menu selection or coordinate on its own line.
- A hit keeps your turn. A miss passes it to your opponent. On the opponent's board, `S` is a hit, `C` is part of a sunk ship, `x` is a miss, `W` marks water beside a sunk ship or a shot into marked water, and `-` is an untried cell.
- Enter **-1** for a row or column during your turn to save and return to the menu. Use **Load game** or **Load last game** to resume. **Score Board** shows accumulated scores and finished matches. **Settings** displays the original placeholder menu.

The game creates its profile and save files in the directory from which you launch it. Use the same directory to resume later. The original save format stores native C records, so keep saved games with the same compiler and architecture. The original bot layout is encoded in the source so a fresh checkout starts without seed files.

## Verified save and resume example

On a fresh profile, open the bot game and choose automatic placement. Shoot at row `0`, column `0` to sink a one-cell ship on the bundled bot board. Enter `-1` to save, then choose **Load last game**. The restored view shows `C` at the same coordinate and `W` in adjacent cells. The capture comes from a fresh CMake build of this checkout.

![The restored Battleship view after loading a saved bot match](docs/save-resume.png)

### Follow a two-cell ship through both hits

The bundled bot board also has a two-cell ship at row 5, columns 0 and 1. From a fresh match with the same bot, enter `5` then `0` to reveal the first cell as `S` and retain the turn. Enter `5` then `1` to change both cells to `C`, mark nearby unrevealed water and earn 12 points. The first hit alone awards no points. If a full match ends in a loss, the game halves the losing player's match points before updating the profile.

## Coursework history

The main branch follows the original 2021 coursework commits, with their messages translated into English. Their file snapshots, dates, and order are preserved. The original commit messages are available on [the historical branch](https://github.com/erfanm5152/battleship/tree/master). The later commits complete automatic placement, make a fresh checkout playable, and improve input and save handling.

## License

The original C implementation and its project documentation are licensed under the [MIT License](LICENSE).
