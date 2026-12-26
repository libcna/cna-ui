#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compares the names of CNAUI's public API with those of JavaFX.

Only names are compared, taken from the class files with javap (part of the JDK); no JavaFX source
is read. The result is docs/api-compatibility/javafx-compatibility.md.

usage: tools/api_compat.py <directory with the OpenJFX jars> [--missing CLASS | --arity CLASS | --json FILE]

--arity lists methods and constructors that exist by name, but not with every number of parameters.
--json writes, for each class that CNAUI has, its status and the JavaFX members that CNAUI has by name
(tools/samples_coverage.py reads it).
"""
import json
import collections
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RULES = os.path.join(ROOT, "tools", "api_compat_rules.txt")
OUTPUT = os.path.join(ROOT, "docs", "api-compatibility", "javafx-compatibility.md")
MODULES = ["base", "graphics", "controls", "application", "fxml", "media"]
# Members every Java object has, and names that exist only because of the Java language.
IGNORED = {"toString", "equals", "hashCode", "clone", "finalize", "valueOf", "values", "compareTo", "iterator"}


# (class, member) -> {(fewest, most) parameters}; constructors have the name of the class.
java_arity = collections.defaultdict(set)
cpp_arity = collections.defaultdict(set)
MANY = 99


def java_parameters(line):
    text = line[line.index("(") + 1:line.rindex(")")]
    while "<" in text:
        text, changed = re.subn(r"<[^<>]*>", "", text)
        if not changed:
            break
    names = [p.strip() for p in text.split(",") if p.strip()]
    return (len(names) - 1, MANY) if names and names[-1].endswith("...") else (len(names), len(names))


def cpp_parameters(tokens):
    """The tokens after the opening parenthesis."""
    depth, count, optional, something, many = 0, 0, 0, False, False
    default = False
    for i, word in enumerate(tokens):
        if depth == 0 and word in (")", ","):
            count += something
            optional += something and default
            something = default = False
            if word == ")":
                break
            continue
        something = something or word != "void" or tokens[i + 1] != ")"
        depth += word in "(<[{"
        depth -= word in ")>]}"
        default = default or (depth == 0 and word == "=")
        many = many or (word == "." and tokens[i:i + 3] == [".", ".", "."])
    return (count - 1 if many else count - optional, MANY if many else count)


def java_api(directory):
    """{'scene.control.Button': (kind, {member, ...})}"""
    jars = glob.glob(os.path.join(directory, "*.jar"))
    if not jars:
        sys.exit("no jars in " + directory)
    names = set()
    for jar in jars:
        for line in subprocess.run(["jar", "tf", jar], capture_output=True, text=True, check=True).stdout.split():
            if line.startswith("javafx/") and line.endswith(".class") and not re.search(r"\$\d|module-info|package-info", line):
                names.add(line[:-6].replace("/", "."))
    text = subprocess.run(["javap", "-protected", "-cp", ":".join(jars), *sorted(names)], capture_output=True, text=True, check=True).stdout
    api = {}
    current = None
    for line in text.splitlines():
        head = re.match(r"((?:\w+ )*)(class|interface|enum) (javafx\.[\w.$]+)", line)
        if head:
            current = None
            if "public" in head[1] or "protected" in head[1]:
                name = head[3][len("javafx."):].replace("$", ".")
                current = api[name] = ("enum" if "java.lang.Enum" in line else head[2], set())
            continue
        if current is None or not line.startswith("  "):
            continue
        if "(" in line:
            called = re.sub(r"<.*?>", "", line[:line.index("(")]).split()[-1].replace("$", ".")
            java_arity[name, called.rpartition(".")[2]].add(java_parameters(line))
        declaration = re.sub(r"<[^()]*>", "", line.strip().rstrip(";"))
        member = re.search(r"([\w.$]+)\(", declaration) or re.search(r"([\w$]+)$", declaration)
        if not member or "." in member[1] or "$" in member[1]:
            continue  # constructors have the full class name
        if member[1] not in IGNORED:
            current[1].add(member[1])
    return api


def headers():
    files = []
    for module in MODULES:
        base = os.path.join(ROOT, "modules", module, "include")
        for path in glob.glob(os.path.join(base, "CNAUI", "**", "*.hpp"), recursive=True):
            relative = os.path.relpath(path, base)
            if "/detail/" not in relative:
                files.append(relative)
    return sorted(files)


def cpp_api():
    """{'scene::control::Button': (bases, {member, ...})}, and names of the namespaces' functions."""
    source = "".join(f"#include <{name}>\n" for name in headers())
    command = ["g++", "-std=c++23", "-E", "-x", "c++", "-"]
    for module in MODULES:
        command.append("-I" + os.path.join(ROOT, "modules", module, "include"))
    text = subprocess.run(command, input=source, capture_output=True, text=True, check=True).stdout
    kept, own = [], False
    for line in text.splitlines():
        marker = re.match(r'# \d+ "([^"]*)"', line)
        if marker:
            own = "/CNAUI/" in marker[1]
        elif own:
            kept.append(line)
    text = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', '""', "\n".join(kept))
    tokens = re.findall(r"\w+|::|\S", text)
    classes, functions, aliases = {}, collections.defaultdict(set), {}
    stack = []  # (kind, name)
    statement = []

    def scope():
        return "::".join(name for _, name in stack if name)

    index = 0
    while index < len(tokens):
        token = tokens[index]
        kind = stack[-1][0] if stack else "namespace"
        if statement.count("(") > statement.count(")"):
            statement.append(token)  # with the braces of default arguments and lambdas
        elif token == "{":
            words = [w for w in statement]
            entry = ("block", "")
            if "namespace" in words and "(" not in words:
                entry = ("namespace", "".join(words[words.index("namespace") + 1:]))
            elif kind in ("namespace", "class") and "enum" in words and "(" not in words:
                rest = [w for w in words[words.index("enum") + 1:] if w not in ("class", "struct")]
                entry = ("enum", rest[0] if rest else "")
            elif kind in ("namespace", "class") and ("class" in words or "struct" in words):
                # skip template<class T>
                depth, at = 0, None
                for i, w in enumerate(words):
                    depth += w == "<"
                    depth -= w == ">"
                    if depth == 0 and w in ("class", "struct"):
                        at = i
                        break
                if at is not None and "(" not in words[:at]:
                    end = at + 2
                    while end + 1 < len(words) and words[end] == "::":  # defined outside of its class
                        end += 2
                    entry = ("class", "".join(words[at + 1:end]))
                    head = words[end:]
                    if ":" in head:
                        bases, depth, name = [], 0, []
                        for w in head[head.index(":") + 1:] + [","]:
                            depth += w == "<"
                            if depth == 0 and w == ",":
                                bases.append("".join(name))
                                name = []
                            elif depth == 0 and w not in ("public", "private", "protected", "virtual"):
                                name.append(w)
                            depth -= w == ">"
                    else:
                        bases = []
                    specialised = "<" in head[:head.index(":")] if ":" in head else "<" in head
            if entry[0] == "block" and kind in ("namespace", "class"):
                note(statement, kind, scope(), classes, functions, aliases)
                depth, index = 1, index + 1
                while depth:  # function bodies and initialisers are of no interest
                    depth += tokens[index] == "{"
                    depth -= tokens[index] == "}"
                    index += 1
                if kind == "class" and statement and ")" not in statement and index < len(tokens) and tokens[index] == ";":
                    index += 1
                # constructor initialisers: more than one brace group may follow
                while index < len(tokens) and tokens[index] in (",",) and kind == "class":
                    index += 1
                statement = []
                continue
            stack.append(entry)
            if entry[0] in ("class", "enum") and entry[1]:
                members = classes.setdefault(scope(), ([], set()))
                if entry[0] == "class" and not specialised:
                    members[0].extend(bases)
            statement = []
        elif token == "}":
            if stack[-1][0] == "enum":
                enumerator(statement, classes[scope()][1])
            if stack:
                stack.pop()
            statement = []
        elif kind == "enum" and token == ",":
            enumerator(statement, classes[scope()][1])
            statement = []
        elif token == ";":
            note(statement, kind, scope(), classes, functions, aliases)
            statement = []
        elif token == ":" and kind == "class" and statement and statement[-1] in ("public", "private", "protected"):
            statement = []
        else:
            statement.append(token)
        index += 1
    return classes, functions, aliases


