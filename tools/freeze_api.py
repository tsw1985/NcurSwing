#!/usr/bin/env python3
"""Freezes the public API of NcurSwing into a test (see "Compatibility" in README.md).

    python3 tools/freeze_api.py          (or: make freeze-api)

writes tests/test_api_<major>_<minor>.c from the headers in include/. That test contains:

  - every public function declared again with its exact parameters: if someone changes a
    parameter or the return type, the test does not compile ("conflicting types");
  - the address of every function and public variable: if someone removes one, the test does
    not link;
  - every macro: a removed macro is an #error, a changed number is a _Static_assert, a changed
    text or decimal value is a failed check.

A snapshot is written once per minor version and never changed afterwards: the script refuses
to overwrite one. Versions 1.0, 1.1, 1.2... each keep their own file, and all of them must keep
passing for the whole life of the major version.
"""
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEADERS = ['include/nswing.h', 'include/nswing_ext.h', 'include/nswing_test.h']
SKIPPED_MACROS = {'NSWING_H', 'NSWING_EXT_H', 'NSWING_TEST_H', 'NSWING_VERSION'}


def strip_comments(text):
    """Removes /* */ and // comments, keeping strings and line breaks."""
    result = []
    i = 0
    while i < len(text):
        if text.startswith('/*', i):
            end = text.index('*/', i + 2)
            result.append('\n' * text.count('\n', i, end))
            i = end + 2
        elif text.startswith('//', i):
            while i < len(text) and text[i] != '\n':
                i += 1
        elif text[i] in '"\'':
            quote = text[i]
            j = i + 1
            while text[j] != quote:
                if text[j] == '\\':
                    j += 1
                j += 1
            result.append(text[i:j + 1])
            i = j + 1
        else:
            result.append(text[i])
            i += 1
    return ''.join(result)


def read_header(path):
    """Returns (macros, function_like_macros, declarations) of one header."""
    text = strip_comments(open(os.path.join(ROOT, path)).read())
    text = text.replace('\\\n', ' ')
    macros = []
    function_macros = []
    code_lines = []
    inside_cplusplus = False
    for line in text.split('\n'):
        stripped = line.strip()
        if stripped.startswith('#ifdef __cplusplus'):
            inside_cplusplus = True
            continue
        if inside_cplusplus:
            if stripped.startswith('#endif'):
                inside_cplusplus = False
            continue
        if stripped.startswith('#'):
            match = re.match(r'#\s*define\s+(\w+)(\(?)', stripped)
            if match and match.group(1) not in SKIPPED_MACROS:
                if match.group(2):
                    function_macros.append(match.group(1))
                else:
                    macros.append(match.group(1))
            continue
        code_lines.append(line)
    return macros, function_macros, preprocessed_declarations(path)




def preprocessed_declarations(path):
    """The declarations of one header after the preprocessor (so the functions made by macros,
    such as jbutton_set_text, are frozen too). Inline functions become prototypes."""
    with tempfile.TemporaryDirectory() as directory:
        source = os.path.join(directory, 'header.c')
        with open(source, 'w') as output:
            # always through the main headers: nswing_ext.h uses macros of nswing.h
            output.write('#include <nswing.h>\n#include <nswing_test.h>\n')
        result = subprocess.run(['cc', '-E', '-std=c11', '-D_XOPEN_SOURCE=700',
                                 '-D_DEFAULT_SOURCE', '-Iinclude', source], cwd=ROOT,
                                capture_output=True, text=True, check=True)
    wanted = os.path.join(ROOT, path)
    keep = False
    code = []
    for line in result.stdout.split('\n'):
        marker = re.match(r'# \d+ "([^"]+)"', line)
        if marker:
            keep = os.path.normpath(os.path.join(ROOT, marker.group(1))) == wanted
            continue
        if keep:
            code.append(line)
    statements = []
    depth = 0
    current = []
    for character in '\n'.join(code):
        if character == ';' and depth == 0:
            statements.append(' '.join(''.join(current).split()))
            current = []
            continue
        current.append(character)
        if character in '{(':
            depth += 1
        elif character in '})':
            depth -= 1
            text = ''.join(current).strip()
            if character == '}' and depth == 0 and not re.match(r'(typedef|struct|enum|union)\b',
                                                                 text):
                prototype = text[:text.index('{')]
                statements.append(' '.join(prototype.split()))
                current = []
    declarations = []
    for statement in statements:
        if not statement or statement.startswith('typedef') or '{' in statement:
            continue
        if re.match(r'(struct|enum|union) \w+$', statement):
            continue  # forward declaration of a struct
        name = declared_name(statement)
        if name:
            declarations.append((name, statement))
    return declarations


