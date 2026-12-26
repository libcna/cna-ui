#!/bin/bash
# SPDX-License-Identifier: MIT
# Compiles every public header of CNAUI alone, so that a header that needs another one it does not include shows.
#
# usage: tools/check_headers.sh [build directory, build] [header ...]
#
# The flags are those of an example in <build directory>/compile_commands.json. CNAUI_JOBS is the number of jobs,
# 3 unless set. Prints the headers that do not compile alone with their first error; the exit status is their number.
# Headers named after the build directory, as they are included (CNAUI/scene/layout/Region.hpp), are the only ones
# compiled; a changed header can be checked so in seconds instead of all of them.
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
build=$(cd "$root/${1:-build}" && pwd) || exit 2
shift
only=("$@")
commands="$build/compile_commands.json"
[ -f "$commands" ] || { echo "no $commands" >&2; exit 2; }
flags=$(python3 - "$commands" <<'EOF'
import json, shlex, sys
entries = [e for e in json.load(open(sys.argv[1])) if '/examples/' in e['file']]
args = shlex.split(entries[0]['command']) if 'command' in entries[0] else entries[0]['arguments']
out, i = [args[0]], 1
while i < len(args):
    if args[i] in ('-isystem', '-I', '-include'):
        out += args[i:i + 2]; i += 2; continue
    if args[i].startswith(('-I', '-isystem', '-D', '-std')):
        out.append(args[i])
    i += 1
print(shlex.join(out))
EOF
) || exit 2
work=$(mktemp -d "$build/headers.XXXXXX")
trap 'rm -rf "$work"' EXIT
export flags work build
cd "$root/modules" || exit 2
{ if [ ${#only[@]} -gt 0 ]; then printf '%s\n' "${only[@]}"; else find . -path '*/include/CNAUI/*.hpp' | sed 's|^\./[^/]*/include/||'; fi; } | sort | xargs -P "${CNAUI_JOBS:-3}" -I{} bash -c '
    name=$(echo "{}" | tr "/" "_")
    echo "#include \"{}\"" > "$work/$name.cpp"
    cd "$build" && eval "$flags -fsyntax-only -w \"$work/$name.cpp\"" > "$work/$name.log" 2>&1 || echo "{}: $(grep -m1 error: "$work/$name.log" | cut -c1-200)"
' | sort | tee "$work/failed"
count=$(wc -l < "$work/failed")
total=${#only[@]}
[ "$total" -gt 0 ] || total=$(find . -path '*/include/CNAUI/*.hpp' | wc -l)
echo "$count of $total headers do not compile alone"
exit "$count"
