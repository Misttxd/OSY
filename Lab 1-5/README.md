# Comparing Calculation Pipelines

A process-and-pipe exercise built around small programs that generate, filter, transform and sum numbers. The goal is to run two independent pipelines concurrently: one for even numbers and one for odd numbers.

## Goal

Each pipeline processes numbers from 1 to N using the same transformation: `square`, `sqrt` or `neg`. Their final sums are returned to the parent through pipes. The parent prints the even sum, odd sum, combined total and signed difference (`even - odd`). Processes are connected using `pipe`, `fork`, `dup2` and `execvp`, with unused descriptors closed and children collected after processing.

## Project Structure

- `gen.cpp`: generates numbers from 1 to N
- `filter.cpp`: keeps even or odd numbers
- `transform.cpp`: squares, takes square roots or negates numbers
- `sum.cpp`: adds the values from standard input
- `calcpipeEVEN.cpp` and `calcpipeODD.cpp`: assemble the processing branches
- `calcpipe_compare.cpp`: starts the calculation and reads its results

## Usage

Build the separate executables in this folder on Linux:

```sh
for name in gen filter transform sum calcpipeEVEN calcpipeODD calcpipe_compare; do
    g++ "$name.cpp" -o "$name"
done
```

The helper programs can also be connected directly:

```sh
./gen 10 | ./filter even | ./transform square | ./sum
```

The intended combined command is `./calcpipe_compare 10 square`.

## Current State

The combined implementation is incomplete. It assumes valid arguments, reads results as integers despite the floating-point transformations, and prints an absolute difference. Its descriptor handling and process completion also need work before it can reliably provide the concurrent comparison described above.