def declared_name(statement):
    if '(' in statement:
        match = re.search(r'(\w+)\s*\(', statement)
        if match:
            return match.group(1)
        return None
    match = re.search(r'(\w+)\s*(\[[^\]]*\])?\s*$', statement)
    if match:
        return match.group(1)
    return None


def macro_kinds(macros):
    """Compiles a small program that prints the type and value of every object-like macro."""
    lines = ['#include <stdio.h>', '#include <nswing.h>', '#include <nswing_ext.h>',
             '#include <nswing_test.h>',
             '#define KIND(x) _Generic((x), float: 1, double: 1, long double: 1, char *: 2, '
             'const char *: 2, int: 3, unsigned: 3, long: 3, unsigned long: 3, long long: 3, '
             'unsigned long long: 3, char: 3, short: 3, unsigned short: 3, unsigned char: 3, '
             'signed char: 3, _Bool: 3, default: 0)',
             'int main(void) {']
    for name in macros:
        lines.append(f'    printf("%s %d\\n", "{name}", KIND({name}));')
    lines.append('    return 0;\n}')
    with tempfile.TemporaryDirectory() as directory:
        source = os.path.join(directory, 'kinds.c')
        program = os.path.join(directory, 'kinds')
        with open(source, 'w') as output:
            output.write('\n'.join(lines))
        subprocess.run(['cc', '-std=c11', '-D_XOPEN_SOURCE=700', '-D_DEFAULT_SOURCE',
                        '-Iinclude', source, '-o', program, 'build/libnswing.a', '-lncursesw',
                        '-lpthread', '-lm'], cwd=ROOT, check=True)
        result = subprocess.run([program], capture_output=True, text=True, check=True)
    kinds = {}
    for line in result.stdout.split('\n'):
        if line:
            name, kind = line.split()
            kinds[name] = int(kind)
    return kinds


def macro_values(macros, kinds):
    """Values of the numbers, decimals and texts, printed by a second small program."""
    lines = ['#include <stdio.h>', '#include <nswing.h>', '#include <nswing_ext.h>',
             '#include <nswing_test.h>', 'int main(void) {']
    for name in macros:
        if kinds[name] == 1:
            lines.append(f'    printf("{name} %.9g\\n", (double)({name}));')
        elif kinds[name] == 3:
            lines.append(f'    printf("{name} %lld\\n", (long long)({name}));')
    lines.append('    return 0;\n}')
    with tempfile.TemporaryDirectory() as directory:
        source = os.path.join(directory, 'values.c')
        program = os.path.join(directory, 'values')
        with open(source, 'w') as output:
            output.write('\n'.join(lines))
        subprocess.run(['cc', '-std=c11', '-D_XOPEN_SOURCE=700', '-D_DEFAULT_SOURCE',
                        '-Iinclude', source, '-o', program, 'build/libnswing.a', '-lncursesw',
                        '-lpthread', '-lm'], cwd=ROOT, check=True)
        result = subprocess.run([program], capture_output=True, text=True, check=True)
    values = {}
    for line in result.stdout.split('\n'):
        if line:
            name, value = line.split()
            values[name] = value
    return values


def is_constant_expression(name):
    """True when the macro can go in a _Static_assert (no function call inside)."""
    with tempfile.TemporaryDirectory() as directory:
        source = os.path.join(directory, 'constant.c')
        with open(source, 'w') as output:
            output.write('#include <nswing.h>\n#include <nswing_ext.h>\n'
                         '#include <nswing_test.h>\n'
                         f'_Static_assert(({name}) == ({name}), "constant");\n')
        result = subprocess.run(['cc', '-std=c11', '-D_XOPEN_SOURCE=700', '-D_DEFAULT_SOURCE',
                                 '-Iinclude', '-fsyntax-only', source], cwd=ROOT,
                                capture_output=True)
    return result.returncode == 0


