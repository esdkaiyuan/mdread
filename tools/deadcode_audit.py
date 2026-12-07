#!/usr/bin/env python3
"""Finds code in this repository that nothing refers to.

Every table below answers one question: is this thing used? The answer is
always "somewhere else in the repository", never "somewhere else in the
project", because a public member of the core library is used by the tests
and by the app and by the mobile head, and only the whole tree can say
whether it has a caller.

The script reports; it never edits. A finding is a question to answer by
reading the code, not a verdict.
"""

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

SKIP_DIRS = {"obj", "bin", ".git", ".workbuddy", "legacy", "out", "node_modules"}

# Things that have no caller by design. A platform entry point is asked for by
# the operating system, not by code, and a test method is asked for by the
# test runner. Neither is dead code; both would look like it to a scanner.
KNOWN_ENTRY_POINTS = {
    "Main",
    "MainActivity",
    "Application",
    "Configure",
    "BuildAvaloniaApp",
}


def source_files() -> list[pathlib.Path]:
    files = []
    for base in ("src", "tests", "tools"):
        for pattern in ("*.cs", "*.axaml", "*.py", "*.xaml"):
            files.extend((ROOT / base).rglob(pattern))
    return [p for p in files if not any(part in SKIP_DIRS for part in p.parts)]


CS = [p for p in source_files() if p.suffix == ".cs"]
AXAML = [p for p in source_files() if p.suffix == ".axaml"]

TEXT = {p: p.read_text(encoding="utf-8", errors="replace") for p in CS + AXAML}

# The whole repository, for counting references.
ALL_CODE = "\n".join(TEXT[p] for p in CS)
ALL_AXAML = "\n".join(TEXT[p] for p in AXAML)
ALL_TEXT = ALL_CODE + "\n" + ALL_AXAML


def strip_comments_and_strings(text: str) -> str:
    """Removes comments and string literals so a mention inside them does not
    count as a use."""
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r'@"(?:[^"]|"")*"', '""', text)
    text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
    return text


def strip_comments_only(text: str) -> str:
    """Removes comments but keeps string literals.

    Some code puts its payload in a string — a PDF writer builds its page
    objects that way — so a method that only appears inside a string is still
    called. Stripping the strings hides those calls.
    """
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return text


CODE_ONLY = {p: strip_comments_and_strings(t) for p, t in TEXT.items()}
CODE_NO_STRINGS = {p: strip_comments_only(t) for p, t in TEXT.items()}


def report(title: str, lines: list[str]) -> None:
    if not lines:
        return
    print(f"\n=== {title} ({len(lines)}) ===")
    for line in lines:
        print("  " + line)


def is_production(path: pathlib.Path) -> bool:
    """Test code is driven by a runner, not by a caller, so a test method has
    no caller by design. Only production code is audited for that. The
    development tools under tools/ are the same: their entry point is run from
    a command line."""
    parts = path.parts
    return "tests" not in parts and "tools" not in parts


def find_public_members():
    """A public or internal member declared in a type, and whether anything
    outside its own declaration mentions it."""
    decl = re.compile(
        r"^\s*(?:public|internal)\s+"
        r"(?:(?:static|async|override|virtual|sealed|readonly|partial|new|const|abstract|extern|unsafe)\s+)*"
        r"(?:[\w<>?\[\],\.\s]+?)\s+(\w+)\s*(?:\(|=>|\{|;)",
        re.M,
    )
    findings = []
    for path in CS:
        if not is_production(path):
            continue
        text = CODE_ONLY[path]
        rel = path.relative_to(ROOT)
        for match in decl.finditer(text):
            name = match.group(1)
            if name in {
                "get", "set", "if", "for", "foreach", "while", "return", "new",
                "class", "record", "struct", "enum", "interface", "value",
            } or name in KNOWN_ENTRY_POINTS:
                continue
            # A declaration itself counts as one mention.
            uses = len(re.findall(r"\b" + re.escape(name) + r"\b", ALL_TEXT))
            if uses <= 1:
                findings.append(f"{rel}: {name}")
    return findings


def find_unused_public_members():
    """A public member that nothing outside its own file mentions — the
    stronger claim, and the one worth acting on.

    A member can be alive without being called by name: it may be the target
    of a delegate, an override, an interface implementation, or a member of a
    public API that the tests drive through the type rather than through the
    member. Each of those counts as a use.
    """
    decl = re.compile(
        r"^\s*public\s+"
        r"(?:(?:static|async|override|virtual|sealed|readonly|partial|new|const|abstract|extern|unsafe)\s+)*"
        r"(?:[\w<>?\[\],\.\s]+?)\s+(\w+)\s*(?:\(|=>|\{|;)",
        re.M,
    )
    findings = []
    for path in CS:
        if not is_production(path):
            continue
        text = CODE_ONLY[path]
        rel = path.relative_to(ROOT)
        own = TEXT[path]
        for match in decl.finditer(text):
            name = match.group(1)
            if name in {
                "get", "set", "if", "for", "foreach", "while", "return", "new",
                "class", "record", "struct", "enum", "interface", "value",
                "Main", "ToString", "Equals", "GetHashCode", "Dispose",
            } or name in KNOWN_ENTRY_POINTS:
                continue
            # Anywhere in the repository other than this file.
            elsewhere = 0
            for other, body in TEXT.items():
                if other == path:
                    continue
                elsewhere += len(re.findall(r"\b" + re.escape(name) + r"\b", body))
            if elsewhere:
                continue
            # A delegate target, an override, or an interface implementation
            # inside this same file still counts as a use.
            same_file = len(re.findall(r"\b" + re.escape(name) + r"\b", own))
            if same_file > 1:
                continue
            # A property or field may be read through a name that is also
            # spelled in another file's string; the count above already
            # covers that.
            findings.append(f"{rel}: {name}")
    return findings


