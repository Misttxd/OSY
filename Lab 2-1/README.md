# File Hashing over TCP

A client-server exercise intended to calculate SHA1 hashes and identify file types remotely. It builds on a socket server that launches external programs through child processes and pipes.

## Goal

- The client sends one or more files, including binary data
- The server receives each complete file and stores it temporarily
- `sha1sum` calculates its hash and `file` identifies its likely format
- The server returns both results and the client prints them for each file

## Contents

- `server.cpp`: TCP listener, child processes and calls to `sha1sum` and `file`
- `client.cpp`: terminal client using `poll` for keyboard and socket input

## Current State

This version is an unfinished adaptation of the earlier server. The client sends typed text rather than uploading files from command-line arguments. The server interprets received text as a local path after a `q` line and reads only one fixed-size buffer for hashing. Complete binary transfer and the file-type response are not implemented correctly yet.

## Usage

On Linux, build the sources separately:

```sh
g++ server.cpp -o server
g++ client.cpp -o client
./server
```

In another terminal, `./client 127.0.0.1 5563` connects to the server's hardcoded port. The server requires `sha1sum` and `file` in its environment. This interface is for inspecting the current prototype, not a finished file-upload workflow.
