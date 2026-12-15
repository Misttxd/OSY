# Continuous File Mirror

A C utility that creates a copy of a file and keeps following changes to the source. It uses POSIX file operations directly rather than running an external copying command.

## Features

- Checks that the source is a regular file and prints its size, inode and permissions
- Copies the initial contents using `open`, `read` and `write`, including partial writes
- Checks the source approximately once per second and copies newly appended data
- Rebuilds the copy when the source becomes smaller or is replaced with a different inode
- Optionally synchronizes permission bits with `-p`
- Stops when the source disappears

## Contents

- `filemirror.c`: file checks, copying, permission formatting and monitoring loop

## Usage

```sh
gcc filemirror.c -o filemirror
./filemirror -p source.txt backup.txt
```

The destination is created or overwritten. Leave the program running while changing the source; use Ctrl+C to stop it. Monitoring is based on size and inode changes, so an in-place edit that keeps the same size is not detected.
