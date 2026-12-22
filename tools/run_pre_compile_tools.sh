#!/bin/sh
BOLD_GREEN=$'\033[1;32m'
BOLD_RED=$'\033[1;31m'
BOLD_BLUE=$'\033[1;34m'
ERASE_LINE=$'\r\033[K'
CLEAR=$'\033[0m'
TOOLS_DIR="tools/pre_compile"
width=0
status=0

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
    prefix="    > ${req}:..${pad}"
    erase=""
    if [ -t 1 ]; then
        echo -n "${prefix}${BOLD_BLUE}running${CLEAR}"
        erase="$ERASE_LINE"
    fi
    if [ -f "$TOOLS_DIR/$req.py" ]; then
        out=$(python3 -m "tools.pre_compile.$req" 2>&1)
    elif [ -f "$TOOLS_DIR/$req.sh" ]; then
        out=$(sh "$TOOLS_DIR/$req.sh" 2>&1)
    else
        echo "${erase}${prefix}${BOLD_RED}missing${CLEAR} (no $TOOLS_DIR/$req.py or .sh)"
        status=1
        continue
    fi
    if [ $? -eq 0 ]; then
        echo "${erase}${prefix}${BOLD_GREEN}pass${CLEAR}"
    else
        echo "${erase}${prefix}${BOLD_RED}fail${CLEAR}"
        status=1
    fi
    [ -n "$out" ] && echo "$out"
done

if [ "$#" -ne 1 ]; then
    echo
fi

exit $status
