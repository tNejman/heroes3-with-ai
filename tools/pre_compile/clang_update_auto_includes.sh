#!/bin/sh

STUBS="$(pwd)/.clangd-stubs"
KEEP_HEADERS="SpriteBindingDefs\.h,BuilderDefaults\.hpp,StateTransition\.hpp"

files=$(jq -r '.[].file' build/compile_commands.json | grep -v _deps)
before=$(echo "$files" | xargs md5sum)

err_log=$(mktemp)
echo "$files" \
    | xargs -P"$(nproc)" -n1 clang-include-cleaner -p build --edit --ignore-headers="$KEEP_HEADERS" \
        --extra-arg=-freflection-latest --extra-arg=-isystem"$STUBS" 2>"$err_log"
status=$?
awk '/\.clang-format:[0-9]+:[0-9]+: error: unknown enumerated scalar/ { skip = 2; next } skip > 0 { skip--; next } { print }' "$err_log" >&2
rm -f "$err_log"
[ "$status" -ne 0 ] && exit 1

changed=$(echo "$before" | md5sum --check --quiet 2>/dev/null | sed -n 's/: FAILED$//p')

for f in $changed; do
    first=$(grep -n '^#include' "$f" | head -n1 | cut -d: -f1)
    last=$(grep -n '^#include' "$f" | tail -n1 | cut -d: -f1)
    [ -n "$first" ] && clang-format -i --lines="$first:$last" "$f"
done
exit 0
