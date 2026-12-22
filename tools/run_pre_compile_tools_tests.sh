#!/bin/sh
BOLD_GREEN=$'\033[1;32m'
BOLD_RED=$'\033[1;31m'
CLEAR=$'\033[0m'
TESTS_DIR="tools/test/pre_compile"
width=0
status=0

if [ "$#" -ne 1 ]; then
    echo
    echo "Running pre-compile-tools test suite"
fi

for req in "$@"; do
    [ ${#req} -gt $width ] && width=${#req}
done
for req in "$@"; do
    pad=""
    while [ $((${#req} + ${#pad})) -lt $width ]; do
        pad="$pad."
    done
    if [ -f "$TESTS_DIR/test_$req.py" ]; then
        out=$(python3 -m "tools.test.pre_compile.test_$req" 2>&1)
    elif [ -f "$TESTS_DIR/test_$req.sh" ]; then
        out=$(sh "$TESTS_DIR/test_$req.sh" 2>&1)
    else
        echo "    > ${req} tests:..${pad}no tests"
        continue
    fi
    if [ $? -eq 0 ]; then
        echo "    > ${req} tests:..${pad}${BOLD_GREEN}pass${CLEAR}"
    else
        echo "    > ${req} tests:..${pad}${BOLD_RED}fail${CLEAR}"
        status=1
        echo "$out"
        echo
    fi
done

if [ "$#" -ne 1 ]; then
    echo
fi

exit $status
