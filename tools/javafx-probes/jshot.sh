#!/bin/bash
# SPDX-License-Identifier: MIT
# Runs a compiled JavaFX program in a private X server, plays lines of xdotool from the standard input and
# takes pictures: the JavaFX side of what tools/shot.sh does for an example of CNAUI.
#
# usage: tools/javafx-probes/jshot.sh <directory of classes> <main class> <prefix for the output files>
#
# A line `shot` takes a picture (<prefix>-0.png, -1.png, ...), `sleep 0.5` waits, every other line goes to
# xdotool (`key Tab`, `type abc`, `mousemove 100 100`, `click 1`). The output of the program is in <prefix>.log.
jars=${CNAUI_OPENJFX:-$HOME/deps/openjfx-21.0.5}
MP=$(ls "$jars"/*.jar | tr '\n' ':'); export CP=$1 CL=$2 OUT=$3 MP SCRIPT="$(cat)"
xvfb-run -a -s "-screen 0 1000x760x24" bash -c '
options="${JAVA_TOOL_OPTIONS:-} ${_JAVA_OPTIONS:-}"  # see run.sh
# shellcheck disable=SC2086
env -u JAVA_TOOL_OPTIONS -u _JAVA_OPTIONS java $options -Dprism.order=sw --module-path "$MP" --add-modules javafx.controls,javafx.fxml,javafx.media,java.desktop -cp "$CP" "$CL" > "$OUT.log" 2>&1 & P=$!
for i in $(seq 100); do W=$(xdotool search --onlyvisible --name "." 2>/dev/null | head -1); [ -n "$W" ] && break; sleep 0.1; done
sleep 1.5; W=$(xdotool search --onlyvisible --name "." | head -1); xdotool windowmove $W 0 0; xdotool windowfocus $W; sleep 0.5; n=0
while IFS= read -r l; do [ -z "$l" ] && continue
 if [ "$l" = shot ]; then import -window root "$OUT-$n.png"; n=$((n+1)); elif [ "${l%% *}" = sleep ]; then $l; else xdotool $l; sleep 0.12; fi
done <<< "$SCRIPT"
kill $P; wait $P 2>/dev/null'
tail -5 "$OUT.log"
