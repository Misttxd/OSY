# Head and Tail

A C++ exercise that reads text from standard input and prints either its first or last N lines. Both modes use the same executable; its launch name selects the behavior.

## Features

- `head`: prints the first N lines
- `tail`: prints the last N lines
- Accepts a positive line count as a command-line argument
- Stores input lines dynamically and prints all available lines when there are fewer than N
- Reports invalid arguments or an unsupported program name to standard error

## Contents

- `lines.cpp`: input handling, argument checks and both output modes

## Usage

Build on Linux and create two symbolic links to the executable:

```sh
g++ lines.cpp -o lines
ln -s lines head
ln -s lines tail
./head 3 < input.txt
./tail 3 < input.txt
```

Use the `./head` and `./tail` forms shown above: the current implementation expects that launch-name format. The tail mode also prints an extra `tail` label before the selected lines.
