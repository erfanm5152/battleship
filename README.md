# Battleship

A terminal-based Battleship game in C, originally submitted for the first-semester Introduction to Computer and Programming course at Amirkabir University of Technology. This edition uses the original single-file submission as its starting point. The game keeps its original 10 × 10 board, fleet, and scoring rules, with English menus and prompts.

![Terminal game showing the opponent's board after DemoPlayer sinks a ship.](docs/terminal-demo.png)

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

## Coursework history

The main branch follows the original 2021 coursework commits, with their messages translated into English. Their file snapshots, dates, and order are preserved. The original commit messages are available on [the historical branch](https://github.com/erfanm5152/battleship/tree/master). The later commits complete automatic placement, make a fresh checkout playable, and improve input and save handling.
