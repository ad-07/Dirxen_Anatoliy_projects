#!/bin/bash

PROG=./cw
TEST_FILES=("tests/test1.txt" "tests/test2.txt" "tests/test3.txt" "tests/test4.txt")

for test_file in "${TEST_FILES[@]}"; do
    echo "========================================"
    echo "Тестируем с файлом: $test_file"
    echo "========================================"

    for cmd in 0 1 2 3 4; do
        echo $cmd
        { echo $cmd; cat $test_file; } | $PROG
        echo "----------------------------------------"
    done
done

echo 5
echo 5 | $PROG
