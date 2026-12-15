# Asynchronous Chat with Pause and Resume

A TCP chat server using POSIX asynchronous reads. Completed reads trigger `SIGEV_THREAD` callbacks, which pass results through a pipe to a separate message-distribution thread.

## Features and Goal

- Accept multiple clients and broadcast their messages
- Track clients by socket file descriptor and whether reading is active or paused
- `list`: show connected descriptors and their reading states
- `pause <fd>`: stop starting further reads for a selected client
- `resume <fd>`: resume reading, including data buffered while paused
- `quit`: stop the server

These commands are intended for the server console. An already pending read may finish after a pause, but no new read should start until resumed. Paused clients should still receive broadcasts. State changes must be synchronized, repeated commands should be safe, and resuming must not submit a second operation on an already active request.

## Contents

- `aio_chat_THREAD.cpp`: listener, AIO request table, callbacks, notification pipe, message thread and console-command handling

## Usage

```sh
g++ aio_chat_THREAD.cpp -o aio_chat -pthread -lrt
./aio_chat
```

The server listens on `127.0.0.1:5568`. A terminal TCP client such as `nc 127.0.0.1 5568` can be used to connect; there is no separate client source in this folder.

## Current State

The command handlers are present, but request-state checks and mutex handling are incomplete. In particular, resume can submit a read without checking for an existing operation. Treat pause/resume as a work-in-progress implementation of the behavior described above.
