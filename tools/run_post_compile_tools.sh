#!/bin/sh
BOLD_GREEN=$'\033[1;32m'
BOLD_RED=$'\033[1;31m'
BOLD_BLUE=$'\033[1;34m'
ERASE_LINE=$'\r\033[K'
CLEAR=$'\033[0m'
TOOLS_DIR="tools/post_compile"
BUILD_DIR="$1"
COMPILE_TARGET="$2"
shift 2
width=0
status=0

before=$(git ls-files -z --cached --others --exclude-standard -- '*.h' '*.hpp' '*.tpp' '*.t' '*.cc' '*.cpp' \
    | xargs -0 -r md5sum 2>/dev/null)

echo
echo "Running post-compile-tools"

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
    if [ ! -f "$TOOLS_DIR/$req.sh" ]; then
        echo "${erase}${prefix}${BOLD_RED}missing${CLEAR} (no $TOOLS_DIR/$req.sh)"
        status=1
        continue
    fi
    if out=$(sh "$TOOLS_DIR/$req.sh" 2>&1); then
        echo "${erase}${prefix}${BOLD_GREEN}pass${CLEAR}"
    else
        echo "${erase}${prefix}${BOLD_RED}fail${CLEAR}"
        status=1
    fi
    [ -n "$out" ] && echo "$out"
done
echo

changed=$(echo "$before" | md5sum --check --quiet 2>/dev/null | sed -n 's/: FAILED$//p')
if [ -n "$changed" ]; then
    echo "Post-compile tools changed files, recompiling:"
    echo "$changed" | sed 's/^/    > /'
    echo
    cmake --build "$BUILD_DIR" --target "$COMPILE_TARGET" || status=1
fi

exit $status