def enumerator(statement, members):
    if statement and re.match(r"\w", statement[0]):
        members.add(statement[0])


def note(statement, kind, scope, classes, functions, aliases):
    """Remembers what a declaration declares."""
    if not statement or statement[0] in ("friend", "static_assert", "namespace"):
        return
    while "requires" in statement and statement[statement.index("requires") + 1:][:1] == ["("]:  # a constraint in parentheses is no parameter list
        start, level = statement.index("requires"), 0
        for end in range(start + 1, len(statement)):
            level += (statement[end] == "(") - (statement[end] == ")")
            if level == 0:
                break
        statement = statement[:start] + statement[end + 1:]
    if "requires" in statement and statement[0] == "template":
        at = end = statement.index("requires")
        depth = 0
        while end + 1 < len(statement):  # the clause ends where two names follow each other without an operator
            end += 1
            word, after = statement[end], statement[end + 1] if end + 1 < len(statement) else ""
            depth += word in ("(", "<")
            depth -= word in (")", ">")
            if depth == 0 and (word in (")", ">") or re.match(r"\w", word)) and after not in ("&", "|", "::", "<", "(", "="):
                break
        statement = statement[:at] + statement[end + 1:]
    if statement[0] == "template" and "using" in statement:
        statement = statement[statement.index("using"):]
    if statement[0] == "using":
        if "=" in statement:
            aliases[scope + "::" + statement[1]] = "".join(statement[3:]).removeprefix("typename")
        elif kind == "class":
            classes[scope][1].add(statement[-1])
            if len(statement) > 3 and statement[-1] == re.sub(r"<.*", "", "".join(statement[1:-2])).split("::")[-1]:
                cpp_arity[scope, scope.split("::")[-1]].add((0, MANY))  # inherited constructors
        elif "::" in statement:  # using event::Event;
            aliases.setdefault(scope + "::" + statement[-1], "".join(statement[1:]))
        return
    depth, name = 0, None
    for i, word in enumerate(statement):
        if word == "=" and depth == 0:
            break
        if word in "<[":
            depth += 1
        elif word in ">]":
            depth = max(0, depth - 1)
        elif depth == 0 and word == "(":
            break
        elif depth == 0 and word == "," and name and kind == "class":
            classes[scope][1].add(name)
        elif depth == 0 and re.match(r"[A-Za-z]\w*$", word):
            name = word
    if name is None:
        return
    if kind == "class":
        classes[scope][1].add(name)
        if i < len(statement) and statement[i] == "(" and "~" not in statement[:i]:
            cpp_arity[scope, name].add(cpp_parameters(statement[i + 1:]))
    elif kind == "namespace":
        functions[scope].add(name)


