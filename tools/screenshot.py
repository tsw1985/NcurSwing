#!/usr/bin/env python3
"""Runs a demo inside tmux, presses keys, captures the screen with its colors and turns it into
a PNG through headless Chrome (used by "make screenshots", see tools/screenshots.sh).

usage: screenshot.py OUT.png COLS ROWS 'COMMAND' [KEY|text:TEXT|sleep:SECONDS ...]
Needs tmux and google-chrome (or chromium). SHOT_TITLE sets the window title, SHOT_TERM the
terminal type (default tmux-256color). The folder of the project and the home folder are
replaced by /home/user/ncurswing in the picture, so no personal path is published.
Keys use tmux names: Tab, Down, Enter, Escape, F10, M-f (Alt+f), C-q, or literal text."""
import html
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

out, cols, rows, command = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
keys = sys.argv[5:]
term = os.environ.get('SHOT_TERM', 'tmux-256color')
title = os.environ.get('SHOT_TITLE', command.split('/')[-1])

TMUX = ['tmux', '-L', 'shots', '-f', '/dev/null']
subprocess.run(TMUX + ['kill-server'], capture_output=True)
subprocess.run(TMUX + ['new-session', '-d', '-x', str(cols), '-y', str(rows), '-s', 'demo',
                       '-e', 'LANG=C.UTF-8', '-e', 'TERM=' + term,
                       'sleep 0.3; exec ' + command, ';',
                       'set', '-g', 'default-terminal', term], check=True)
time.sleep(1.5)
for key in keys:
    if key.startswith('sleep:'):
        time.sleep(float(key[6:]))
        continue
    if key.startswith('text:'):
        subprocess.run(TMUX + ['send-keys', '-t', 'demo', '-l', key[5:]], check=True)
    else:
        subprocess.run(TMUX + ['send-keys', '-t', 'demo', key], check=True)
    time.sleep(0.35)
time.sleep(0.8)
screen = subprocess.run(TMUX + ['capture-pane', '-p', '-e', '-t', 'demo'], capture_output=True,
                        text=True, check=True).stdout
subprocess.run(TMUX + ['kill-server'], capture_output=True)
# hide the real folder of the project (it contains the user name)
def hide_folder(match):
    return '/home/user/ncurswing'[:len(match.group(0))].ljust(len(match.group(0)))


screen = re.sub(re.escape(os.path.dirname(os.getcwd())) + r'/[\w.\-]*', hide_folder, screen)
screen = re.sub(re.escape(os.path.expanduser('~')) + r'[\w./\-]*', hide_folder, screen)

# ---- colors: a calm dark theme for the 16 basic colors, the xterm table for the rest ----
BASIC = ['#2e3436', '#cc0000', '#4e9a06', '#c4a000', '#3465a4', '#75507b', '#06989a', '#d3d7cf',
         '#555753', '#ef2929', '#8ae234', '#fce94f', '#729fcf', '#ad7fa8', '#34e2e2', '#eeeeec']
DEFAULT_FG = '#d4d4d4'
DEFAULT_BG = '#1d1f21'


