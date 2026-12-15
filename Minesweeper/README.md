# Cooperative Minesweeper

A TCP game where several players work on the same 8 × 8 Minesweeper board containing 10 randomly placed mines. The group wins by uncovering every safe cell and loses when someone uncovers a mine.

## Features and Goal

- The server generates the board and calculates the number of mines in adjacent cells
- Each connected client is handled by a separate thread
- Players identify themselves with `HELLO <nick>` and open cells with commands such as `OPEN C4`
- `BOARD` requests the current board without changing it
- Valid moves should update every connected player; a mutex should protect the shared game state
- The client handles keyboard input and server responses separately, allowing board updates to arrive while the player is typing

The intended protocol uses newline-terminated messages, board output between `BOARD` and `END`, and status messages such as `OK`, `INVALID`, `BOOM` and `WIN`.

## Contents

- `server.cpp`: board generation, display, client threads and move handling
- `client.cpp`: nickname entry, keyboard input and a background receiving thread

## Usage

```sh
g++ server.cpp -o server -pthread
g++ client.cpp -o client -pthread
./server
```

Run `./client` in another terminal for each player. Clients connect to `127.0.0.1:5558`; use a UTF-8 terminal that can display the board symbols.

## Current State

Board generation and basic communication are present, but this is a partial implementation. Coordinate handling, win/loss detection, protocol responses and synchronization of shared state still need work. The current behavior does not fully implement the rules and protocol above.
