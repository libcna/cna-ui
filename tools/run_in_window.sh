#!/bin/bash
# SPDX-License-Identifier: MIT
# Runs a program with real windows away from the desktop of the user, plays a script of user input and takes
# pictures: for checking by eye what tests cannot see.
#
# usage: tools/run_in_window.sh [--weston | --wayland] <prefix for the output files> <program> [arguments]
#
# Without --weston the program runs in a private Xvfb with no window manager. Windows are then where the
# program puts them, but nothing hands the keyboard from one window to another: after a dialog or a popup
# beyond its window has closed, use `focus`.
# With --weston, Weston runs as one window inside the private Xvfb and the program under its XWayland, so
# that there is a real window manager. The keyboard and pictures work; the place of the pointer does not
# reach the program, because SDL follows it by relative movements, which the script cannot make.
# With --wayland the program is a Wayland client of that Weston. Mouse and keyboard work; `tree`, `focus` and
# `resize` do not, because the windows are no X windows.
#
# The script is read from the standard input, one command a line:
#   shot              a picture of the whole screen, <prefix>-0.png and so on
#   tree              the windows of the program and their places
#   focus             gives the keyboard to the window that was created first (without --weston)
#   resize W H        gives that window another size, as a user would
#   sleep SECONDS
#   anything else     is passed to xdotool: `mousemove 100 50`, `click 1`, `type abc`, `key Tab`
# The environment variable SCALE=2 makes the screen of Weston one of high density; coordinates of the script
# are those of the Xvfb, two for each unit of the program then.
# The output of the program is in <prefix>.log. Needs xvfb-run, xdotool, xwininfo, import (ImageMagick) and,
# for --weston, weston with its xwayland module.
set -u
weston=0
wayland=0
if [ "${1:-}" = --weston ]; then weston=1; shift; fi
if [ "${1:-}" = --wayland ]; then weston=1; wayland=1; shift; fi
[ $# -ge 2 ] || { sed -n '3,22p' "$0"; exit 2; }
export OUT=$1 WESTON=$weston WAYLAND=$wayland; shift
export SCRIPT; SCRIPT="$(cat)"
export SDL_AUDIODRIVER=dummy CNA_GRAPHICS_RENDERER=${CNA_GRAPHICS_RENDERER:-OPENGLES3}
unset WAYLAND_DISPLAY
if [ $weston = 1 ]; then
    export XDG_RUNTIME_DIR; XDG_RUNTIME_DIR=$(mktemp -d "${OUT}.runtime.XXXXXX"); chmod 700 "$XDG_RUNTIME_DIR"
fi
rm -f "$OUT"-[0-9]*.png
xvfb-run -a -s "-screen 0 ${SCREEN:-1000x760}x24" bash -c '
inner=$DISPLAY
if [ $WESTON = 1 ]; then
    weston --backend=x11 --renderer=pixman --width=$((1000 / ${SCALE:-1})) --height=$((760 / ${SCALE:-1})) --scale=${SCALE:-1} --socket=cnaui-test --xwayland --idle-time=0 > "$OUT.weston.log" 2>&1 & compositor=$!
    for i in $(seq 100); do inner=$(grep -o "xserver listening on display :[0-9]*" "$OUT.weston.log" | grep -o ":[0-9]*"); [ -n "$inner" ] && break; sleep 0.1; done
    [ -n "$inner" ] || { echo "weston did not start; see $OUT.weston.log"; kill $compositor; exit 1; }
fi
windows() { DISPLAY=$inner xwininfo -root -tree | grep -E "^ +0x" | grep -v " 1x1+\| 10x10+\| 8192x8192+" | awk "{print \$1}"; }
if [ $WAYLAND = 1 ]; then
    env -u DISPLAY WAYLAND_DISPLAY=cnaui-test SDL_VIDEO_DRIVER=wayland "$@" > "$OUT.log" 2>&1 & program=$!
else
    DISPLAY=$inner SDL_VIDEO_DRIVER=x11 "$@" > "$OUT.log" 2>&1 & program=$!
fi
sleep ${START:-3}; n=0
while IFS= read -r line; do
    [ -z "$line" ] && continue
    case "$line" in
        shot) import -window root "$OUT-$n.png"; n=$((n + 1)) ;;
        tree) for w in $(windows); do echo "  $w $(DISPLAY=$inner xwininfo -id $w | grep -E "xwininfo|Absolute|Width|Height|Override" | tr -s " " | tr "\n" " " | cut -c1-220)"; done ;;
        focus) DISPLAY=$inner xdotool windowfocus $(windows | tail -1); sleep 0.3 ;;
        resize\ *) DISPLAY=$inner xdotool windowsize $(windows | tail -1) ${line#resize }; sleep 0.5 ;;
        sleep\ *) $line ;;
        *) xdotool $line; sleep 0.15 ;;
    esac
done <<< "$SCRIPT"
if kill -0 $program 2>/dev/null; then echo "still running"; kill $program; wait $program 2>/dev/null; else wait $program; echo "ended with $?"; fi
[ $WESTON = 1 ] && { kill $compositor 2>/dev/null; wait $compositor 2>/dev/null; }
true' _ "$@"
[ $weston = 1 ] && rm -rf "$XDG_RUNTIME_DIR"
grep -v "INFO\]" "$OUT.log" 2>/dev/null | tail -5
