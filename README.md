# Operating Systems (OSY)

This repository contains my C and C++ exercises from the Operating Systems course. They cover Linux system programming, communication between processes, networking, synchronization and embedded applications with FreeRTOS.

## Overview of Exercises

| Exercise | Description | Folder |
| --- | --- | --- |
| Lab 1-1 | Head and tail selected by executable name | [Lab 1-1](./Lab%201-1) |
| Lab 1-2 | String transformations with static and shared libraries | [Lab 1-2](./Lab%201-2) |
| Lab 1-3 | Continuous file mirroring and permissions | [Lab 1-3](./Lab%201-3) |
| Lab 1–4 | Name processing and search through child processes and pipes | [Lab 1–4](./Lab%201%E2%80%934) |
| Lab 1-5 | Concurrent even/odd calculation pipelines | [Lab 1-5](./Lab%201-5) |
| Lab 2-1 | TCP file hashing and file-type detection | [Lab 2-1](./Lab%202-1) |
| Lab 2-2 | Cooperative Minesweeper with client threads | [Lab 2-2](./Lab%202-2) |
| Lab 2-3 | OSYLights with shared memory and turn semaphores | [Lab 2-3](./Lab%202-3) |
| Lab 2-4 | Chat history with processes and POSIX message queues | [Lab 2-4](./Lab%202-4) |
| Lab 2-5 | Asynchronous chat with per-client pause and resume | [Lab 2-5](./Lab%202-5) |
| Lab 3-1 | FreeRTOS LED animation, RGB control and PWM | [Lab 3-1](./Lab%203-1) |
| Lab 3-2 | Go/No-Go reaction game with interrupts and semaphores | [Lab 3-2](./Lab%203-2) |

## Main Topics

- **System programming:** standard streams, file descriptors, file metadata, permissions, static and shared libraries
- **Processes and IPC:** child processes, pipes, shared memory, semaphores and message queues
- **Networking and concurrency:** TCP sockets, threads, mutexes and asynchronous I/O
- **Embedded systems:** FreeRTOS tasks, GPIO interrupts, debouncing, software PWM and LED feedback

## Usage

Labs 1 and 2 target Linux and use POSIX APIs. They are separate exercises, with their own executables and startup instructions in each folder. GCC/G++, Make and the libraries or command-line tools listed in the individual READMEs are needed depending on the exercise.

Labs 3-1 and 3-2 contain application sources for the course MCU kit. They need the supplied board workspace, SDK and FreeRTOS configuration; they are not standalone desktop programs.

Some exercises are unfinished or differ from the original assignment. Their READMEs describe the goal and identify the main limitations of the current code.

Assignment descriptions are summarized in English in each lab's README. Original assignment screenshots (`zadani.png`) are kept locally and excluded from Git along with build output.
