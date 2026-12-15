# OSYChat with Message History

A TCP chat exercise that separates live message delivery from history management using processes and two POSIX message queues.

## Goal

- Client processes send chat messages and history requests to the parent through a CHAT queue
- The parent broadcasts chat messages and forwards storage requests to a HISTORY queue
- A dedicated history process keeps the last five messages, including sender nicknames, in its own memory
- `/history` requests those stored messages; the reply returns through CHAT and is sent only to the requesting client
- All queue messages use the same priority, with message type and client identifier stored in the payload
- History requests from multiple clients and client disconnections must be handled without mixing up recipients
- Shutdown should terminate children and close and remove both queues

## Contents

- `server.cpp`: socket handling, client processes, message types, queues and history-process prototype
- `client.cpp`: terminal chat client using `poll`

## Usage

On Linux with POSIX message queues available:

```sh
g++ server.cpp -o server -lrt
g++ client.cpp -o client
./server
```

Run `./client` in another terminal and enter a nickname when prompted. The client connects to `127.0.0.1:5568`. Type chat messages normally or `/history` to request recent messages.

## Current State

The two queues and history process are present, but history storage and reply routing are incomplete. The code still mixes parent-side history with an unfinished shared-memory attempt, and queue cleanup does not match the created queue names. The intended separate-process history behavior above is not fully working yet.
