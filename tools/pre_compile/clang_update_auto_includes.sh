#!/bin/sh

INCLUDE_CLEANER="$HOME/.local/opt/clang-p2996/bin/clang-include-cleaner"
STUBS="$(pwd)/.clangd-stubs"
KEEP_HEADERS="SpriteBindingDefs\.h,BuilderDefaults\.hpp,StateTransition\.hpp"

files=$(jq -r '.[].file' build/compile_commands.json | grep -v _deps)
before=$(echo "$files" | xargs md5sum)

echo "$files" \
    | xargs -P"$(nproc)" -n1 "$INCLUDE_CLEANER" -p build --edit --ignore-headers="$KEEP_HEADERS" \
        --extra-arg=-freflection-latest --extra-arg=-isystem"$STUBS" \
    || exit 1

changed=$(echo "$before" | md5sum --check --quiet 2>/dev/null | sed -n 's/: FAILED$//p')

for f in $changed; do
    first=$(grep -n '^#include' "$f" | head -n1 | cut -d: -f1)
    last=$(grep -n '^#include' "$f" | tail -n1 | cut -d: -f1)
    [ -n "$first" ] && clang-format -i --lines="$first:$last" "$f"
done
exit 0
