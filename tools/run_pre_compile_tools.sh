#!/bin/sh
BOLD_GREEN=$'\033[1;32m'
CLEAR=$'\033[0m'
width=0

if [ "$#" -ne 1 ]; then
    echo "Running pre-compile-tools"
fi

for req in "$@"; do
    [ ${#req} -gt $width ] && width=${#req}
done
for req in "$@"; do
    pad=""
    while [ $((${#req} + ${#pad})) -lt $width ]; do
        pad="$pad."
    done
    if python3 -m "tools.pre_compile.$req"; then
        echo "    > ${req}:..${pad}${BOLD_GREEN}pass${CLEAR}"
    else
        echo "$out\n"
    fi
done

if [ "$#" -ne 1 ]; then
    echo
fi