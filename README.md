# Operating Systems (OSY)

This repository contains my C and C++ exercises from the Operating Systems course, grouped into system programming, network applications and embedded systems.

Each project has its own README with a short description, usage instructions and notes on unfinished parts. Original assignment screenshots (`zadani.png`) are kept locally and excluded from Git along with build output.

## System Programming and Processes

Linux exercises covering standard streams, file operations, static and shared libraries, child processes and pipes. These projects use POSIX APIs and are built separately with GCC/G++ or the supplied Makefile.

| Project | Description |
| --- | --- |
| [Head and Tail](./Head%20and%20Tail) | Print the first or last N input lines based on the executable name |
| [String Libraries](./String%20Libraries) | Transform letter case using static helpers and interchangeable shared libraries |
| [File Mirror](./File%20Mirror) | Follow file changes and keep a copy synchronized, optionally including permissions |
| [Name Search](./Name%20Search) | Process names and check search conditions across child processes connected by pipes |
| [Calculation Pipelines](./Calculation%20Pipelines) | Generate, filter, transform and sum even and odd numbers through separate pipelines |

## Networking and Synchronization

Linux client-server exercises using TCP sockets, threads, shared memory, semaphores, POSIX message queues and asynchronous I/O. Build and startup details, including ports and dependencies, are listed in each project's README.

| Project | Description |
| --- | --- |
| [TCP File Hashing](./TCP%20File%20Hashing) | A prototype for calculating file hashes and identifying file types through a TCP server |
| [Minesweeper](./Minesweeper) | A cooperative game with a shared board and a separate thread for each client |
| [OSYLights](./OSYLights) | A turn-based light-matrix game using shared memory and semaphores |
| [Chat History](./Chat%20History) | Chat messaging and recent-message history using processes and two message queues |
| [Async Chat](./Async%20Chat) | Asynchronous message reception with per-client pause and resume controls |

## Embedded Systems and FreeRTOS

Application sources for the course MCU kit, covering task scheduling, GPIO, software PWM, interrupts, button debouncing and semaphore synchronization. These projects require the supplied board workspace, SDK and FreeRTOS configuration.

| Project | Description |
| --- | --- |
| [FreeRTOS LEDs](./FreeRTOS%20LEDs) | LED snake animation, RGB brightness control and a fading railway signal |
| [Reaction Game](./Reaction%20Game) | A Go/No-Go reaction game with interrupt-based input, reaction timing and LED feedback |
