#!/usr/bin/env python3
"""Claude Code hook (see .claude/settings.json): runs after the AI edits a file.

For a .c or .h file it applies clang-format and runs tools/check_style.py. Style problems are
printed on stderr with exit code 2, so the assistant sees them and fixes them.
Other files are ignored.
"""
import json
import os
import subprocess
import sys


def main():
    try:
        event = json.load(sys.stdin)
    except ValueError:
        return 0
    tool_input = event.get('tool_input', {})
    path = tool_input.get('file_path', '')
    if not path.endswith(('.c', '.h')) or not os.path.isfile(path):
        return 0

    project = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    subprocess.run(['clang-format', '-i', path], cwd=project, check=False)

    checker = os.path.join(project, 'tools', 'check_style.py')
    result = subprocess.run([sys.executable, checker, path],
                            cwd=project, capture_output=True, text=True, check=False)
    if result.returncode != 0:
        sys.stderr.write(result.stdout)
        sys.stderr.write('Fix these problems: the rules are in CODING_STYLE.md.\n')
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
