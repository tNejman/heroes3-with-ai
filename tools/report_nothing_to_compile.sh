#!/usr/bin/env bash
BOLD_GREEN=$'\033[1;32m'
CLEAR=$'\033[0m'
BUILD_DIR="$1"

pid=$PPID
while [ "$pid" -gt 1 ] && [[ "$(readlink "/proc/$pid/exe")" != */ninja* ]]; do
    pid=$(sed -n 's/^PPid:[[:space:]]*//p' "/proc/$pid/status" 2>/dev/null)
    [ -n "$pid" ] || exit 0
done
[ "$pid" -gt 1 ] || exit 0

mapfile -d '' -t args <"/proc/$pid/cmdline"
targets=()
for ((i = 1; i < ${#args[@]}; i++)); do
    case "${args[i]}" in
        -[Cfjkldtw]) i=$((i + 1)) ;;
        -*) ;;
        *) targets+=("${args[i]}") ;;
    esac
done

plan=$(NINJA_STATUS="[%f/%t] " "${args[0]}" -C "$BUILD_DIR" -n "${targets[@]}" 2>/dev/null) || exit 0
if ! grep -qE '^\[[0-9]+/[0-9]+\] (Building|Linking) ' <<<"$plan"; then
    echo "${BOLD_GREEN}Nothing to compile${CLEAR}"
fi
exit 0
