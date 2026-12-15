# String Transformation with Libraries

A C program that reads lines from standard input and transforms letter case through a shared library. The exercise demonstrates static linking for common helpers and selecting a shared library at runtime without rebuilding the executable.

## Features

- Uppercase, lowercase and swapped-case variants of the same `transform_line` function
- A static `libcharutil.a` library shared by all three variants
- Manual ASCII letter checks and conversions, without the case-conversion functions from `ctype.h`
- Runtime selection through `LD_LIBRARY_PATH`
- A Makefile with AddressSanitizer enabled and a test for each variant

## Project Structure

- `strtransform.c` and `strtransform_lib.h`: input loop and transformation interface
- `libcharutil.c` and `libcharutil.h`: common character helpers
- `upper_lib/`, `lower_lib/`, `swap_lib/`: separate implementations of `libtransform.so`
- `Makefile`: builds the program and libraries
- `test.sh`: checks the three variants using the same input

## Usage

Run from this folder on Linux with GCC and Make installed:

```sh
make
printf 'Hello World\n' | LD_LIBRARY_PATH=upper_lib ./strtransform
printf 'Hello World\n' | LD_LIBRARY_PATH=lower_lib ./strtransform
printf 'Hello World\n' | LD_LIBRARY_PATH=swap_lib ./strtransform
sh test.sh
make clean
```

The Makefile also provides `make test`; it runs `./test.sh`, so the script needs executable permission (`chmod +x test.sh`). The `genstr` and `strcheck` tools mentioned in the original exercise are not included here.