def main():
    version = None
    for line in open(os.path.join(ROOT, 'include/nswing.h')):
        match = re.match(r'#define NSWING_VERSION "(\d+)\.(\d+)\.\d+"', line)
        if match:
            version = (match.group(1), match.group(2))
    if version is None:
        sys.exit('NSWING_VERSION not found in include/nswing.h')
    target = os.path.join(ROOT, f'tests/test_api_{version[0]}_{version[1]}.c')
    if os.path.exists(target):
        sys.exit(f'{os.path.relpath(target, ROOT)} already exists. A snapshot is never changed: '
                 'if it fails, the change broke compatibility (see README.md).')
    if not os.path.exists(os.path.join(ROOT, 'build/libnswing.a')):
        sys.exit('build the library first (make lib)')

    macros = []
    function_macros = []
    declarations = []
    for header in HEADERS:
        header_macros, header_function_macros, header_declarations = read_header(header)
        macros += header_macros
        function_macros += header_function_macros
        declarations += header_declarations

    kinds = macro_kinds(macros)
    values = macro_values(macros, kinds)
    functions = [(name, text) for name, text in declarations if '(' in text]
    variables = [(name, text) for name, text in declarations if '(' not in text]

    out = []
    out.append(f'/* The public API of NcurSwing {version[0]}.{version[1]}, frozen.')
    out.append(' *')
    out.append(' * GENERATED by tools/freeze_api.py when this version was released. NEVER edit it')
    out.append(' * to make it pass: if it fails, a change broke programs written for this version.')
    out.append(' * Undo that change, and add a new function instead (see "Compatibility" in')
    out.append(' * README.md). */')
    out.append('#include "check.h"')
    out.append('#include <nswing_ext.h>')
    out.append('')
    out.append('/* 1. Every public function with its exact types: a change does not compile. */')
    for name, text in functions:
        out.append(text + ';')
    for name, text in variables:
        out.append(text + ';')
    out.append('')
    out.append('/* 2. Every macro still exists. */')
    for name in function_macros + macros:
        out.append(f'#ifndef {name}')
        out.append(f'#error "{name} was removed from the public API"')
        out.append('#endif')
    out.append('')
    out.append('/* 3. Every number keeps its value. */')
    runtime_numbers = []
    for name in macros:
        if kinds[name] == 3:
            if is_constant_expression(name):
                out.append(f'_Static_assert(({name}) == {values[name]}, '
                           f'"{name} changed its value");')
            else:
                runtime_numbers.append(name)
    out.append('')
    out.append('/* 4. Every function and public variable still exists (the linker checks it). */')
    out.append('typedef void (*AnyFunction)(void);')
    out.append('static const AnyFunction public_functions[] = {')
    for name, text in functions:
        out.append(f'    (AnyFunction){name},')
    out.append('};')
    out.append('static const void *const public_variables[] = {')
    for name, text in variables:
        out.append(f'    {name},')
    out.append('};')
    out.append('')
    out.append('static void test_everything_is_there(void) {')
    out.append(f'    CHECK_INT(sizeof public_functions / sizeof public_functions[0], '
               f'{len(functions)});')
    out.append('    for (size_t i = 0; i < sizeof public_variables / sizeof public_variables[0]; '
               'i++) {')
    out.append('        CHECK(public_variables[i] != NULL);')
    out.append('    }')
    out.append('}')
    out.append('')
    out.append('/* 5. Decimal values and texts. */')
    out.append('static void test_values(void) {')
    for name in macros:
        if kinds[name] == 1:
            out.append(f'    CHECK((double)({name}) == {values[name]});')
    for name in runtime_numbers:
        out.append(f'    CHECK_INT({name}, {values[name]});')
    out.append('}')
    out.append('')
    out.append('int main(void) {')
    out.append('    RUN(test_everything_is_there);')
    out.append('    RUN(test_values);')
    out.append('    return TEST_REPORT();')
    out.append('}')
    with open(target, 'w') as output:
        output.write('\n'.join(out) + '\n')
    subprocess.run(['clang-format', '-i', target], cwd=ROOT, check=True)
    print(f'{os.path.relpath(target, ROOT)}: {len(functions)} functions, {len(variables)} '
          f'variables, {len(macros) + len(function_macros)} macros')


if __name__ == '__main__':
    main()
