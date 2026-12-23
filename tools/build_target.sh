#!/bin/bash
# SPDX-License-Identifier: MIT
# Builds one target and prints only what matters of the output: errors, warnings, and the exit status.
#
# usage: tools/build_target.sh <build directory> <target> [lines of output, 60]
#        tools/build_target.sh build cnaui_unit_tests
#
# The whole output is in <build directory>/b.log. CNAUI_JOBS is the number of jobs, 3 unless set.
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
[ $# -ge 2 ] || { sed -n '3,8p' "$0"; exit 2; }
cd "$root" || exit 1
cmake --build "$1" --parallel "${CNAUI_JOBS:-3}" --target "$2" -- -k 0 > "$1/b.log" 2>&1
status=$?
grep -E 'error:|warning:|undefined reference|mold: error' -A3 "$1/b.log" | grep -vE '^--$|note: +(no known|template|candidate)' | awk '!seen[$0]++' | cut -c1-240 | head -"${3:-60}"
echo "exit $status"
exit $status
