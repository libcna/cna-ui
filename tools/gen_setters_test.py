#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Writes tests/unit/Setters*Tests.cpp from tests/data/javafx-setters.txt.

The data file holds what the getters of JavaFX 21 tell after their setters were given numbers, also negative ones, large
ones and NaN (~/deps/cnaui-javafx-probes/SetterLab.java): which values a class keeps, limits or refuses. The written
tests do the same with the classes of CNAUI. A setter that a class does not have is skipped at compile time.

With an argument, the path of the whole output of SetterLab, the data file is written first: of a setter that many
classes share, only a few classes and those with another result than most are kept.

usage: python3 tools/gen_setters_test.py [setters-clean.txt]
"""
import collections
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_defaults_test as base  # noqa: E402

DATA = os.path.join(base.ROOT, "tests", "data", "javafx-setters.txt")


def reduce(source):
    rows = []
    for line in open(source, encoding="utf-8"):
        left, result = line.rstrip("\n").split(" = ", 1)
        name, member, given = left.split(" ")
        rows.append((name, member, given, result))
    results = collections.defaultdict(collections.Counter)
    for name, member, given, result in rows:
        results[(member, given)][result] += 1
    kept = []
    for name, member, given, result in rows:
        counter = results[(member, given)]
        simple = name.rsplit(".", 1)[1]
        if sum(counter.values()) >= base.SHARED and result == counter.most_common(1)[0][0] and simple not in base.ASKED:
            continue
        kept.append("%s %s %s = %s" % (name, member, given, result))
    with open(DATA, "w", encoding="utf-8") as file:
        file.write("\n".join(kept) + "\n")
    print("kept", len(kept), "of", len(rows))


def literal(given):
    if given == "NaN":
        return "std::numeric_limits<double>::quiet_NaN()"
    return given


def main():
    if len(sys.argv) > 1:
        reduce(sys.argv[1])
    classes = collections.OrderedDict()
    for line in open(DATA, encoding="utf-8"):
        left, result = line.rstrip("\n").split(" = ", 1)
        name, member, given = left.split(" ")
        classes.setdefault(name, []).append((member, given, result))
    groups = collections.OrderedDict()
    for name, checks in classes.items():
        relative, path = base.header_of(name)
        if relative is None:
            continue
        kind = base.cpp_type(name, path)
        if kind is None:
            continue
        simple = name.rsplit(".", 1)[1]
        package = name.rsplit(".", 1)[0].split(".")[-1]
        group = "Controls" + ("AToM" if simple[0] <= "M" else "NToZ") if package in ("control", "cell") else "Shapes" if package == "shape" else "Graphics"
        groups.setdefault(group, []).append((simple, relative, kind, checks))
    total = 0
    for group, entries in groups.items():
        out = ["// SPDX-License-Identifier: MIT",
               "// Written by tools/gen_setters_test.py from tests/data/javafx-setters.txt: what a getter tells after its setter was",
               "// given a number, next to JavaFX 21. Do not edit; the differences that are meant are in SettersKnown.cpp.",
               '#include "GettersSupport.hpp"', "", "#include <limits>", ""]
        for relative in sorted({entry[1] for entry in entries}):
            out.append('#include "%s"' % relative)
        out += ["", "TEST_F(SettersLikeJavaFX, %s)" % group, "{"]
        for simple, relative, kind, checks in entries:
            out.append("    {")
            out.append("        using T = %s;" % kind)
            for member, given, result in checks:
                capital = member[0].upper() + member[1:]
                expected = "!Exception" if result.startswith("!") else result
                out.append('        CNAUI_SETTER("%s %s %s", set%s, get%s, %s, "%s");' % (simple, member, given, capital, capital, literal(given), expected))
                total += 1
            out.append("    }")
        out += ["    finish();", "}", ""]
        with open(os.path.join(base.ROOT, "tests", "unit", "Setters%sTests.cpp" % group), "w", encoding="utf-8") as file:
            file.write("\n".join(out))
    print("checks", total, "in", ", ".join(groups))


if __name__ == "__main__":
    main()
