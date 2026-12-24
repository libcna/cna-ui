#!/bin/sh
# SPDX-License-Identifier: MIT
# Compiles one probe and runs it with JavaFX in a private X server, with the software pipeline.
#
# usage: tools/javafx-probes/run.sh <Class> [arguments]            a probe that is one file here
#        tools/javafx-probes/run.sh <directory> <main class> [arguments]   a probe with a directory of its own
#
# PRISM=es2 draws with OpenGL (Mesa's software renderer in the private X server), which 3D needs; sw is the default.
# The OpenJFX 21 jars are taken from $CNAUI_OPENJFX, else from ~/deps/openjfx-21.0.5
# (tools/setup_environment.sh javafx puts them there). Classes go to build/javafx-probes, not into the sources.
jars=${CNAUI_OPENJFX:-$HOME/deps/openjfx-21.0.5}
cd "$(dirname "$0")" || exit 1
[ -n "$1" ] || { sed -n '3,10p' "$0"; exit 2; }
ls "$jars"/*.jar > /dev/null 2>&1 || { echo "no OpenJFX jars in $jars: run tools/setup_environment.sh javafx" >&2; exit 1; }
path=$(ls "$jars"/*.jar | tr '\n' ':')
# A JVM that finds JAVA_TOOL_OPTIONS or _JAVA_OPTIONS (a hosted session sets both) writes "Picked up ..." into the
# output of the probe. The options are given on the command line instead, split at blanks.
options="${JAVA_TOOL_OPTIONS:-} ${_JAVA_OPTIONS:-}"
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS
javac_options=$(for option in $options; do printf -- '-J%s ' "$option"; done)
modules=javafx.controls,javafx.fxml,javafx.media,java.desktop
if [ -d "$1" ]; then
    name=$(basename "$1"); main=$2; sources=$(find "$1" -name '*.java'); shift 2
    out=../../build/javafx-probes/$name; mkdir -p "$out"
    (cd "$name" && find . -type f ! -name '*.java' | while read -r file; do mkdir -p "../$out/$(dirname "$file")"; cp "$file" "../$out/$file"; done)
else
    main=$1; sources=$1.java; shift
    out=../../build/javafx-probes/classes; mkdir -p "$out"
fi
# shellcheck disable=SC2086
javac $javac_options --module-path "$path" --add-modules $modules -d "$out" $sources || exit 1
exec xvfb-run -a -s "-screen 0 1280x1024x24 +extension GLX" java $options -Dprism.order=${PRISM:-sw} ${PRISM:+-Dprism.forceGPU=true} --module-path "$path" --add-modules $modules -cp "$out" "$main" "$@"