def find_private_members():
    """A private member used only in the line that declares it."""
    decl = re.compile(
        r"^\s*private\s+"
        r"(?:(?:static|async|override|virtual|sealed|readonly|const|new|unsafe)\s+)*"
        r"(?:[\w<>?\[\],\.\s]+?)\s+(\w+)\s*(?:\(|=>|\{|;)",
        re.M,
    )
    findings = []
    for path in CS:
        if not is_production(path):
            continue
        text = CODE_NO_STRINGS[path]
        rel = path.relative_to(ROOT)
        for match in decl.finditer(text):
            name = match.group(1)
            if name in {"get", "set", "if", "for", "return", "new"}:
                continue
            # A mention inside a string counts: a PDF writer calls its own
            # helpers from inside the page objects it builds.
            uses = len(re.findall(r"\b" + re.escape(name) + r"\b", text))
            if uses <= 1:
                findings.append(f"{rel}: {name}")
    return findings


def find_unused_usings():
    """A using directive whose namespace is never mentioned in the file."""
    findings = []
    for path in CS:
        text = TEXT[path]
        body = CODE_ONLY[path]
        for match in re.finditer(r"^using\s+([\w\.]+)\s*;", text, re.M):
            namespace = match.group(1)
            leaf = namespace.split(".")[-1]
            if leaf in {"_", "GlobalUsings"}:
                continue
            # The namespace may be used through a type it contains.
            if re.search(r"\b" + re.escape(leaf) + r"\b", body):
                continue
            # Or through one of its types.
            if re.search(r"\b" + re.escape(leaf) + r"[\.\<]", body):
                continue
            findings.append(f"{path.relative_to(ROOT)}: using {namespace}")
    return findings


def find_unused_resource_keys():
    """A resource key defined in a dictionary and never looked up."""
    findings = []
    dictionaries = [
        p for p in AXAML
        if "Platform.axaml" not in p.name
    ]
    for path in dictionaries:
        text = TEXT[path]
        rel = path.relative_to(ROOT)
        for match in re.finditer(r'x:Key="([^"]+)"', text):
            key = match.group(1)
            if key in {"Light", "Dark"}:
                continue
            # A lookup is a DynamicResource or StaticResource with this key,
            # or the key quoted in code.
            uses = len(re.findall(re.escape(key), ALL_TEXT))
            if uses <= 1:
                findings.append(f"{rel}: {key}")
    return findings


def find_unused_classes():
    """A type declared and never mentioned by name anywhere else."""
    findings = []
    for path in CS:
        if not is_production(path):
            continue
        text = CODE_ONLY[path]
        rel = path.relative_to(ROOT)
        for match in re.finditer(
            r"^\s*(?:public|internal|private|protected)?\s*"
            r"(?:(?:sealed|abstract|static|partial|record)\s+)*"
            r"(?:class|struct|record)\s+(\w+)",
            text,
            re.M,
        ):
            name = match.group(1)
            if name in KNOWN_ENTRY_POINTS:
                continue
            uses = len(re.findall(r"\b" + re.escape(name) + r"\b", ALL_TEXT))
            if uses <= 1:
                findings.append(f"{rel}: {name}")
    return findings


def find_unused_enum_members():
    """An enum member that nothing names."""
    findings = []
    for path in CS:
        if not is_production(path):
            continue
        text = CODE_ONLY[path]
        rel = path.relative_to(ROOT)
        for match in re.finditer(r"\benum\s+(\w+)[^{]*\{([^}]*)\}", text, re.S):
            enum_name = match.group(1)
            body = match.group(2)
            for member in re.findall(r"^\s*(\w+)\s*(?:=\s*[^,\n]+)?\s*,", body, re.M):
                if member in {"None"}:
                    continue
                uses = len(re.findall(r"\b" + re.escape(member) + r"\b", ALL_TEXT))
                if uses <= 1:
                    findings.append(f"{rel}: {enum_name}.{member}")
    return findings


def find_unused_xnames():
    """A named control in a XAML file that its code-behind never mentions."""
    findings = []
    for path in AXAML:
        text = TEXT[path]
        rel = path.relative_to(ROOT)
        code = path.with_suffix(".axaml.cs")
        body = CODE_ONLY.get(code, "")
        for match in re.finditer(r'x:Name="([^"]+)"', text):
            name = match.group(1)
            uses = len(re.findall(r"\b" + re.escape(name) + r"\b", body))
            if uses == 0:
                findings.append(f"{rel}: {name}")
    return findings


