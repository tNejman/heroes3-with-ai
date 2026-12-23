#!/usr/bin/env bash
set -euo pipefail

root_dir="${1:-.}"
cd "$root_dir"

required_major=23

if command -v "clang-format-$required_major" &>/dev/null; then
    clang_format="clang-format-$required_major"
elif command -v clang-format &>/dev/null; then
    clang_format="clang-format"
else
    echo "error: clang-format $required_major.x not found" >&2
    exit 1
fi

version_output="$("$clang_format" --version)"
if [[ ! "$version_output" =~ version[[:space:]]+([0-9]+)\. ]] || [[ "${BASH_REMATCH[1]}" != "$required_major" ]]; then
    echo "error: clang-format $required_major.x required, found: $version_output" >&2
    exit 1
fi

extensions_regex='.*\.(h|t|cc|cpp|hpp|tpp)$'

listFiles() {
    if git rev-parse --is-inside-work-tree &>/dev/null; then
        git ls-files -z --cached --others --exclude-standard
    else
        find . -type f -print0
    fi
}

listFiles \
    | { grep -zE "$extensions_regex" || true; } \
    | while IFS= read -r -d '' file_path; do
          [[ -f "$file_path" ]] && printf '%s\0' "$file_path"
      done \
    | xargs -0 -r -P "$(nproc)" -n 16 "$clang_format" -i --style=file --fallback-style=none