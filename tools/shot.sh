#!/bin/bash
# SPDX-License-Identifier: MIT
# Runs an example in a private X server, plays lines of xdotool from the standard input and takes pictures.
# For a quick look after a change of how something is drawn; tools/run_in_window.sh can do more.
#
# usage: echo shot | tools/shot.sh <example> <prefix for the output files> [renderer]
#
# A line `shot` takes a picture (<prefix>-0.png, -1.png, ...), `sleep 0.5` waits, every other line goes to
# xdotool (`key Tab`, `type abc`, `mousemove 100 100`, `click 1`). The output of the example is in <prefix>.log.
# The examples are taken from $CNAUI_BUILD, else from build/ of this checkout.
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
[ $# -ge 2 ] || { sed -n '3,10p' "$0"; exit 2; }
script=$(cat)
export EX="${CNAUI_BUILD:-$root/build}/examples/$1" OUT=$2 CNA_GRAPHICS_RENDERER=${3:-OPENGLES3} SCRIPT="$script" SDL_AUDIODRIVER=dummy
unset WAYLAND_DISPLAY
[ -x "$EX" ] || { echo "no example $EX" >&2; exit 1; }
xvfb-run -a -s "-screen 0 1000x760x24" bash -c '
export SDL_VIDEODRIVER=x11
"$EX" > "$OUT.log" 2>&1 & P=$!
for i in $(seq 60); do W=$(xdotool search --onlyvisible --name "." 2>/dev/null | head -1); [ -n "$W" ] && break; sleep 0.1; done
sleep 0.7; W=$(xdotool search --onlyvisible --name "." | head -1); xdotool windowmove $W 0 0; xdotool windowfocus $W; sleep 0.5; xwininfo -id $W | grep -E "Absolute|Width|Height" | tr -d "\n"; echo; n=0
while IFS= read -r l; do [ -z "$l" ] && continue
 if [ "$l" = shot ]; then import -window root "$OUT-$n.png"; n=$((n+1)); elif [ "${l%% *}" = sleep ]; then $l; else xdotool $l; sleep 0.12; fi
done <<< "$SCRIPT"
kill -0 $P 2>/dev/null && { echo running; kill $P; wait $P 2>/dev/null; } || { wait $P; echo "ended with $?"; }'
grep -v INFO "$OUT.log" | tail -5