def rules():
    """Lines 'status | pattern | reason'; the pattern matches 'package.Class' or 'package.Class#member'."""
    result = []
    with open(RULES, encoding="utf-8") as file:
        for line in file:
            line = line.strip()
            if line and not line.startswith("#"):
                status, pattern, reason = (part.strip() for part in line.split(" | ", 2))
                result.append((status, re.compile(pattern + "$"), reason))
    return result


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    java = java_api(sys.argv[1])
    classes, functions, aliases = cpp_api()
    decided = rules()

    def members(name, seen=()):
        """Own and inherited members of a C++ class given by its full name."""
        if name in aliases and name not in classes:
            target = re.sub(r"<[^<>]*>", "", aliases[name])
            target = re.sub(r"<.*", "", target)
            return members(resolve(target, name.rsplit("::", 1)[0]), (*seen, name)) if name not in seen else set()
        if name not in classes or name in seen:
            return set()
        bases, own = classes[name]
        result = set(own)
        for base in bases:
            result |= members(resolve(base, name.rsplit("::", 1)[0]), (*seen, name))
        return result

    def arities(name, member, seen=()):
        """Numbers of parameters of a member and of what it hides, as hidden names are often made visible again."""
        if name in aliases and name not in classes:
            target = resolve(re.sub(r"<.*", "", aliases[name]), name.rsplit("::", 1)[0])
            if member == name.rsplit("::", 1)[-1]:
                member = target.rsplit("::", 1)[-1]
            return arities(target, member, (*seen, name)) if name not in seen else set()
        if name not in classes or name in seen:
            return set()
        result = set(cpp_arity.get((name, member), ()))
        for base in classes[name][0]:
            result |= arities(resolve(base, name.rsplit("::", 1)[0]), member, (*seen, name))
        return result

    def resolve(name, scope):
        # Table classes name their bases through a type list.
        name = name.removeprefix("::").replace("Types::Column", "cnaui::detail::ErasedColumn").removeprefix("cnaui::")
        while True:
            candidate = f"{scope}::{name}" if scope else name
            if candidate in classes or candidate in aliases:
                return candidate
            for base in classes[scope][0] if scope in classes else []:  # nested classes are inherited too
                inherited = resolve(f"{base}::{name}", scope.rpartition("::")[0])
                if inherited in classes or inherited in aliases:
                    return inherited
            if not scope:
                return name
            scope = scope.rpartition("::")[0]

    def rule(key):
        return next(((status, reason) for status, pattern, reason in decided if pattern.match(key)), None)

    def nested(name):
        """The class itself, or the one that its outer class inherits under this name."""
        outer, _, inner = name.rpartition("::")
        if name in classes or name in aliases or outer not in classes:
            return name
        return resolve(inner, outer) if resolve(inner, outer).startswith("cnaui::") else name

    packages = collections.defaultdict(list)
    own_headers, headerless = set(headers()), []  # an import of JavaFX becomes an #include of the same name
    totals = collections.Counter()
    found = wanted = 0
    present_members = {}
    json_output = sys.argv[3] if len(sys.argv) > 3 and sys.argv[2] == "--json" else None
    for name, (kind, java_members) in sorted(java.items()):
        cpp = nested("cnaui::" + name.replace(".", "::"))
        package = ".".join(p for p in name.split(".") if p[0].islower())
        known = cpp in classes or cpp in aliases
        verdict = rule(name)
        if known and "." not in name[len(package) + 1:] and f"CNAUI/{name.replace('.', '/')}.hpp" not in own_headers:
            headerless.append(name)
        if known:
            present = members(cpp).union(*(functions.get("::".join(cpp.split("::")[:i]), set()) for i in range(1, cpp.count("::") + 1))) if kind == "enum" else members(cpp)
            missing, notes = [], collections.OrderedDict()
            for member in sorted(java_members - present):
                reason = rule(name + "#" + member)
                if reason:
                    notes.setdefault(reason[1], []).append(member)
                else:
                    missing.append(member)
            wanted += len(java_members)
            found += len(java_members & present)
            status = "Partially implemented" if missing or notes else "Implemented"
            present_members[name] = {"kind": kind, "status": status, "members": sorted(java_members & present)}
            details = []
            if missing:
                details.append("missing: " + ", ".join(f"`{m}`" for m in missing))
            details += [", ".join(f"`{m}`" for m in names) + ": " + reason for reason, names in notes.items()]
            if verdict:
                details.append(verdict[1])
            if len(sys.argv) > 3 and not json_output and re.fullmatch(sys.argv[3], name):
                if sys.argv[2] == "--missing":
                    print(name, *missing)
                elif kind != "enum":
                    simple = name.rpartition(".")[2]
                    lacking = []
                    for (owner, member), counts in sorted(java_arity.items()):
                        if owner != name or (member not in present and member != simple) or rule(f"{name}#{member}()"):
                            continue
                        own = arities(cpp, member) or ({(0, 0)} if member == simple else {(0, MANY)})
                        for fewest, most in sorted(counts):
                            # Java's variable arguments may be none at all, and nobody misses that call.
                            if not any((b == MANY and a <= fewest + 1) if most == MANY else (a <= fewest and most <= b) for a, b in own):
                                lacking.append(f"{member}/{fewest}{'+' if most == MANY else ''}")
                    if lacking:
                        print(name, *lacking)
        else:
            status, reason = verdict or ("Planned", "")
            details = [reason] if reason else []
        totals[status] += 1
        packages[package].append((name[len(package) + 1:], status, "; ".join(details)))

    if headerless:
        print("no header of their own:", *headerless, file=sys.stderr)
    with open(OUTPUT, "w", encoding="utf-8") as out:
        out.write("# JavaFX compatibility\n\n")
        out.write("Generated by `tools/api_compat.py`; do not edit. The baseline is JavaFX 21. The script compares *names* of public and\n")
        out.write("protected members, including inherited ones on the CNAUI side. It cannot see different parameters or behaviour;\n")
        out.write("those are described in [differences.md](differences.md). “Implemented” here means that every name exists.\n\n")
        out.write("| Status | Classes |\n|---|---:|\n")
        for status, count in totals.most_common():
            out.write(f"| {status} | {count} |\n")
        out.write(f"\nOf the members of the classes that exist in CNAUI, {found} of {wanted} ({100 * found // max(wanted, 1)} %) exist by name.\n")
        for package, entries in sorted(packages.items()):
            done = sum(1 for e in entries if e[1].endswith("mplemented"))
            out.write(f"\n## javafx.{package} → cnaui::{package.replace('.', '::')} ({done} of {len(entries)})\n\n| Class | Status | Details |\n|---|---|---|\n")
            for name, status, details in entries:
                out.write(f"| {name} | {status} | {details} |\n")
    if json_output:
        with open(json_output, "w", encoding="utf-8") as out:
            json.dump(present_members, out, indent=1, sort_keys=True)
    if len(sys.argv) <= 3 or json_output:
        print(dict(totals), f"members {found}/{wanted}")


main()
