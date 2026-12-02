# Tic-Tac-Toe (C++)

A terminal Tic-Tac-Toe game in C++20 with a Minimax AI, undo/redo, scoring, and replay.

## Features

- Player vs Player, Player vs AI, or AI vs AI
- Four AI difficulties: Easy, Medium, Hard, Impossible (unbeatable)
- Minimax with alpha-beta pruning
- Undo/redo moves and replay finished games
- Scoreboard tracked across games
- Colored terminal board

## Build & Run

Requires a C++20 compiler (e.g. `g++`).

```bash
make        # builds ./tictactoe
make run    # builds and runs
make clean  # removes the binary
```

Or compile manually:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic tictactoe.cpp -o tictactoe
./tictactoe
```

## Controls

- `1`–`9` — place your mark in that cell (numbered left-to-right, top-to-bottom)
- `u` — undo
- `r` — redo
- `h` — help
- `q` — quit

## Files

| File | Purpose |
| --- | --- |
| `tictactoe.cpp` | Full game source, heavily commented |
| `Makefile` | Build/run/clean targets |
