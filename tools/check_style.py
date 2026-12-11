#!/usr/bin/env python3
"""Checks the NcurSwing rules that clang-format cannot apply (see CODING_STYLE.md).

    python3 tools/check_style.py FILE...      (or: make check-style)

Prints "file:line: [rule] message" for every problem and exits with 1 if there is any.
Rules:
    ternary         the "?:" operator is not allowed: use if / else
    literal         compound literals "(Type){...}" are not allowed: declare a variable
    declarations    one declaration per line: "int a; int b;", not "int a, b;"
    chained         one assignment per statement: "a = 0; b = 0;", not "a = b = 0;"
    condition       no assignment inside if / while conditions
    increment       ++ and -- only as a statement of their own ("i++;") or in a for header
    goto            goto is not allowed
    positional      structs of listeners, events, filters and model functions use ".field ="
"""
import re
import sys

KEYWORDS = {
    'return', 'else', 'case', 'goto', 'typedef', 'do', 'if', 'while', 'for', 'switch',
    'break', 'continue', 'sizeof', 'default',
}
DECLARATION_START = re.compile(
    r'^(?:(?:static|const|unsigned|signed|volatile|register|extern|struct|enum|union)\s+)*'
    r'[A-Za-z_]\w*\s+\**\s*[A-Za-z_]\w*')
CHAINED = re.compile(r'^\s*[\w\->.\[\]*]+ = [\w\->.\[\]*]+ = ')
LITERAL = re.compile(r'\(\s*(?:struct\s+)?[A-Z]\w*\s*\)\s*\{')
POSITIONAL = re.compile(r'\b[A-Z]\w*(?:Fns|Event|Listener|Filter)\s+\**\w+\s*=\s*\{\s*[A-Za-z_&(]')
# structs the program fills and the library copies: their unnamed fields (reserved[] too)
# must be zero, so they are always declared with "= {...}" (or "= function()")
# (only in programs: inside the library these names are struct members, filled by copying)
UNINITIALIZED_LISTENER = re.compile(
    r'^\s+(?:const\s+)?(?:KeyListener|MouseListener|FocusListener|DocumentListener|'
    r'WindowListener|MouseMotionListener|CellEditorListener|ListModelFns|TableModelFns|'
    r'TreeModelFns|CellEditorFns|DocumentFilter)\s+\w+\s*;')
ASSIGNMENT = re.compile(r'(?<![=!<>+\-*/%&|^])=(?!=)')
INCREMENT_STATEMENT = re.compile(r'^\s*(?:\+\+|--)?[^=,;?]+?(?:\+\+|--)?;\s*$')


def blank_comments_and_strings(source):
    """The same text with comments and string/char literals replaced by spaces.

    Line breaks are kept, so line numbers do not change."""
    result = []
    i = 0
    n = len(source)
    while i < n:
        if source.startswith('//', i):
            end = source.find('\n', i)
            if end < 0:
                end = n
            result.append(' ' * (end - i))
            i = end
        elif source.startswith('/*', i):
            end = source.find('*/', i + 2)
            if end < 0:
                end = n
            else:
                end = end + 2
            for ch in source[i:end]:
                if ch == '\n':
                    result.append('\n')
                else:
                    result.append(' ')
            i = end
        elif source[i] == '"' or source[i] == "'":
            quote = source[i]
            j = i + 1
            while j < n and source[j] != quote and source[j] != '\n':
                if source[j] == '\\':
                    j += 1
                j += 1
            result.append(quote)
            result.append(' ' * (j - i - 1))
            if j < n and source[j] == quote:
                result.append(quote)
                j += 1
            i = j
        else:
            result.append(source[i])
            i += 1
    return ''.join(result)


def has_top_level_comma(line):
    """True when the line has a comma outside (), [] and {}."""
    depth = 0
    for ch in line:
        if ch in '([{':
            depth += 1
        elif ch in ')]}':
            depth -= 1
        elif ch == ',' and depth == 0:
            return True
    return False


def condition_text(line):
    """The text between the parentheses of "if (...)" or "while (...)" on this line, or None."""
    match = re.search(r'\b(?:if|while)\s*\(', line)
    if match is None:
        return None
    start = match.end()
    depth = 1
    i = start
    while i < len(line) and depth > 0:
        if line[i] == '(':
            depth += 1
        elif line[i] == ')':
            depth -= 1
        i += 1
    return line[start:i - 1]


def check_file(path):
    problems = []
    source = open(path, encoding='utf-8').read()
    code_lines = blank_comments_and_strings(source).split('\n')
    in_macro = False
    for number, line in enumerate(code_lines, start=1):
        stripped = line.strip()
        is_directive = in_macro or stripped.startswith('#')
        in_macro = is_directive and line.rstrip().endswith('\\')

        def report(rule, message):
            problems.append(f'{path}:{number}: [{rule}] {message}')

        if '?' in line:
            report('ternary', 'use if / else instead of "?:"')
        if LITERAL.search(line):
            report('literal', 'declare a named variable instead of "(Type){...}"')
        if re.search(r'\bgoto\b', line):
            report('goto', 'goto is not allowed')
        if POSITIONAL.search(line):
            report('positional', 'name each field: {.field = value, ...}')
        if is_directive:
            continue

        first_word = re.match(r'[A-Za-z_]\w*', stripped)
        if (first_word is not None and first_word.group(0) not in KEYWORDS
                and DECLARATION_START.match(stripped) and has_top_level_comma(stripped)
                and ';' in stripped):
            report('declarations', 'one declaration per line')
        if UNINITIALIZED_LISTENER.match(line) and not path.startswith('src/'):
            report('zeroed', 'start it at zero: "= {.field = value}" or "= {0}"')
        if CHAINED.match(line):
            report('chained', 'one assignment per statement')

        condition = condition_text(line)
        if condition is not None and ASSIGNMENT.search(condition):
            report('condition', 'do the assignment before the if / while')

        if '++' in line or '--' in line:
            previous = ' '.join(code_lines[max(0, number - 3):number])
            in_for_header = re.search(r'\bfor\s*\(', previous) is not None
            if not in_for_header and not INCREMENT_STATEMENT.match(line):
                report('increment', 'write "x++;" on its own line')
    return problems


def main():
    files = sys.argv[1:]
    if not files:
        print(__doc__)
        return 2
    problems = []
    for path in files:
        problems += check_file(path)
    for problem in problems:
        print(problem)
    if problems:
        print(f'{len(problems)} style problem(s). The rules are in CODING_STYLE.md.')
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
