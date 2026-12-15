# OSYLights

A cooperative TCP game about switching off a matrix of lights. Players take turns selecting a cell; a move toggles its whole row and column, counting the intersection only once.

## Goal

- Accept a board size such as `5x5` or `8x6` and generate a random initial configuration
- Keep the board, game status, move count and last player's PID in shared memory
- Use a separate process per client and semaphores to pass turns between connected players
- Keep the same player's turn after invalid input
- Win when all lights are off, or lose after twice as many moves as board cells
- Notify all players of the result, including those waiting for their turn
- Have each client save received data to its own `<PID>.log`

## Contents

- `server2.cpp`: shared game state, player slots, semaphores and row/column toggling
- `client.cpp`: terminal client with a receiving thread

## Usage

Build on Linux:

```sh
g++ server2.cpp -o server2 -pthread
g++ client.cpp -o client -pthread
./server2 3 5x5
```

Run `./client` in separate terminals. The server listens on port `5574`, and the client connects to localhost. The first server argument is player capacity (3–10); the second is the requested board size. Moves use a form such as `C-3`.

## Current State

This version retains a fixed 9 × 9 board, starts with all cells off and parses the requested size without applying it. It also uses a fixed 50-move limit and writes a server-side `log.txt` rather than per-client logs. Board iteration, coordinate validation and end-game handling are unfinished, so the current prototype does not reliably implement the full game.