def find_unused_string_keys():
    """A string in a localization dictionary that nothing asks for."""
    findings = []
    for path in AXAML:
        if "Strings." not in path.name:
            continue
        text = TEXT[path]
        rel = path.relative_to(ROOT)
        for match in re.finditer(r'x:Key="([^"]+)"', text):
            key = match.group(1)
            uses = len(re.findall(re.escape(key), ALL_TEXT))
            if uses <= 1:
                findings.append(f"{rel}: {key}")
    return findings


def find_unused_styles():
    """A style class that no control applies."""
    findings = []
    style_files = [p for p in AXAML if p.parent.name == "Styles"]
    for path in style_files:
        text = TEXT[path]
        rel = path.relative_to(ROOT)
        classes = set()
        for selector in re.findall(r'Selector="([^"]+)"', text):
            for part in selector.split(","):
                match = re.search(r"\.([\w\-]+)", part.strip())
                if match:
                    classes.add(match.group(1))
        for cls in sorted(classes):
            patterns = [
                r'Classes\s*=\s*\{[^}]*?"%s"' % re.escape(cls),
                r'Classes\s*=\s*"[^"]*\b%s\b[^"]*"' % re.escape(cls),
                r'Classes\.Add\(\s*"%s"' % re.escape(cls),
                r'Classes\.Set\(\s*"%s"' % re.escape(cls),
            ]
            count = sum(len(re.findall(p, ALL_TEXT)) for p in patterns)
            if count == 0:
                findings.append(f"{rel}: .{cls}")
    return findings


def find_unreachable_switch_cases():
    """A case in a switch on an enum that the enum has no member for."""
    findings = []
    for path in CS:
        text = CODE_ONLY[path]
        rel = path.relative_to(ROOT)
        # Enum members that exist.
        members = set()
        for match in re.finditer(r"\benum\s+(\w+)[^{]*\{([^}]*)\}", text, re.S):
            for member in re.findall(r"^\s*(\w+)\s*(?:=|,|$)", match.group(2), re.M):
                members.add(member)
        if not members:
            continue
        for match in re.finditer(r"case\s+([A-Za-z_]\w*)\s*:", text):
            name = match.group(1)
            if name in {"default", "null"}:
                continue
            if name in members:
                continue
            # Could belong to another enum in another file; only report if the
            # name is unknown everywhere.
            if len(re.findall(r"\b" + re.escape(name) + r"\b", ALL_TEXT)) <= 1:
                findings.append(f"{rel}: case {name}")
    return findings


def find_empty_methods():
    """A method with an empty body — usually a hook that never got wired."""
    findings = []
    for path in CS:
        if not is_production(path):
            continue
        text = CODE_ONLY[path]
        rel = path.relative_to(ROOT)
        for match in re.finditer(
            r"(?:public|private|protected|internal)[^;\n]*\)\s*\{\s*\}", text
        ):
            snippet = match.group(0).strip().replace("\n", " ")
            snippet = re.sub(r"\s+", " ", snippet)
            if len(snippet) > 130:
                snippet = snippet[:127] + "..."
            # A constructor that only hands its arguments to the base class is
            # how a platform type is declared, not an empty method.
            if "base(" in snippet or "javaReference" in snippet:
                continue
            findings.append(f"{rel}: {snippet}")
    return findings


def find_unused_fields():
    """A field that is written but never read.

    A field that is only assigned is dead, but a field that is also *called* —
    a cancellation token, say — is alive even though nothing reads its value.
    So this counts a use that is not a plain assignment.
    """
    findings = []
    for path in CS:
        if not is_production(path):
            continue
        text = CODE_NO_STRINGS[path]
        rel = path.relative_to(ROOT)
        for match in re.finditer(
            r"^\s*private\s+(?:(?:static|readonly|const|volatile)\s+)*"
            r"(?:[\w<>?\[\],\.]+)\s+(\w+)\s*(?:=|;)",
            text,
            re.M,
        ):
            name = match.group(1)
            # Any mention that is not an assignment counts as a use.
            uses = len(re.findall(r"\b" + re.escape(name) + r"\b", text)) - 1
            if uses <= 0:
                findings.append(f"{rel}: {name}")
    return findings


def main() -> int:
    print("Dead code audit")
    print("=" * 60)

    report("public members with no mention anywhere", find_public_members())
    report("public members no other file mentions", find_unused_public_members())
    report("private members used only by their declaration", find_private_members())
    report("types nothing names", find_unused_classes())
    report("enum members nothing names", find_unused_enum_members())
    report("fields assigned but never read", find_unused_fields())
    report("named controls the code-behind never mentions", find_unused_xnames())
    report("resource keys nothing looks up", find_unused_resource_keys())
    report("string keys nothing asks for", find_unused_string_keys())
    report("style classes nothing applies", find_unused_styles())
    report("using directives the file never needs", find_unused_usings())
    report("switch cases with no matching member", find_unreachable_switch_cases())
    report("methods with an empty body", find_empty_methods())

    print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
