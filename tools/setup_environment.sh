#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Prepares a clean Ubuntu or Debian machine for building and testing CNAUI.
#
# usage: tools/setup_environment.sh [--strict] [step ...]
#
#   packages   compiler, CMake, Ninja, ccache, the libraries CNA's SDL looks for, a private X server, a JDK
#              (needs root or sudo)
#   harfbuzz   the HarfBuzz 10.2.0 sources in ~/deps/harfbuzz-10.2.0 (cmake/CnauiText.cmake looks there)
#   siblings   cna, sharp-runtime, easy-gl and meta-gl next to this repository, at the commits CNAUI was last
#              built with, and the submodules of cna that the build needs; googletest alone if cna cannot be had.
#              A sibling that is already there is moved to that commit when it is older or its history is
#              unknown (a shallow clone of the default branch, as a hosted session makes) and it has no local
#              changes; one that is newer, or has local changes, is left as it is.
#   javafx     the OpenJFX 21.0.5 jars in ~/deps/openjfx-21.0.5, for tools/javafx-probes and tools/api_compat.py
#   all        every step above
#
# Without a step: packages, harfbuzz, siblings. A step leaves alone what is already there (siblings: see above), so
# the script can be run again. It has no part that depends on where it lies but `siblings`, so it can also be pasted
# as the setup script of a hosted environment; `siblings` is then left to a run from the repository.
# A step that fails is named at the end; the exit status is 0 unless --strict is given.
# CNAUI_DEPS is the directory for third-party sources in place of ~/deps.

set -u
deps=${CNAUI_DEPS:-$HOME/deps}
strict=0
steps=()
for argument in "$@"; do
    case "$argument" in
        --strict) strict=1 ;;
        all) steps+=(packages harfbuzz siblings javafx) ;;
        packages | harfbuzz | siblings | javafx) steps+=("$argument") ;;
        *) echo "unknown step: $argument" >&2; exit 2 ;;
    esac
