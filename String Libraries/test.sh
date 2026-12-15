#!/bin/sh

INPUT='Hello World
AbC xYz'

test_variant()
{
    name=$1
    directory=$2
    expected=$3

    actual=$(printf '%s\n' "$INPUT" | LD_LIBRARY_PATH="$directory" ./strtransform)

    if [ "$actual" = "$expected" ]; then
        printf '%s: PASS\n' "$name"
        return 0
    fi

    printf '%s: FAIL\n' "$name"
    return 1
}

result=0

test_variant upper upper_lib 'HELLO WORLD
ABC XYZ' || result=1

test_variant lower lower_lib 'hello world
abc xyz' || result=1

test_variant swap swap_lib 'hELLO wORLD
aBc XyZ' || result=1

exit "$result"
