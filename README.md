# NcurSwing

**Java Swing for the terminal, in C.** Windows, buttons, tables, trees, menus and dialogs that
run in any terminal (from a desktop terminal to the Linux text console of a server without a
desktop), written with the classes and methods you already know from Swing.

![SwingSet: every component in one window](doc/screenshots/swingset.png)

NcurSwing is a library for building text user interfaces (TUIs) in **C11**, on top of
**ncurses**. It copies the architecture and the way of working of **Java Swing**: components and
containers, layout managers, listeners, models (MVC), renderers and cell editors, `Action` and
`InputMap`, an event loop that behaves like the Event Dispatch Thread, `SwingWorker`, focus
traversal, `InputVerifier`, `DocumentFilter`, mnemonics, menus, dialogs, Look & Feel and themes.

It is made for **real programs that people use all day**: a shop counter, a warehouse, an office
tool that runs on a cheap computer, over SSH, or on a Linux server with no graphical desktop.

- **Works without a mouse.** Everything has a keyboard path: Tab, arrows, mnemonics (Alt+letter),
  accelerators, F-keys. The mouse works too, when there is one.
- **Works on the Linux text console** (`TERM=linux`), in desktop terminals, SSH, tmux and old
  terminals, and in ASCII when the system has no UTF-8.
- **Safe memory.** Tested with AddressSanitizer, Valgrind and gcc's static analyzer; 18 test suites
  run 85% of the library without a terminal.
