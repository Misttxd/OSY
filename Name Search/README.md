# Name Search with Processes and Pipes

An exercise in splitting name processing across three child processes connected by pipes. The intended extension is a search that checks a starting letter, a minimum name length and the presence of another character, ignoring letter case.

## Goal

The parent sends one name at a time through the chain and waits for its result. Each child adds one condition result, and a fourth pipe returns the completed record to the parent. The parent prints the processed names, marks those that satisfy all three conditions and reports totals.

The processing stages also normalize letter case, add a sequence number, calculate the name length and capitalize the first letter of each word. Unused pipe ends must be closed so EOF can propagate and all children can finish.

## Contents

- `namecheck.cpp`: the current three-process implementation and a record structure for the planned extension

## Current State

This is an unfinished version, marked as not working in the source. It reads a hardcoded `jmena.txt` file, adds numbering and lengths, and prints output from the third child. It does not yet accept the search arguments, evaluate the conditions or return results to the parent through a fourth pipe.

## Usage

To try the existing version on Linux, supply your own `jmena.txt` with one name per line:

```sh
g++ namecheck.cpp -o namecheck
./namecheck
```

The intended assignment interface was `./namecheck names.txt 5 K e`; that interface is not implemented in this version.
