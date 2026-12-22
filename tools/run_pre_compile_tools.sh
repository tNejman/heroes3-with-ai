#!/bin/sh
BOLD_GREEN=$'\033[1;32m'
BOLD_RED=$'\033[1;31m'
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
    if [ -f "$TOOLS_DIR/$req.py" ]; then
        out=$(python3 -m "tools.pre_compile.$req" 2>&1)
    elif [ -f "$TOOLS_DIR/$req.sh" ]; then
        out=$(sh "$TOOLS_DIR/$req.sh" 2>&1)
    else
        echo "    > ${req}:..${pad}${BOLD_RED}missing${CLEAR} (no $TOOLS_DIR/$req.py or .sh)"
        status=1
        continue
    fi
    if [ $? -eq 0 ]; then
        echo "    > ${req}:..${pad}${BOLD_GREEN}pass${CLEAR}"
    else
        echo "    > ${req}:..${pad}${BOLD_RED}fail${CLEAR}"
        status=1
        echo "$out"
        echo
    fi
done

if [ "$#" -ne 1 ]; then
    echo
fi

exit $status
