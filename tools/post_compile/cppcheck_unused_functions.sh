#!/bin/sh

ROOT="$(pwd)"
MIRROR="$ROOT/build/cppcheck_unused_functions"
STD_HOOK_HEADERS="*/Formatter.hpp"
GTEST_BODY="testBody"

for tool in cppcheck jq; do
    if ! command -v "$tool" >/dev/null; then
        echo "$tool is not installed"
        exit 1
    fi
done

mkdir -p "$MIRROR" || exit 1
git ls-files -z --cached --others --exclude-standard -- '*.h' '*.hpp' '*.tpp' '*.t' '*.cc' '*.cpp' \
    | xargs -0 -r cp --parents -t "$MIRROR" 2>/dev/null

find "$MIRROR" -type f ! -name compile_commands.json -exec sed -i -E \
    -e 's/\^\^//g' \
    -e 's/\[:([^]]*(\[[^]]*\])?[^]]*):\]/\1/g' \
    -e 's/template for \(/for (/' \
    -e 's/^( *)consteval \{/\1void operator()() {/' \
    -e 's/ *(\|\||&&|\+) *\.\.\. *\)/ )/g' {} + || exit 1

jq --arg root "$ROOT/" --arg mirror "$MIRROR/" \
    '[.[] | select(.file | contains("/_deps/") | not) | (.file, .command) |= gsub($root + "(?!build/)"; $mirror)]' \
    build/compile_commands.json >"$MIRROR/compile_commands.json" || exit 1

if ! out=$(cd "$MIRROR" && cppcheck --project=compile_commands.json --enable=unusedFunction --library=googletest \
    --suppress="unusedFunction:$STD_HOOK_HEADERS" --quiet --template='{id}|{file}:{line}: {message}' 2>&1); then
    echo "$out"
    exit 1
fi

unparsed=$(echo "$out" | sed -nE 's/^(syntaxError|internalError|internalAstError|cppcheckError|preprocessorErrorDirective|unknownMacro)\|//p')
unused=$(echo "$out" | sed -nE "s/^unusedFunction\|(.*): The function '(.*)' is never used\.$/\1: \2/p" | grep -v ": $GTEST_BODY$")

if [ -n "$unparsed" ]; then
    echo "cppcheck could not parse some files, so the list below may contain used functions:"
    echo "$unparsed" | sed 's/^/    > /'
fi
if [ -n "$unused" ]; then
    echo "Unused functions and methods: $(echo "$unused" | wc -l)"
    echo "$unused" | sed 's/^/    > /'
fi
exit 0