def color256(n):
    if n < 16:
        return BASIC[n]
    if n < 232:
        n -= 16
        steps = [0, 95, 135, 175, 215, 255]
        return '#%02x%02x%02x' % (steps[n // 36], steps[(n // 6) % 6], steps[n % 6])
    level = 8 + (n - 232) * 10
    return '#%02x%02x%02x' % (level, level, level)


# tmux does not repeat the attributes at the start of a line: the state goes on
state = {'fg': None, 'bg': None, 'bold': False, 'dim': False, 'italic': False,
         'underline': False, 'reverse': False}


def parse_line(line):
    cells = []
    position = 0
    for match in re.finditer(r'\x1b\[([0-9;:]*)m|([^\x1b]+)', line):
        if match.group(2) is not None:
            for character in match.group(2):
                cells.append((character, dict(state)))
            continue
        codes = [int(c) if c else 0 for c in re.split('[;:]', match.group(1))]
        i = 0
        while i < len(codes):
            code = codes[i]
            if code == 0:
                for name in ('bold', 'dim', 'italic', 'underline', 'reverse'):
                    state[name] = False
                state['fg'] = None
                state['bg'] = None
            elif code == 1:
                state['bold'] = True
            elif code == 2:
                state['dim'] = True
            elif code == 3:
                state['italic'] = True
            elif code == 4:
                state['underline'] = True
            elif code == 7:
                state['reverse'] = True
            elif code == 22:
                state['bold'] = False
                state['dim'] = False
            elif code == 23:
                state['italic'] = False
            elif code == 24:
                state['underline'] = False
            elif code == 27:
                state['reverse'] = False
            elif 30 <= code <= 37:
                state['fg'] = BASIC[code - 30]
            elif 90 <= code <= 97:
                state['fg'] = BASIC[code - 90 + 8]
            elif 40 <= code <= 47:
                state['bg'] = BASIC[code - 40]
            elif 100 <= code <= 107:
                state['bg'] = BASIC[code - 100 + 8]
            elif code == 39:
                state['fg'] = None
            elif code == 49:
                state['bg'] = None
            elif code in (38, 48):
                slot = 'fg' if code == 38 else 'bg'
                if i + 1 < len(codes) and codes[i + 1] == 5:
                    state[slot] = color256(codes[i + 2])
                    i += 2
                elif i + 1 < len(codes) and codes[i + 1] == 2:
                    state[slot] = '#%02x%02x%02x' % tuple(codes[i + 2:i + 5])
                    i += 4
            i += 1
    return cells


def style_of(state):
    fg = state['fg'] or DEFAULT_FG
    bg = state['bg'] or DEFAULT_BG
    if state['reverse']:
        fg, bg = bg, fg
    parts = ['color:' + fg, 'background:' + bg]
    if state['bold']:
        parts.append('font-weight:bold')
    if state['dim']:
        parts.append('opacity:0.7')
    if state['italic']:
        parts.append('font-style:italic')
    if state['underline']:
        parts.append('text-decoration:underline')
    return ';'.join(parts)


lines = screen.split('\n')[:rows]
while len(lines) < rows:
    lines.append('')
body = []
for line in lines:
    cells = parse_line(line)
    spans = []
    current_style = None
    text = []
    width = 0
    for character, state in cells:
        style = style_of(state)
        if style != current_style and text:
            spans.append('<span style="%s">%s</span>' % (current_style, html.escape(''.join(text))))
            text = []
        current_style = style
        text.append(character)
        width += 1
    if text:
        spans.append('<span style="%s">%s</span>' % (current_style, html.escape(''.join(text))))
    if width < cols:
        spans.append(' ' * (cols - width))
    body.append('<div class="row">%s</div>' % ''.join(spans))

CELL_W = 9.63  # DejaVu Sans Mono at 16px
CELL_H = 18.625  # the font height (1.164 em): box lines join
width = int(cols * CELL_W + 28)
height = int(rows * CELL_H + 28 + 30 + 0.999)
page = '''<!doctype html><meta charset="utf-8"><style>
html,body{margin:0;background:#2b2d30}
.window{margin:0;width:%dpx;height:%dpx;background:%s;overflow:hidden}
.bar{height:30px;background:#3a3c40;display:flex;align-items:center;padding-left:12px;
     font:13px sans-serif;color:#b8bcc2}
.dot{width:12px;height:12px;border-radius:50%%;margin-right:8px;display:inline-block}
.screen{padding:14px;font-family:"DejaVu Sans Mono",monospace;font-size:16px;color:%s}
.row{height:%dpx;line-height:%dpx;white-space:pre;overflow:hidden;display:flex}\n.row span{display:inline-block;height:100%%}
.title{margin-left:14px}
</style><div class="window"><div class="bar"><span class="dot" style="background:#ee6a5f"></span>
<span class="dot" style="background:#f5be4f"></span><span class="dot" style="background:#62c655">
</span><span class="title">%s</span></div><div class="screen">%s</div></div>''' % (
    width, height, DEFAULT_BG, DEFAULT_FG, CELL_H, CELL_H, html.escape(title), '\n'.join(body))

with tempfile.TemporaryDirectory() as directory:
    page_path = os.path.join(directory, 'shot.html')
    with open(page_path, 'w') as output:
        output.write(page)
    chrome = shutil.which('google-chrome') or shutil.which('chromium') or 'chromium-browser'
    subprocess.run([chrome, '--headless=new', '--no-sandbox', '--disable-gpu',
                    '--hide-scrollbars', '--force-device-scale-factor=1.5',
                    '--window-size=%d,%d' % (width, height), '--screenshot=' + os.path.abspath(out),
                    'file://' + page_path], capture_output=True, check=True)
print(out)
