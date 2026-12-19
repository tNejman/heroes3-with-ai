#!/bin/sh
BOLD_GREEN=$'\033[1;32m'
CLEAR=$'\033[0m'
width=0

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
    if out=$(python3 -m "tools.test.pre_compile.test_$req" 2>&1); then
        echo "    > ${req} tests:..${pad}${BOLD_GREEN}pass${CLEAR}"
    else
        echo "$out\n"
    fi
done

if [ "$#" -ne 1 ]; then
    echo
fi