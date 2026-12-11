#!/bin/sh
# Remakes the pictures of doc/screenshots/ from the examples ("make screenshots").
# Needs tmux and Google Chrome or Chromium. Run it from the root of the project.
set -e
make -s examples
out=doc/screenshots
mkdir -p "$out"

shot() {
    name="$1"
    title="$2"
    shift 2
    SHOT_TITLE="$title" python3 tools/screenshot.py "$out/$name.png" "$@" > /dev/null
    echo "$out/$name.png"
}

shot swingset "swingset — every component in one window" 100 30 ./build/swingset M-d
shot table "table — sorted by salary (F3)" 84 26 ./build/table Right Right Right F3 F3
shot calendar "calendar — JDateChooser (F4)" 74 22 ./build/calendar Tab F4
shot menus "menus — mnemonics, accelerators, check and radio items" 78 20 ./build/menus M-o
shot notepad "notepad — a small text editor" 84 26 ./build/notepad \
    "text:Hello from NcurSwing!" Enter M-e
shot tree "tree — DefaultTreeModel and a custom file model" 84 26 ./build/tree M-e
shot dialogs "dialogs — JOptionPane" 80 26 ./build/dialogs Down Down Down Right Enter
shot cell-editors "cell_editors — JTable cell editors" 104 20 ./build/cell_editors Down Right F2
shot desktop "desktop — JDesktopPane and JInternalFrame" 100 30 ./build/desktop
shot colors "colors — 256 colors, RGB and themes" 100 30 ./build/colors
shot big-table "big_table — 1,000,000 rows, computed on demand" 100 30 ./build/big_table
shot dark "swingset — Dark Look & Feel" 100 30 ./build/swingset M-l Down Enter
SHOT_TERM=linux shot console "Linux text console (TERM=linux), no desktop" 80 25 \
    ./build/swingset M-d
