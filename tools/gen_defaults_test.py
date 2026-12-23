#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Writes tests/unit/Getters*Tests.cpp from tests/data/javafx-defaults.txt and tests/unit/Styled*Tests.cpp from
tests/data/javafx-styled.txt (what nodes tell once they are in a scene and the style sheet has been applied to them;
~/deps/cnaui-javafx-probes/StyledLab.java).

The data file holds what every class of JavaFX 21 that can be made without arguments tells through its getters
(~/deps/cnaui-javafx-probes/DefaultsLab.java). The written tests call the same getters of the classes of CNAUI and
compare. A getter that a class does not have, or whose type the test cannot write, is skipped at compile time.
Values that many classes share (those of Node and Region) are asked of a few classes only, and of every class that
tells something else than most.

usage: python3 tools/gen_defaults_test.py
"""
import collections
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INCLUDE = [os.path.join(ROOT, "modules", m, "include") for m in ("base", "graphics", "controls", "media", "fxml", "application")]
# The type parameters of generic classes.
GENERIC = {
    "ListView": "<std::string>", "ComboBox": "<std::string>", "ChoiceBox": "<std::string>", "TreeView": "<std::string>", "TreeItem": "<std::string>",
    "TableView": "<std::string>", "TreeTableView": "<std::string>", "Spinner": "<int>", "TableColumn": "<std::string, std::string>",
    "TreeTableColumn": "<std::string, std::string>", "ListCell": "<std::string>", "TreeCell": "<std::string>", "TableCell": "<std::string, std::string>",
    "TableRow": "<std::string>", "TreeTableCell": "<std::string, std::string>", "TreeTableRow": "<std::string>", "Cell": "<std::string>", "IndexedCell": "<std::string>",
}
SHARED = 20   # a member that this many classes have is one of a base class
ASKED = ("Button", "Pane", "Rectangle", "ListView", "Text", "Stage", "FadeTransition")  # the classes that are asked for shared members


def header_of(java_name):
    parts = java_name.split(".")[1:]
    relative = "CNAUI/" + "/".join(parts) + ".hpp"
    for include in INCLUDE:
        path = os.path.join(include, relative)
        if os.path.exists(path):
            return relative, path
    return None, None


def headers_from(path, depth=2):
    """The header and the headers of CNAUI that it includes, as texts."""
    texts, seen, queue = [], set(), [(path, 0)]
    while queue:
        current, level = queue.pop(0)
        if current in seen or not os.path.exists(current):
            continue
        seen.add(current)
        text = open(current, encoding="utf-8").read()
        texts.append(text)
        if level < depth:
            for relative in re.findall(r'#include "(CNAUI/[^"]+)"', text):
                for include in INCLUDE:
                    queue.append((os.path.join(include, relative), level + 1))
    return texts


def cpp_type(java_name, path):
    """The type of CNAUI for a class of JavaFX; a generic class gets texts as its type parameters."""
    simple = java_name.rsplit(".", 1)[1]
    for text in headers_from(path):
        match = re.search(r"^([^\n]*)\n\s*class " + simple + r"\b(?: final)?(?: :[^;\n]*)?$", text, re.M)
        if match is None:
            continue
        before = match.group(1).strip()
        parameters = ""
        if before.startswith("template"):
            if simple in GENERIC:
                parameters = GENERIC[simple]
            else:
                count = len(re.findall(r"\btypename\b|\bclass\b", before))
                if count == 0 or "=" in before or "requires" in before or "auto" in before:
                    return None
                parameters = "<" + ", ".join(["std::string"] * count) + ">"
        return "cnaui::" + "::".join(java_name.split(".")[1:]) + parameters
    return None


def generate(data, prefix, fixture, factory, shared_once, note):
    """Writes the tests of one data file; @p shared_once asks a value that most classes share of a few classes only."""
    lines = [line.rstrip("\n") for line in open(os.path.join(ROOT, "tests", "data", data), encoding="utf-8")]
    classes = collections.OrderedDict()
    for line in lines:
        name, rest = line.split(" ", 1)
        member, value = rest.split(" = ", 1)
        classes.setdefault(name, []).append((member, value))
    values = collections.defaultdict(collections.Counter)
    for name, members in classes.items():
        for member, value in members:
            values[member][value] += 1
    groups = collections.OrderedDict()
    for name, members in classes.items():
        relative, path = header_of(name)
        if relative is None:
            continue
        kind = cpp_type(name, path)
        if kind is None:
            continue
        simple = name.rsplit(".", 1)[1]
        checks = []
        for member, value in members:
            count = sum(values[member].values())
            usual = values[member].most_common(1)[0][0]
            if shared_once and count >= SHARED and value == usual and simple not in ASKED:
                continue
            checks.append((member, value))
        package = name.rsplit(".", 1)[0].split(".")[-1]
        group = "Controls" + ("AToM" if simple[0] <= "M" else "NToZ") if package in ("control", "cell") else "Graphics"
        groups.setdefault(group, []).append((simple, relative, kind, checks))
    total = 0
    for group, entries in groups.items():
        out = ["// SPDX-License-Identifier: MIT",
               "// Written by tools/gen_defaults_test.py from tests/data/%s: %s," % (data, note),
               "// next to JavaFX 21. Do not edit; the differences that are meant are in %sKnown.cpp." % prefix,
               '#include "GettersSupport.hpp"', ""]
        for relative in sorted({entry[1] for entry in entries}):
            out.append('#include "%s"' % relative)
        out += ["", "TEST_F(%s, %s)" % (fixture, group), "{"]
        for simple, relative, kind, checks in entries:
            out.append("    if (auto o = %s<%s>())" % (factory, kind))
            out.append("    {")
            for member, value in checks:
                capital = member[0].upper() + member[1:]
                escaped = value.replace("\\", "\\\\").replace('"', '\\"')
                out.append('        CNAUI_GETTER("%s %s", get%s, is%s, "%s");' % (simple, member, capital, capital, escaped))
                total += 1
            out.append("    }")
        out += ["    finish();", "}", ""]
        with open(os.path.join(ROOT, "tests", "unit", "%s%sTests.cpp" % (prefix, group)), "w", encoding="utf-8") as file:
            file.write("\n".join(out))
    print(prefix, "checks", total, "in", ", ".join(groups))


def main():
    generate("javafx-defaults.txt", "Getters", "GettersLikeJavaFX", "make", True, "what the getters of new objects tell")
    generate("javafx-styled.txt", "Styled", "StyledLikeJavaFX", "shown", False, "what nodes tell once they are in a scene and styled")


if __name__ == "__main__":
    main()
