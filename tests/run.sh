#!/bin/bash
# Builds and runs the headless tests, nothing shows up on screen.
#
#   tests/run.sh                        all tests
#   tests/run.sh node                   tests with "node" in their name
#   tests/run.sh node "*drop*"          only matching test cases of those tests
#   tests/run.sh --update node          save the current images as reference
#   tests/run.sh --scratch idea         tests/scratch/idea.cpp, with all of its output
#
# KERF_BUILD_DIR picks another build folder.

set -euo pipefail
cd "$(dirname "$0")/.."

build="${KERF_BUILD_DIR:-build}"
mode=test
case "${1:-}" in
    --update) mode=update; shift ;;
    --scratch) mode=scratch; shift ;;
    -h|--help) sed -n '2,10s/^# \{0,1\}//p' "$0"; exit 0 ;;
    -*) echo "unknown option $1, see tests/run.sh --help" >&2; exit 2 ;;
esac
name="${1:-}"
cases="${2:-}"

if [[ $mode == scratch && ! -f "tests/scratch/$name.cpp" ]]; then
    echo "tests/scratch/$name.cpp does not exist" >&2
    exit 2
fi

# quiet unless something breaks
mkdir -p "$build"
log="$build/test-build.log"
target=kerf_tests
[[ $mode == scratch ]] && target="scratch_$name"
if ! { cmake -S . -B "$build" && cmake --build "$build" --target "$target" --parallel; } > "$log" 2>&1; then
    grep -E -A6 'error|Error|undefined' "$log" | head -60 || tail -40 "$log"
    echo "build failed, full log: $build/test-build.log" >&2
    exit 1
fi
grep -E '(src|include|tests)/.*warning:' "$log" | sort -u || true

[[ -n $cases ]] && export KERF_TEST_CASE="$cases"
if [[ $mode == scratch ]]; then
    exec "$build/tests/scratch_$name"
fi

[[ $mode == update ]] && export KERF_UPDATE_GOLDEN=1
results="$build/test-results.log"
ctest --test-dir "$build" -R "$name" --output-on-failure --no-tests=error --parallel 4 | tee "$results"

if ! grep -q ' Passed ' "$results"; then
    echo "no test case matches \"$cases\"" >&2
    exit 1
fi