- **A stable API.** Since 1.0 a program written for the library never has to change for a newer
  1.x: it is checked by the build, not only promised ([Compatibility](#compatibility)).
- **Readable code.** The library is written so that someone learning C can follow it
  ([`CODING_STYLE.md`](CODING_STYLE.md)), with a 100-page manual.
- **Only ncurses**, pthreads and the C standard library. MPL 2.0 license: free for any program,
  also commercial and closed-source ([License](#license)).

If you know how to build a window in Swing, you know how to build it here:

```c
#include <nswing.h>

static void on_click(ActionEvent *e, void *data) {
    jlabel_set_text(data, "Hello from the terminal!");
}

int main(void) {
    JFrame *frame = jframe_new("My first window");
    jframe_set_default_close_operation(frame, JFrame_EXIT_ON_CLOSE);

    JLabel  *label  = jlabel_new_align("Press the button", SwingConstants_CENTER);
    JButton *button = jbutton_new("OK");
    jbutton_add_action_listener(button, on_click, label);

    JPanel *south = jpanel_new();                       /* FlowLayout, as in Swing */
    jcontainer_add(south, button);

    jframe_add_with_constraints(frame, label, BorderLayout_CENTER);
    jframe_add_with_constraints(frame, south, BorderLayout_SOUTH);
    jframe_set_size(frame, 40, 8);
    jframe_set_location_relative_to(frame, NULL);
    jframe_set_visible(frame, true);
    return nswing_main_loop();                          /* the "EDT" */
}
```


## Screenshots

All of them are the programs in [`examples/`](examples/), captured from a real terminal.

<table>
<tr>
<td width="50%"><img src="doc/screenshots/table.png" alt="JTable sorted by salary"><br>
<b>JTable</b>: sorting (F3 or a click on the header, several columns), filtering, editing,
renderers.</td>
<td width="50%"><img src="doc/screenshots/calendar.png" alt="JDateChooser with its calendar open"><br>
<b>JCalendar and JDateChooser</b>: dates with the keyboard (F4 opens the calendar).</td>
</tr>
<tr>
<td><img src="doc/screenshots/menus.png" alt="An open menu with check and radio items"><br>
<b>Menus</b>: menu bar, submenus, mnemonics, accelerators, check and radio items, context
menus.</td>
<td><img src="doc/screenshots/dialogs.png" alt="A JOptionPane input dialog"><br>
<b>Dialogs</b>: <code>JOptionPane</code>, modal and modeless <code>JDialog</code>, file and
color choosers.</td>
</tr>
<tr>
<td><img src="doc/screenshots/tree.png" alt="Two JTrees"><br>
<b>JTree</b>: <code>DefaultTreeModel</code> and your own model (here, the files of a
folder).</td>
<td><img src="doc/screenshots/cell-editors.png" alt="A JTable cell edited with a combo box"><br>
<b>Cell editors</b>: combo boxes, spinners, validated text, or your own component.</td>
</tr>
<tr>
<td><img src="doc/screenshots/notepad.png" alt="A notepad with its Edit menu open"><br>
<b>A notepad</b> in under 400 lines: undo, clipboard (also the system's), find, word wrap.</td>
<td><img src="doc/screenshots/big-table.png" alt="A table with one million rows"><br>
<b>One million rows</b>: a custom <code>TableModel</code> computes only what is shown.</td>
</tr>
<tr>
<td><img src="doc/screenshots/desktop.png" alt="Internal frames on a desktop pane"><br>
<b>JDesktopPane</b> with internal frames you can move, resize and maximize.</td>
<td><img src="doc/screenshots/colors.png" alt="The 256-color palette and themes"><br>
<b>Colors and themes</b>: 16, 256 and RGB colors, theme files, <code>UIManager.put</code>.</td>
</tr>
<tr>
<td><img src="doc/screenshots/dark.png" alt="SwingSet with the Dark Look and Feel"><br>
<b>Look & Feel</b>: Metal, Dark and Plain, switched while the program runs.</td>
<td><img src="doc/screenshots/console.png" alt="SwingSet on the Linux text console"><br>
<b>The Linux text console</b> (<code>TERM=linux</code>): the same program on a server with no
desktop.</td>
</tr>
</table>

Version: **1.0.0** (core + almost all of `javax.swing`). The complete user manual is in [`doc/NcurSwing-Manual.pdf`](doc/NcurSwing-Manual.pdf).

## Compatibility

**Since 1.0.0 the API is stable: a program written for 1.0 never has to change for a later 1.x.** No public function, macro, constant, type or struct field is removed or renamed, no parameter changes, and no constant changes its value; new features are new functions. A program already compiled keeps running when only the library is updated (soname `libnswing.so.1`).

This is checked automatically, not only promised: `tests/test_api_1_0.c` declares every 1.0 function and constant again (a change does not compile), and `make check-abi` compares the library with the 1.0 library using `abidiff` (a changed struct or parameter fails). Moving from 0.x needs a few renames, listed in the manual (*Compatibility → Coming from 0.x*) and in [`CHANGELOG.md`](CHANGELOG.md).

### New in 1.0.0

- **Stable API and ABI** (see above), and the internal functions are no longer exported from the shared library.
- `tablemodel_copy_value_at`: a cell's text in your own buffer, of any length.
- Renamed the last abbreviated names: `jframe_add_c` → `jframe_add_with_constraints` (also `jdialog_`, `jcontainer_`, `jinternalframe_`), `borderfactory_create_titled_border_b` → `borderfactory_create_titled_border_around`, `nsw_string_width` → `nswing_string_width`.

### New in 0.6.0

- **`JCalendar` and `JDateChooser`**: choose a date in a month view, in a date field with a calendar (F4), or in a dialog. Month and day names in the user's language.
- **Tables sorted by several columns** (`jtable_set_sort_keys`, like Swing's `RowSorter`), and **sorting with the keyboard**: F3 on the current column.
- **Per-column comparators** (`TableRowSorter.setComparator`): prices `1.234,50 €`, dates `dd/mm/yyyy`, natural order `A2 < A10`.
- **Ready for servers and for computers without a mouse**: the Linux text console (only the symbols its fonts have; Alt+Enter for context menus and Alt+PgUp/PgDn for tabs), SSH, tmux, old terminals, small windows, and an ASCII mode when the language is not UTF-8 (minimal Ubuntu Server). Tested on 11 terminal types, with and without UTF-8.

### New in 0.5.0

Memory safety and readable code: about 20 memory bugs fixed (found with ASan, Valgrind, helgrind and `gcc -fanalyzer`), shared borders, layouts and models, components that can destroy themselves from a listener, tests that answer modal dialogs, code rules enforced by `make check`, full-word names, 85% of the library covered by the tests. All the details are in [`CHANGELOG.md`](CHANGELOG.md).

### New in 0.4.0

- **Cell editors** for `JTable` (`TableCellEditor`/`DefaultCellEditor`): combo box, number and list spinners, number fields with a range, masks, validated text, or any component you write; per-column editors and renderers; `CellEditorListener`.
- **Editable `JTree`** (F2) with the same editors and `valueForPathChanged`.
- **`InputVerifier`** (the focus cannot leave an invalid field) and **`DocumentFilter`** (control what is typed or pasted).
- **`PropertyChangeListener`** and **client properties** (`putClientProperty`).
- **`SpinnerDateModel`**: dates and times in a `JSpinner`, field by field.
- **256 colors and RGB** (`Color_RGB(r,g,b)`), **theme files** and `UIManager.put`.
- **System clipboard** (copy through OSC 52, also over ssh) and **bracketed paste** (a paste is one edit and never presses buttons).
- **Headless test mode** (`nswing_test.h`): test your application without a terminal, and `make test` with 293 checks in 10 suites.
- Fixes: views now adopt the models you pass them and shared models are freed with the last view; a use-after-free when a combo box was destroyed right after choosing from its popup; `swingworker_is_done` is true as soon as the work returns (a program waiting for its worker after the main loop could hang).

---

## Building

Requirements: a C11 compiler (gcc or clang), `make`, ncurses with wide-character support (`libncursesw`) and pthreads.

```sh
# Debian/Ubuntu
sudo apt install build-essential libncurses-dev
# Fedora
sudo dnf install gcc make ncurses-devel
# macOS (Homebrew)
brew install ncurses

make                 # builds build/libnswing.a, build/libnswing.so and one executable per example
./build/swingset     # showcase with almost every component
make test            # runs the test suite (no terminal needed)
make test-asan       # the same with AddressSanitizer + UBSan (also finds leaks)
```

### Installing it (like ncurses)

```sh
sudo make install                    # /usr/local: library (.so and .a), headers, pkg-config file, manual
# or build a Debian/Ubuntu package and install it with apt:
make deb && sudo apt install ./build/ncurswing_1.0.0_amd64.deb
# or only for your user:  make PREFIX=$HOME/.local install
sudo make uninstall                  # removes it again
```

Then, in any folder:

```sh
cc -std=c11 -Wall my_app.c $(pkg-config --cflags --libs ncurswing) -o my_app
```

`examples/app-template/` is a ready-made folder (`main.c` + `Makefile`) to start a new application against the installed library. Without installing:

```sh
cc -std=c11 -Iinclude my_app.c build/libnswing.a $(pkg-config --libs ncursesw) -lpthread -lm -o my_app
```

The terminal must use UTF-8 to show accented letters and box-drawing characters correctly. With `NSWING_LAF=Plain` the terminal's own colors are used.

---

## Examples (`examples/`)

Each one is built by `make` and run with `./build/<name>`.

| Example | What it shows |
|---|---|
| `hello` | "Hello world": JFrame, JLabel, JButton, ActionListener |
| `form` | GridLayout, TitledBorder, JTextField, JPasswordField, JCheckBox, JRadioButton + ButtonGroup, mnemonics, default button |
| `layouts` | FlowLayout, BorderLayout, GridLayout, BoxLayout, CardLayout, null layout |
| `events` | KeyListener, MouseListener, FocusListener, Timer, invokeLater |
| `notepad` | **A complete notepad**: JTextArea, JScrollPane, JMenuBar, accelerators, JFileChooser (open/save), JOptionPane, find, context menu, CaretListener, DocumentListener |
| `lists` | JList + DefaultListModel (add/delete/move), multiple selection, ListCellRenderer, custom model with 10,000 rows |
| `combobox` | Plain, editable and dependent JComboBox |
| `progress` | Determinate/indeterminate/vertical JProgressBar + **SwingWorker** (background thread with publish/process, setProgress and cancellation) |
| `slider` | JSlider with ticks, labels, snap to ticks, vertical; ChangeListener |
| `spinner` | JSpinner with SpinnerNumberModel (integers, decimals) and SpinnerListModel |
| `formatted` | JFormattedTextField: integer with a range, decimal, masks (phone, date, plate, hex) and a custom validator |
| `table` | JTable + DefaultTableModel: sorting, filtering (RowFilter), editing, boolean column, renderer, adding/deleting rows, resizing columns |
| `big_table` | AbstractTableModel with **1,000,000 rows** computed on the fly, an editable column, "go to row" |
| `menus` | JMenuBar, submenus, accelerators, JCheckBoxMenuItem, JRadioButtonMenuItem, disabled items, JPopupMenu |
| `dialogs` | Every JOptionPane, a custom modal JDialog (login), a modeless JDialog, JColorChooser |
| `tabs` | JTabbedPane on top and at the bottom, per-tab mnemonics, a disabled tab, adding/closing at run time |
| `split` | Nested JSplitPanes (horizontal + vertical), resize weight, proportional divider, F8 |
| `tree` | JTree + DefaultTreeModel (add/delete/rename), and a custom TreeModel that browses the disk on the fly |
| `desktop` | JDesktopPane + JInternalFrame: notes and a calculator in internal frames (move, resize, maximize, close) |
| `gridbag` | GridBagLayout: a form with weights, fill, anchor, insets, gridwidth and REMAINDER |
| `actions` | One **Action** shared by a menu, a JToolBar and a shortcut; enabling/disabling it in all three places; InputMap/ActionMap |
| `scroll` | JScrollPane with a large view, scroll bar policies, a standalone JScrollBar with an AdjustmentListener |
| `tooltips` | Tooltips, MouseMotionListener (drawing with the mouse), KeyListener and switching Look & Feel at run time |
| `swingset` | Everything together, in tabs |
| `cell_editors` | **0.4.0** A JTable whose columns use different editors: validated text, combo, list spinner, number spinner, number field, mask, a custom check box editor; star renderer per column |
| `tree_editing` | **0.4.0** Editable JTree: F2 rename with validation, add and name a child, delete; a tree edited with a combo box |
| `validation` | **0.4.0** InputVerifier (age, e-mail) with a Cancel button that bypasses it; DocumentFilters (custom, digits only, max length) |
| `properties` | **0.4.0** PropertyChangeListener log and client properties |
| `dates` | **0.4.0** SpinnerDateModel: dates, times, formats and limits |
| `colors` | **0.4.0** 256-color palette, RGB gradient, theme files (`examples/themes/`) and `uimanager_put` at run time |
| `clipboard` | **0.4.0** System clipboard (OSC 52) and bracketed paste |
| `headless_test` | **0.4.0** A small application and its test, run without a terminal |

---

## Swing equivalences

C has no classes. Each Swing class is a `struct` with a "vtable" of function pointers, and each method is a function prefixed with the class name:

| Java Swing | NcurSwing |
|---|---|
| `new JButton("OK")` | `jbutton_new("OK")` |
| `btn.setText("Hello")` | `jbutton_set_text(btn, "Hello")` |
| `btn.addActionListener(e -> ...)` | `jbutton_add_action_listener(btn, function, data)` |
| `panel.add(c, BorderLayout.NORTH)` | `jcontainer_add_with_constraints(panel, c, BorderLayout_NORTH)` |
| `panel.add(c, gbc)` | `jcontainer_add_with_constraints(panel, c, &gbc)` (copied) |
| `new JScrollPane(new JTable(model))` | `jscrollpane_new(jtable_new(model))` |
| `list.getSelectedValue()` | `jlist_get_selected_value(list)` |
| `tree.getLastSelectedPathComponent()` | `jtree_get_selected_node(tree)` |
| `KeyStroke.getKeyStroke("ctrl S")` | `keystroke_parse("ctrl S")` |
| `item.setAccelerator(ks)` | `jmenuitem_set_accelerator(item, ks)` |
| `new AbstractAction("Save") {...}` | `action_new("Save", function, data)` |
| `getInputMap(WHEN_IN_FOCUSED_WINDOW).put(ks, "x")` | `jcomponent_input_map_put(c, JComponent_WHEN_IN_FOCUSED_WINDOW, ks, "x")` |
| `JOptionPane.showConfirmDialog(...)` | `joptionpane_show_confirm_dialog(...)` |
| `new SwingWorker<>() {...}.execute()` | `swingworker_execute(swingworker_new(background, process, done, data))` |
| `column.setCellEditor(new DefaultCellEditor(combo))` | `jtable_set_column_cell_editor(t, col, defaultcelleditor_new_combo(items, n, false))` |
| `field.setInputVerifier(v)` | `jcomponent_set_input_verifier(field, verify_fn, data)` |
| `((AbstractDocument) doc).setDocumentFilter(f)` | `jtextcomponent_set_document_filter(field, &filter)` |
| `c.addPropertyChangeListener("value", l)` | `jcomponent_add_property_change_listener_for(c, "value", fn, data)` |
| `c.putClientProperty("k", v)` | `jcomponent_put_client_property(c, "k", ptr)` |
| `new SpinnerDateModel()` | `spinnerdatemodel_new(now, min, max, Calendar_DAY_OF_MONTH)` |
| `UIManager.put("Button.background", c)` | `uimanager_put("button_bg", "#336699")` |
| `SwingUtilities.invokeLater(r)` | `swingutilities_invoke_later(fn, data)` |
| `System.exit(0)` | `nswing_exit(0)` |

**Inheritance:** every widget "inherits" from `JComponent`, so any `jcomponent_*` or `jcontainer_*` function accepts any widget. Those functions take `void*` and check at run time that the pointer is valid and of the right type; if you get it wrong, the program stops with a clear message instead of corrupting memory. `JTextArea`, `JPasswordField` and `JFormattedTextField` also accept every `jtextcomponent_*` function, and all buttons and menu items accept the `abstractbutton_*` ones.

**Listeners:** single-method listeners (`ActionListener`, `ItemListener`, `ChangeListener`, `ListSelectionListener`, `TreeSelectionListener`...) are a function pointer plus a `void *user_data` (what a Java lambda would capture). Multi-method listeners (`KeyListener`, `MouseListener`, `MouseMotionListener`, `FocusListener`, `WindowListener`, `DocumentListener`) are a struct; with designated initializers you only write the methods you care about, just like with a `KeyAdapter`:

```c
KeyListener key_listener = {
    .key_pressed = on_key,
    .user_data = model,
};
jcomponent_add_key_listener(panel, &key_listener);
```

**Models (MVC):** `ListModel`, `ComboBoxModel`, `TableModel`, `TreeModel` and `SpinnerModel` come in a "Default" version (which stores the data) and a custom version: you pass a struct of functions (`ListModelFns`, `TableModelFns`, `TreeModelFns`) and the view asks you for the data when it needs it, like an `AbstractTableModel`. This way a table can show a million rows without storing them.

---

## Included components

### Windows and containers
| Class | Notes |
|---|---|
| `JFrame` | Title, `[×]`, content pane, menu bar, `pack`, `setSize`, `setLocationRelativeTo`, `setExtendedState(MAXIMIZED_BOTH)`, `setDefaultButton`, `WindowListener`, `dispose`. Clicking a window behind brings it to the front. |
| `JDialog` | Modal (blocks inside `setVisible(true)` as in Swing, with a nested event loop) or modeless; drop shadow; Esc closes it. |
| `JPanel`, `Box` | With any layout; `Box` with glue, struts and rigid areas. |
| `JScrollPane`, `JViewport`, `JScrollBar` | Automatic or fixed bars (`*_SCROLLBAR_AS_NEEDED/ALWAYS/NEVER`), wheel, thumb dragging, PgUp/PgDn, column header; focus scrolls the view to the component. |
| `JSplitPane` | Horizontal/vertical, divider dragging, F8 + arrows, proportional location, `resizeWeight`. |
| `JTabbedPane` | Tabs on top or at the bottom, Ctrl+PgUp/PgDn, Left/Right when the tab strip has focus, per-tab mnemonic and tooltip, disabled tabs, adding/removing at run time, `ChangeListener`. |
| `JToolBar` | Horizontal or vertical, `add(Action)`, separators. |
| `JDesktopPane`, `JInternalFrame` | Internal frames: move by dragging the title, resize with the `◢` corner, maximize `[□]`, close `[×]`, double click on the title, Ctrl+F6 / Ctrl+F4 / Ctrl+F10. |

### Controls
| Class | Notes |
|---|---|
| `JLabel` | Alignment, multiple lines, `setLabelFor` + mnemonic. |
| `JButton`, `JToggleButton`, `JCheckBox`, `JRadioButton`, `ButtonGroup` | Mnemonics, action command, `ItemListener`, `ChangeListener`, construction from an `Action`. |
| `JTextField`, `JPasswordField` | Selection (Shift+arrows, mouse, double/triple click), clipboard, undo/redo, `DocumentListener`, `CaretListener`. |
| `JTextArea` | Multiple lines, wrapping by character or by word, tabs, `append`/`insert`/`replaceRange`, `getLineOfOffset`... |
| `JFormattedTextField` | Integer/decimal with range and decimals, `MaskFormatter` (`#` digit, `U` upper case, `L` lower case, `A` alphanumeric, `?` letter, `H` hex, `*` anything), custom validator; commit or revert when focus is lost. |
| `JList` | Single, interval or multiple selection (Shift/Ctrl), type-ahead search, renderer, Enter/double click. |
| `JComboBox` | Drop-down (Alt+Down, Space, click), editable, type-ahead search, `ActionListener`, `ItemListener`. |
| `JSpinner` | `SpinnerNumberModel` (integers or decimals), `SpinnerListModel` and `SpinnerDateModel` (any `strftime` format, field under the caret); arrows, PgUp/PgDn, wheel, ▲▼. |
| `JSlider` | Major/minor ticks, labels, snap, inverted, vertical; keyboard, mouse and wheel; `getValueIsAdjusting`. |
| `JProgressBar` | With percentage or text, animated indeterminate mode, vertical; fill accurate to 1/8 of a cell. |
| `JSeparator` | Horizontal or vertical. |
| `JTable` | `DefaultTableModel` and custom models, column classes (text, right-aligned number, boolean `[x]`), sorting by clicking the header (asc/desc/none), `RowFilter`, `convertRowIndexToModel/View`, editing (Enter, F2, double click or typing) with **cell editors** per column or per class (text, combo, spinners, formatted, validated, custom), `CellEditorListener`, column resizing by dragging, auto-resize modes, row or cell selection, custom renderers (whole table or per column). |
| `JTree` | `DefaultMutableTreeNode` + `DefaultTreeModel` and custom models (lazy loading), `├─ └─ │` lines, ▸/▾, visible or hidden root, expand/collapse with keyboard or mouse, `TreeSelectionListener`, `TreeExpansionListener`, Enter/double click, **editable nodes** (F2) with any cell editor. |

### Menus and dialogs
| Class | Notes |
|---|---|
| `JMenuBar`, `JMenu`, `JMenuItem`, `JCheckBoxMenuItem`, `JRadioButtonMenuItem` | F10 or Alt+letter opens the menu, Left/Right switch menus, nested submenus, accelerators shown on the right, separators, disabled items, construction from an `Action`. |
| `JPopupMenu` | `setComponentPopupMenu`: right click, Shift+F10 or Ctrl+F10. |
| `JOptionPane` | `showMessageDialog`, `showConfirmDialog` (YES_NO, YES_NO_CANCEL, OK_CANCEL), `showInputDialog` (text or a list of choices), `showOptionDialog` (custom buttons). Icons (i) (!) (?) (x), automatic line wrapping. |
| `JFileChooser` | Open/save, extension filters, files only/directories only/both, hidden files, Up and Home buttons, typing a path. |
| `JColorChooser` | Adapted: picks one of the 16 terminal colors, with a preview. |

### Infrastructure
- **Layouts:** `FlowLayout`, `BorderLayout`, `GridLayout`, `BoxLayout`, `CardLayout`, **`GridBagLayout`** (absolute `gridx/gridy` or `RELATIVE`, `gridwidth/gridheight` with `REMAINDER`, `weightx/weighty`, `fill`, `anchor`, `insets`, `ipadx/ipady`) and null layout.
- **Borders:** `BorderFactory` (line with single/double/rounded/heavy styles, etched, empty, titled, compound).
- **Events:** Action, Key, Mouse (including entered/exited), MouseMotion (moved/dragged), MouseWheel, Focus, Item, Change, Document, Caret, Window, ListSelection, ListData, TableModel, TreeSelection, TreeExpansion, Adjustment.
- **`Action` / `KeyStroke` / `InputMap` / `ActionMap`:** an `Action` shares its name, tooltip, accelerator, mnemonic and enabled state between buttons, menus and shortcuts. Conditions `WHEN_FOCUSED`, `WHEN_ANCESTOR_OF_FOCUSED_COMPONENT` and `WHEN_IN_FOCUSED_WINDOW`.
- **Tooltips:** shown when the mouse rests on a component, or with F1; `ToolTipManager.setInitialDelay`.
- **Threads:** `SwingWorker` (pthreads) with `publish`/`process`, `setProgress`, `cancel` and `done` on the EDT; `invokeLater` (safe from any thread) and `invokeAndWait`; `Timer`.
- **Look & Feel:** `Metal` (default), `Dark` and `Plain`; `uimanager_set_look_and_feel()` or `NSWING_LAF=Dark`. It can be switched at run time. **Themes**: `uimanager_put("key", "value")` and theme files (`NSWING_LAF=my.theme`), with **256 colors and RGB**.
- **Validation:** `InputVerifier` (with `setVerifyInputWhenFocusTarget` for Cancel buttons) and `DocumentFilter` (ready-made: max length, upper case, digits only).
- **Properties:** `PropertyChangeListener` (enabled, visible, text, selected, value, editable...) and client properties.
- **Clipboard:** copying also reaches the system clipboard (OSC 52, works over ssh); pasting from the terminal is detected (bracketed paste) and inserted as one edit.
- **Testing:** `nswing_test.h` runs the toolkit on a virtual screen: drive your windows with keys and clicks and read the screen, with no terminal. `make test` runs the library's own suite.
- **Custom painting:** `jcomponent_set_paint_callback` is the equivalent of overriding `paintComponent(Graphics g)`.

---

## Keyboard and mouse

| Key | Action |
|---|---|
| Tab / Shift+Tab | Next / previous component (also inside `JTextArea` and `JTable`, unless `jtextarea_set_tab_inserts`) |
| Enter | Presses the focused button or the default button |
| Space | Presses the focused button or toggles the focused check box |
| Alt+letter | Mnemonic (button, check box, label, menu, tab) |
| F10 | Opens the menu bar |
| Shift+F10 / Ctrl+F10 / Alt+Enter | Context menu of the focused component |
| F1 / Ctrl+F1 | Tooltip of the focused component |
| Esc | Closes the menu or the dialog |
| Ctrl+PgUp / Ctrl+PgDn, Alt+PgUp / Alt+PgDn | Previous / next tab |
| F3 / Ctrl+F3 | Tables: sort by the current column (several columns: see the manual) / unsorted |
| F4 / Alt+Down | Opens a combo box list or the calendar of a date chooser |
| F8 | Move the `JSplitPane` divider with the arrows |
| Ctrl+F6 / Ctrl+F4 | Next internal frame / close it |
| Ctrl+Q | Close the window |
| Ctrl+C | Copies in text fields; if nothing uses it, quits the program |

In text: Shift+arrows select, Ctrl+Left/Right move by word, Ctrl+A selects all, Ctrl+C/X/V clipboard, Ctrl+Z/Y undo/redo, Ctrl+U/K delete to the start/end of line.

The mouse works in any modern terminal (xterm, GNOME Terminal, Konsole, iTerm2, Windows Terminal, tmux with `mouse on`): click, double and triple click, drag (text selection, scroll bar thumbs, sliders, dividers, table columns, internal frames), wheel and right click. **The mouse is optional**: every component works with the keyboard alone.

**Linux text console** (`TERM=linux`, a computer without a desktop): the library only draws the symbols its fonts have, and the keys above marked with Alt work there in place of Ctrl/Shift+F10 and Ctrl+PgUp/PgDn. See the manual, appendix B, *Without a mouse, and on the Linux text console* and *Programs for servers*.

---

## Differences from Swing (and why)

- **Units are cells**, not pixels. A button is 1 row high; default gaps are 1 column.
- **No fonts or images**: `Font` is reduced to styles (bold, underline, reverse, dim, italic). Colors are the 16 terminal colors, the 256-color palette or RGB (shown as the nearest color the terminal has). `JColorChooser` picks among the 16 basic colors.
- **Manual memory management**: components added to a window are freed with it. A container owns its layout and a component owns its border (do not share them). A `JList`, `JTable`, `JComboBox` or `JTree` that creates its own model frees it; if you pass it a model nobody else uses, it takes ownership; a model shared by several views is freed with the last one; and a `DefaultTreeModel` frees its nodes. Cell editors are reference counted by the tables and trees that use them. `jcontainer_remove` does not free the child; `jcontainer_remove_all` and `jcomponent_destroy` do.
- **`getText()` returns a `const char*`** owned by the component, valid until the next modification. Copy it with `strdup` if you need it longer. `joptionpane_show_input_dialog` returns memory that you own (`free` it).
- **Modal dialogs block** just like in Swing: `jdialog_set_visible(d, true)` does not return until the dialog is closed, while the rest of the UI keeps repainting.
- **Threads**: as in Swing, components are only touched from the EDT. From a `SwingWorker` use `publish`/`setProgress` or `swingutilities_invoke_later`.
- **`keyReleased`** is emulated right after `keyPressed`: terminals do not report key releases.
- **`JTable` draws no horizontal grid lines**: each row is one line of text and there is no room for them (`setShowHorizontalLines` is accepted and does nothing).
- **Ctrl+C** does not kill the program if a text field uses it to copy.
- **Modifier shortcuts**: some terminals do not send certain combinations (Ctrl+Tab, Ctrl+Shift+letter, Ctrl+Enter...). For important shortcuts use Ctrl+letter, Alt+letter or function keys.

---

## Project layout

```
include/nswing.h       public API: core (the only header you include)
include/nswing_ext.h   public API: remaining components (included by nswing.h)
include/nswing_test.h  headless test mode (for your tests)
src/nsw_internal.h     internal structures and vtables
src/component.c        JComponent, Container, JPanel, painting and tree layout
src/events.c           EDT: ncurses, keyboard, mouse, focus, tooltips, Timer, invokeLater, modality
src/actions.c          KeyStroke, Action, InputMap/ActionMap, clipboard, SwingWorker
src/layouts.c          Flow/Border/Grid/Box/CardLayout
src/gridbag.c          GridBagLayout
src/borders.c          BorderFactory
src/graphics.c         Graphics, colors and Look & Feel
src/jframe.c           JFrame, JDialog, popup windows
src/jlabel.c           JLabel, JSeparator, Box
src/buttons.c          buttons, ButtonGroup, menus and JPopupMenu
src/text.c             JTextField, JPasswordField, JTextArea, JFormattedTextField
src/scroll.c           JScrollPane, JViewport, JScrollBar
src/lists.c            ListModel, JList, JComboBox
src/ranges.c           JProgressBar, JSlider, JSpinner
src/table.c            TableModel, JTable, JTableHeader
src/tree.c             DefaultMutableTreeNode, TreeModel, JTree
src/containers.c       JTabbedPane, JSplitPane, JToolBar, JDesktopPane, JInternalFrame
src/dialogs.c          JOptionPane, JFileChooser, JColorChooser
src/celleditor.c       CellEditor, DefaultCellEditor family, the editing session of JTable/JTree
examples/              one example per component (see the table above); examples/themes/ theme files
tests/                 the test suite (make test), with its tiny framework tests/check.h
doc/                   the user manual (Markdown sources, build.sh and the PDF)
```

---

## What is missing (ideas for future versions)

- `JEditorPane`/`JTextPane` (styled text), an explicit `JLayeredPane`, `JWindow`.
- Drag and drop between components.
- A date chooser popup (calendar) and `JTable` multi-column sorting (`RowSorter` with several keys).
- Sharing one `ListSelectionModel` between several views.

---

## Contributing: code rules

The code is written so that **someone who is learning to program can read it**: no `?:`
operator, no compound literals, one declaration per line, braces always, full-word names.

| File | What it is |
|---|---|
| [`CODING_STYLE.md`](CODING_STYLE.md) | The rules, with examples |
| [`ARCHITECTURE.md`](ARCHITECTURE.md) | How the library is organized and who frees what |
| [`CONTRIBUTING.md`](CONTRIBUTING.md) | How to report bugs and send changes |
| [`CLAUDE.md`](CLAUDE.md) / [`AGENTS.md`](AGENTS.md) | Instructions for AI assistants |
| `.clang-format` | The layout, applied by `make format` |
| `tools/check_style.py` | Checks the rules a formatter cannot (`make check-style`) |

Before every commit:

```sh
make format       # fix the layout (needs clang-format)
make check        # format + style + tests: must pass
make test-asan    # after changes that allocate or free memory
make valgrind     # the same with valgrind (slower, also finds uninitialized values)
```

## License

NcurSwing is free software under the [Mozilla Public License 2.0](LICENSE) (MPL 2.0),
Copyright (c) 2026 TSW1985.

In short:

- **Anyone may use it** in any program, free or commercial, open or closed source, and sell
  those programs or their maintenance. The code of *your* program stays yours: the MPL applies
  file by file, only to the files of the library.
- **If you change a file of the library** (`src/`, `include/`) and distribute a program built
  with it, you must make *those files* available, with your changes, under the MPL 2.0. Better
  still: send the change back, see [`CONTRIBUTING.md`](CONTRIBUTING.md).
- It comes **"as is", without any warranty**: the authors are not liable for any damage that
  comes from using it (sections 6 and 7 of the license).
- **The examples** (`examples/`, including `app-template/` and `book-contact/`) are in the
  public domain ([CC0 1.0](examples/LICENSE)): copy them into your programs freely.

*NcurSwing is not affiliated with Oracle. Java and Swing are trademarks of Oracle and/or its
affiliates; the class names are used only to describe compatibility with that API.*