done
[ ${#steps[@]} -gt 0 ] || steps=(packages harfbuzz siblings)

failed=()
say() { printf '== %s\n' "$*"; }
fail() { printf '!! %s\n' "$*"; failed+=("$*"); }

# The commits of the sibling repositories that CNAUI was last built and tested with (2026-12-23).
sibling_commits="
cna ef352b6a03f8b403d9f73d28420b74192d29681f
sharp-runtime 6f59d3933417be69bfcc62159734a0ffef8a7f40
easy-gl 6fde799a878298a19a5c25866a8b5e1e4db5f9fb
meta-gl 90273513dc4962a1597b8e0a47bfccdbc6b79222
"
googletest_commit=7e2c425db2c2e024b2807bfe6d386f4ff068d0d6

packages()
{
    command -v apt-get > /dev/null || { fail "packages: no apt-get here; install the packages named in this script by hand"; return; }
    local sudo=
    if [ "$(id -u)" != 0 ]; then
        command -v sudo > /dev/null || { fail "packages: neither root nor sudo"; return; }
        sudo=sudo
    fi
    export DEBIAN_FRONTEND=noninteractive
    $sudo apt-get update -q || fail "packages: apt-get update"
    # Build: CNAUI needs FreeType; CNA builds its own SDL, which looks for the X11, GL and sound headers.
    $sudo apt-get install -y -q --no-install-recommends \
        build-essential cmake ninja-build git pkg-config ccache curl ca-certificates python3 unzip \
        libfreetype-dev libzstd-dev zlib1g-dev \
        libx11-dev libxext-dev libxcursor-dev libxi-dev libxfixes-dev libxrandr-dev libxss-dev libxtst-dev \
        libgl-dev libegl-dev libgles-dev libasound2-dev libpulse-dev || fail "packages: the build packages"
    # Tests and pictures: a private X server with software OpenGL, input by xdotool, pictures by ImageMagick.
    $sudo apt-get install -y -q --no-install-recommends \
        xvfb xauth x11-utils xdotool imagemagick libgl1-mesa-dri libegl1 libgles2 fonts-dejavu-core || fail "packages: the test packages"
    # Measuring JavaFX: a JDK of 17 or later; JavaFX opens its windows with GTK 3.
    $sudo apt-get install -y -q --no-install-recommends default-jdk libgtk-3-0 libxxf86vm1 || fail "packages: the JDK and GTK 3"
    # Useful, not needed: a faster linker, a memory checker, a window manager for tools/run_in_window.sh --weston.
    $sudo apt-get install -y -q --no-install-recommends mold valgrind weston xwayland || say "packages: mold, valgrind or weston are missing; the build does not need them"
    # CNAUI is written with GCC 14. An older default compiler gets GCC 14 beside it.
    local major
    major=$(g++ -dumpversion 2> /dev/null | cut -d. -f1)
    if [ "${major:-0}" -lt 14 ]; then
        $sudo apt-get install -y -q --no-install-recommends gcc-14 g++-14 || fail "packages: g++ is ${major:-missing} and g++-14 could not be installed"
    fi
}

harfbuzz()
{
    local directory="$deps/harfbuzz-10.2.0"
    if [ -f "$directory/src/harfbuzz.cc" ]; then say "harfbuzz: already in $directory"; return; fi
    mkdir -p "$deps"
    git -c advice.detachedHead=false clone -q --depth 1 --branch 10.2.0 https://github.com/harfbuzz/harfbuzz "$directory" || fail "harfbuzz: clone into $directory"
}

# A sibling that is already checked out. A hosted session clones the default branch (`main`) shallowly, which is
# older than the `develop` CNAUI is built with; such a clone is moved to the commit, a newer one is not touched.
pin_sibling()
{
    local name=$1 directory=$2 commit=$3 head
    head=$(git -C "$directory" rev-parse HEAD 2> /dev/null)
    if [ "$head" = "$commit" ]; then say "siblings: $name is at ${commit:0:9}"; return; fi
    if ! git -C "$directory" cat-file -e "$commit^{commit}" 2> /dev/null; then
        local depth=
        [ "$(git -C "$directory" rev-parse --is-shallow-repository)" = true ] && depth=--depth=1
        git -C "$directory" fetch -q $depth origin "$commit" 2> /dev/null \
            || { fail "siblings: $name is at ${head:0:9} and ${commit:0:9} could not be fetched; check out what CNAUI was built with by hand"; return; }
    fi
    if git -C "$directory" merge-base --is-ancestor "$commit" HEAD 2> /dev/null; then
        say "siblings: $name is at ${head:0:9}, newer than ${commit:0:9}, left as it is"
        return
    fi
    if [ -n "$(git -C "$directory" status --porcelain --untracked-files=no 2> /dev/null)" ]; then
        fail "siblings: $name is at ${head:0:9}, not a descendant of ${commit:0:9}, and has local changes; left as it is"
        return
    fi
    git -C "$directory" -c advice.detachedHead=false checkout -q --detach "$commit" \
        && say "siblings: $name moved from ${head:0:9} to ${commit:0:9}" \
        || fail "siblings: $name could not be moved from ${head:0:9} to ${commit:0:9}"
}

siblings()
{
    local root parent origin base organization name commit directory
    root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." 2> /dev/null && pwd)
    if [ ! -f "$root/cmake/CnauiCna.cmake" ]; then
        say "siblings: this script does not lie in a checkout of CNAUI; run tools/setup_environment.sh siblings from one"
        return
    fi
    parent=$(dirname "$root")
    origin=$(git -C "$root" remote get-url origin 2> /dev/null)
    base=${CNAUI_GIT_BASE:-${origin%/*}}  # where this repository comes from, without its own name
    organization=${base##*[:/]}
    while read -r name commit; do
        [ -n "$name" ] || continue
        directory="$parent/$name"
        if [ -e "$directory/.git" ]; then
            pin_sibling "$name" "$directory" "$commit"
            continue
        fi
        git clone -q "$base/$name" "$directory" 2> /dev/null || git clone -q "https://github.com/$organization/$name" "$directory" \
            || { fail "siblings: $name could not be cloned; in a hosted session add the repository to the session"; continue; }
        git -C "$directory" checkout -q --detach "$commit" || fail "siblings: $name has no commit $commit, it stays at $(git -C "$directory" rev-parse --short HEAD)"
    done <<< "$sibling_commits"

    if [ -e "$parent/cna/.git" ]; then
        # SDL, SDL_mixer and Draco are built with CNA; googletest serves the tests of CNAUI.
        for name in third_party/SDL third_party/SDL_mixer third_party/draco vendor/googletest; do
            # A submodule that is there at the commit cna records is left alone; one that is missing or at another
            # commit (cna was moved above) is checked out anew.
            [[ "$(git -C "$parent/cna" submodule status -- "$name" 2> /dev/null)" == " "* ]] && continue
            git -C "$parent/cna" submodule update -q --init --depth 1 "$name" 2> /dev/null || git -C "$parent/cna" submodule update -q --init "$name" \
                || fail "siblings: the submodule $name of cna"
        done
    else
        # Without CNA the modules below the adapter and their unit tests can still be built:
        #   cmake --preset default -DCNAUI_BUILD_CNA=OFF -DCNAUI_BUILD_EXAMPLES=OFF -DCNAUI_GOOGLETEST_ROOT=<deps>/googletest
        directory="$deps/googletest"
        if [ ! -f "$directory/CMakeLists.txt" ]; then
            mkdir -p "$deps"
            git clone -q https://github.com/google/googletest "$directory" && git -C "$directory" checkout -q --detach "$googletest_commit" \
                || fail "siblings: googletest into $directory"
        fi
        say "siblings: no cna; unit tests only, with -DCNAUI_BUILD_CNA=OFF -DCNAUI_BUILD_EXAMPLES=OFF -DCNAUI_GOOGLETEST_ROOT=$directory"
    fi
}

javafx()
{
    local directory="$deps/openjfx-21.0.5" module jar
    mkdir -p "$directory"
    for module in base graphics controls fxml media; do
        jar="javafx-$module-21.0.5-linux.jar"
        [ -s "$directory/$jar" ] && continue
        curl -fsSL -o "$directory/$jar.part" "https://repo1.maven.org/maven2/org/openjfx/javafx-$module/21.0.5/$jar" && mv "$directory/$jar.part" "$directory/$jar" \
            || { rm -f "$directory/$jar.part"; fail "javafx: $jar"; }
    done
    command -v javac > /dev/null || fail "javafx: no javac; the probes need a JDK of 17 or later"
}

for step in "${steps[@]}"; do
    say "$step"
    "$step"
done

say "g++ $(g++ -dumpversion 2> /dev/null || echo missing), cmake $(cmake --version 2> /dev/null | head -1 | cut -d' ' -f3), $(nproc) processors"
if command -v g++-14 > /dev/null && [ "$(g++ -dumpversion | cut -d. -f1)" -lt 14 ]; then
    say "configure with GCC 14:  CC=gcc-14 CXX=g++-14 cmake --preset default"
fi
if [ ${#failed[@]} -gt 0 ]; then
    printf '!! %d step(s) failed:\n' ${#failed[@]}
    printf '!!   %s\n' "${failed[@]}"
    [ $strict = 1 ] && exit 1
else
    say "done"
fi
exit 0
