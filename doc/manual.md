
# Introduction

NcurSwing is a library for building text user interfaces (TUIs) in **C**, on top of **ncurses**. It copies the design of **Java Swing** as closely as C and a character terminal allow. It has the same classes, the same method names (in `snake_case`), the same layout managers, the same listeners, models and renderers, and an event loop that behaves like Swing's Event Dispatch Thread.

The goal is simple: **if you know how to write a Swing program, you already know how to write an NcurSwing program.** Most of this manual is about the few places where C forces a different spelling, and about the details you need to write real applications. Those details are memory ownership, the threading rules, how to read data back out of tables and lists, and so on.

## License

NcurSwing is free software under the **Mozilla Public License 2.0** (Copyright (c) 2026 TSW1985, the `LICENSE` file). You may use it in any program, free or commercial, open or closed, and sell those programs or their maintenance; your own code stays yours. If you modify files of the library and distribute a program built with them, those modified files must be made available under the MPL 2.0. It comes "as is", without any warranty. The examples (`examples/`) are in the public domain (CC0): copy them freely.

## Who this manual is for

You should know C (pointers, structs, function pointers, `malloc`/`free`) and it helps a lot to know Swing. Every chapter shows the Swing code next to the NcurSwing code when that makes the mapping obvious.

## What you get

- **Windows:** `JFrame`, modal and modeless `JDialog`, `JInternalFrame` inside a `JDesktopPane`.
- **Containers:** `JPanel`, `Box`, `JScrollPane`, `JSplitPane`, `JTabbedPane`, `JToolBar`.
- **Controls:**
  - Labels and buttons: `JLabel`, `JButton`, `JToggleButton`, `JCheckBox`, `JRadioButton`.
  - Text: `JTextField`, `JPasswordField`, `JTextArea`, `JFormattedTextField`.
  - Choosers and ranges: `JComboBox`, `JSpinner`, `JSlider`, `JProgressBar`, `JSeparator`.
- **Data views:** `JList`, `JTable` and `JTree`, each with default models and custom (on-demand) models, renderers and **cell editors** (text, combo box, spinner, formatted, validated or your own component).
- **Menus:** `JMenuBar`, `JMenu`, `JMenuItem`, `JCheckBoxMenuItem`, `JRadioButtonMenuItem`, `JPopupMenu`.
- **Dialogs:** every `JOptionPane` variant, `JFileChooser`, `JColorChooser`.
- **Layouts:** `FlowLayout`, `BorderLayout`, `GridLayout`, `BoxLayout`, `CardLayout`, `GridBagLayout` and absolute (null) layout.
- **Infrastructure:**
  - Borders.
  - Actions, `KeyStroke`, `InputMap`/`ActionMap`.
  - Mnemonics, accelerators, tooltips and focus traversal.
  - Full mouse support.
  - `Timer`, `invokeLater`, `invokeAndWait` and `SwingWorker`.
  - Three Look & Feels, **theme files**, **256 colors and RGB**, and custom painting through `Graphics`.
  - Validation with `InputVerifier` and `DocumentFilter`, `PropertyChangeListener` and client properties.
  - The system clipboard (OSC 52) and safe pasting from the terminal (bracketed paste).
  - A **headless test mode** to test your application without a terminal.

## Compatibility: your program never has to change

Since **1.0.0** the API is **stable**. A program written for 1.0 compiles and runs, without any change, with every later 1.x version; a program already compiled keeps running when only the library is updated (`sudo make install` of a newer 1.x, or a newer `.deb`).

| Version | What changes | Your program |
|---|---|---|
| 1.0.**1** | Bug fixes | Nothing to do |
| 1.**1**.0 | New functions, constants and types | Nothing to do; use the new ones if you want |
| **2**.0.0 | Something incompatible (avoided for as long as possible) | Would need changes; 1.x stays available |

Inside 1.x no function, macro, constant, type or struct field is removed or renamed, no parameter changes, no constant changes its value, and no function changes what it does (except to fix a bug). New features are always **new** functions. Three automatic checks enforce it before every release: a test that declares again every 1.0 function and constant (`tests/test_api_1_0.c`), a binary comparison with the 1.0 library (`make check-abi`, with `abidiff`), and a style rule.

Two things on your side keep it that way:

- **Use only `nswing.h`, `nswing_ext.h` and `nswing_test.h`.** The internal functions (`nsw_*` in `src/`) are not exported from the shared library.
- **Declare listener and model structs with `= {...}`**, as every example does (`KeyListener listener = {.key_pressed = on_key};`). The fields you do not name, and the `reserved` fields at the end, are then zero. A later 1.x may give a meaning to a `reserved` field, and zero means "not used".

### Coming from 0.x

1.0 renamed the four functions whose names were abbreviations. Replace them in your program (`sed` does it in one line):

| 0.x | 1.0 |
|---|---|
| `jframe_add_c` | `jframe_add_with_constraints` |
| `jdialog_add_c` | `jdialog_add_with_constraints` |
| `jcontainer_add_c` | `jcontainer_add_with_constraints` |
| `jinternalframe_add_c` | `jinternalframe_add_with_constraints` |
| `borderfactory_create_titled_border_b` | `borderfactory_create_titled_border_around` |
| `nsw_string_width` | `nswing_string_width` |

```sh
sed -i -E 's/\b(jframe|jdialog|jcontainer|jinternalframe)_add_c\b/\1_add_with_constraints/g;
           s/\bborderfactory_create_titled_border_b\b/borderfactory_create_titled_border_around/g;
           s/\bnsw_string_width\b/nswing_string_width/g' *.c
```

The structs that your program fills (listeners, `*Fns`, `DocumentFilter`, `GridBagConstraints`) got four `reserved` pointers at the end, so a program compiled against 0.6 must be rebuilt once.

## What is new in 1.0.0

| Feature | Swing equivalent | Where |
|---|---|---|
| The API is frozen: programs never have to change within 1.x | — | *Compatibility*, above |
| `tablemodel_copy_value_at`: a cell's text in your own buffer, any length | — | *JTable in depth* |
| Per-column comparators (prices, dates, natural order) | `TableRowSorter.setComparator` | *JTable in depth → Sorting* |
| ASCII mode for terminals without UTF-8; clear errors for `TERM=dumb` | — | *Appendix B → Programs for servers* |

## What is new in 0.6.0

| Feature | Swing equivalent | Where |
|---|---|---|
| `JCalendar`, `JDateChooser` and a date dialog | the `JCalendar` library | *Ranges → JCalendar and JDateChooser* |
| Tables sorted by several columns; F3 sorts by the current column | `RowSorter.setSortKeys` | *JTable in depth → Sorting* |
| Works on the Linux text console and without a mouse | — | *Appendix B → Without a mouse* |

## What is new in 0.5.0

Version 0.5.0 is about **safety**: about twenty memory bugs were found with AddressSanitizer, Valgrind, helgrind and the gcc static analyzer, and fixed, each with a test. What changes for you:

| Change | What it means for your program | Where |
|---|---|---|
| Borders, layout managers and spinner models can be **shared** | Set the same border on several components; the last one frees it | *Memory ownership* |
| A component can **destroy itself from its own listener** | A "Remove" button can delete itself or its panel safely | *Memory ownership* |
| `*_free` functions **refuse objects still in use** | Freeing a model, a border or an Action that a view still uses stops with a clear message instead of corrupting memory | *Memory ownership* |
| `treemodel_free`, `spinnermodel_free` | Free models that you never gave to a view | *Memory ownership* |
| Tests can **answer modal dialogs**, drag and hover | `nswtest_set_modal_handler`, `nswtest_drag`, `nswtest_mouse_move` | *Testing your application* |
| `swingworker_free` on a running worker | The worker is freed when it finishes | *Threads* |

The full list is in `CHANGELOG.md`.

## What is new in 0.4.0

| Feature | Swing equivalent | Where |
|---|---|---|
| Cell editors for `JTable`: combo box, spinners, number, mask, validated text, or any component | `TableCellEditor`, `DefaultCellEditor`, `TableColumn.setCellEditor` | *JTable in depth → Cell editors* |
| Per-column renderers | `TableColumn.setCellRenderer` | *JTable in depth → Cell renderers* |
| Editable `JTree` (F2), with the same editors | `JTree.setEditable`, `TreeCellEditor`, `valueForPathChanged` | *JTree → Editing nodes* |
| `InputVerifier`: the focus cannot leave an invalid field | `JComponent.setInputVerifier` | *Events in depth → Focus* |
| `DocumentFilter`: control what can be typed or pasted | `AbstractDocument.setDocumentFilter` | *Basic components → Text components* |
| `PropertyChangeListener` and client properties | `addPropertyChangeListener`, `putClientProperty` | *Core concepts* |
| Dates and times in a `JSpinner` | `SpinnerDateModel`, `JSpinner.DateEditor` | *Ranges → JSpinner* |
| 256 colors and RGB colors | `new Color(r, g, b)` | *Look & Feel → Colors* |
| Theme files and `UIManager.put` | `UIManager.put("Button.background", ...)` | *Look & Feel → Themes* |
| System clipboard (copy) and bracketed paste | `Toolkit.getSystemClipboard` | *Text components → Clipboard* |
| Headless test mode (`nswing_test.h`) and `make test` | AssertJ-Swing / FEST | *Testing your application* |

Three fixes also arrived in 0.4.0. `swingworker_is_done` is true as soon as the background work returns, as in Swing, so a program that waits for its worker after the main loop no longer hangs. And two ownership fixes: a `JTable`, `JList` or `JComboBox` now adopts a model you pass it, exactly as the rules in *Memory ownership* say (in 0.3.0 only `JTree` did), and a model shared by several views is freed when the **last** of them is destroyed.

## Conventions in this manual

- `monospace` is code. Function names are written without arguments when the meaning is clear, e.g. `jtable_get_selected_row`.
- "The EDT" means the NcurSwing event loop (`nswing_main_loop`), which plays the role of Swing's Event Dispatch Thread.
- Sizes are always in **character cells**: a width of 20 means 20 columns and a height of 5 means 5 rows.

# Installing and building

## Requirements

- A C11 compiler (gcc or clang) and `make`.
- ncurses with wide-character support (`ncursesw`).
- POSIX threads (`pthread`) and the math library (`libm`).
- A UTF-8 terminal. Any modern one works: xterm, GNOME Terminal, Konsole, iTerm2, Windows Terminal, or tmux with `set -g mouse on`.

Installing the dependencies:

```sh
# Debian / Ubuntu
sudo apt install build-essential libncurses-dev
# Fedora / RHEL
sudo dnf install gcc make ncurses-devel
# Arch
sudo pacman -S base-devel ncurses
# macOS (Homebrew)
brew install ncurses
```

## Building the library and the examples

```sh
unzip ncurswing-1.0.0.zip
cd ncurswing
make                 # builds build/libnswing.a and one program per file in examples/
./build/hello        # the smallest example
./build/swingset     # a showcase of almost every component
```

`make` builds every `examples/*.c` into `build/<name>`. If you drop your own `.c` file into `examples/`, `make` builds it too, which makes that folder handy for experiments.

Useful targets:

| Command | What it does |
|---|---|
| `make` | Builds the library (static `libnswing.a` and shared `libnswing.so`) and all examples |
| `make clean` | Removes `build/` |
| `make test` | Builds and runs the test suite (`tests/`). It needs no terminal |
| `make test-asan` | The same tests with AddressSanitizer and UBSan, which also report memory leaks |
| `make check-abi` | Compares the library with the saved 1.x libraries (needs `abigail-tools`) |
| `sudo make install` | Installs the library, headers, `ncurswing.pc` and the manual under `/usr/local` |
| `make PREFIX=$HOME/.local install` | Installs into another prefix (no `sudo`) |
| `sudo make uninstall` | Removes what `make install` installed (use the same `PREFIX`) |
| `make deb` | Builds the Debian/Ubuntu package `build/ncurswing_<version>_<arch>.deb` |
| `make CFLAGS="-O0 -g"` | Debug build |
| `make CFLAGS="-O1 -g -fsanitize=address,undefined" LDFLAGS="-fsanitize=address,undefined"` | Build with AddressSanitizer, which is very useful while developing |

## Installing the library

NcurSwing installs like ncurses or any other C library. Choose one way:

```sh
sudo make install                              # into /usr/local
sudo apt install ./build/ncurswing_1.0.0_amd64.deb   # after "make deb": dpkg knows about it
make PREFIX=$HOME/.local install               # only for your user, no sudo
```

What gets installed (with the default prefix `/usr/local`):

| File | What it is |
|---|---|
| `lib/libnswing.so.1.0.0` (+ links `libnswing.so.1`, `libnswing.so`) | Shared library |
| `lib/libnswing.a` | Static library |
| `include/nswing.h`, `nswing_ext.h`, `nswing_test.h` | Headers |
| `lib/pkgconfig/ncurswing.pc` | pkg-config file: `pkg-config --cflags --libs ncurswing` |
| `share/doc/ncurswing/` | README and this manual |

The soname is `libnswing.so.1`: every 1.x version can replace the previous one, and the programs already built keep running without being rebuilt (see *Compatibility* below).

With `PREFIX=$HOME/.local`, tell pkg-config and the dynamic loader where to look (for example in `~/.bashrc`):

```sh
export PKG_CONFIG_PATH=$HOME/.local/lib/pkgconfig
export LD_LIBRARY_PATH=$HOME/.local/lib
```

## Compiling your own program

Once installed, pkg-config gives every flag:

```sh
cc -std=c11 -Wall my_app.c $(pkg-config --cflags --libs ncurswing) -o my_app
```

The folder `examples/app-template/` is a starting point for a new application: copy it anywhere, rename `APP` in its `Makefile`, and run `make`. To produce a binary that does not need `libnswing.so` on the target machine, link the static library (the line is commented in that `Makefile`).

Without installing, straight from the source tree:

```sh
cc -std=c11 -Wall -I/path/to/ncurswing/include my_app.c \
   /path/to/ncurswing/build/libnswing.a \
   $(pkg-config --libs ncursesw) -lpthread -lm -o my_app
```

On macOS with Homebrew's ncurses, add `-I$(brew --prefix ncurses)/include -L$(brew --prefix ncurses)/lib`.

You only ever include **one header**: `#include <nswing.h>`. It pulls in `nswing_ext.h` automatically. The only other public header is `nswing_test.h`, for the tests of your application (see *Testing your application*).

## Environment variables

| Variable | Effect |
|---|---|
| `NSWING_LAF=Metal` / `Dark` / `Plain` | Chooses the initial Look & Feel. `Plain` uses the terminal's own colors. |
| `NSWING_LAF=path/to/file.theme` | Loads a theme file at start-up (see *Themes*). |
| `NSWING_OSC52=0` | Copying no longer reaches the system clipboard. |
| `NSWING_NO_PASTE=1` | Does not turn on bracketed paste (pasted text then arrives as ordinary keys). |
| `TERM` | As usual for ncurses. `xterm-256color` is a good value. |
| `LANG` / `LC_ALL` | Must select a UTF-8 locale (e.g. `C.UTF-8` or `en_US.UTF-8`) so that box-drawing characters and accented letters render correctly. |

# Your first program

```c
#include <nswing.h>

static void on_click(ActionEvent *e, void *data) {
    JLabel *label = data;
    jlabel_set_text(label, "Hello from the terminal!");
}

int main(void) {
    JFrame *frame = jframe_new("My first window");
    jframe_set_default_close_operation(frame, JFrame_EXIT_ON_CLOSE);

    JLabel *label = jlabel_new_align("Press the button", SwingConstants_CENTER);
    JButton *button = jbutton_new("OK");
    jbutton_add_action_listener(button, on_click, label);

    JPanel *south = jpanel_new(); /* FlowLayout by default */
    jcontainer_add(south, button);

    jframe_add_with_constraints(frame, label, BorderLayout_CENTER);
    jframe_add_with_constraints(frame, south, BorderLayout_SOUTH);
    jframe_set_size(frame, 40, 8);
    jframe_set_location_relative_to(frame, NULL); /* center on screen */
    jframe_set_visible(frame, true);
    return nswing_main_loop(); /* runs until the last window closes */
}
```

The same program in Swing, for comparison:

```java
JFrame frame = new JFrame("My first window");
frame.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
JLabel label = new JLabel("Press the button", SwingConstants.CENTER);
JButton button = new JButton("OK");
button.addActionListener(e -> label.setText("Hello from the terminal!"));
JPanel south = new JPanel();
south.add(button);
frame.add(label, BorderLayout.CENTER);
frame.add(south, BorderLayout.SOUTH);
frame.setSize(400, 160);
frame.setLocationRelativeTo(null);
frame.setVisible(true);
```

Line by line:

1. `jframe_new` creates a top-level window. Its content pane has a `BorderLayout`, as in Swing.
2. `JFrame_EXIT_ON_CLOSE` makes the main loop end when this window is closed, with `[×]`, Ctrl+Q or `nswing_exit`.
3. Listeners are a **function pointer plus a `void *` user-data pointer**. The pointer is whatever your callback needs. Here it is the label, which a Java lambda would have captured.
4. `jframe_add_with_constraints(frame, comp, constraints)` is `frame.add(comp, constraints)`. The `_c` suffix means "with constraints".
5. `nswing_main_loop()` starts the event loop. It initializes ncurses (if needed), paints, dispatches keyboard, mouse, timer and `invokeLater` events, and returns the exit code when the last `EXIT_ON_CLOSE` window closes or `nswing_exit(code)` is called. The terminal is always restored on exit, including on `Ctrl+C` and on fatal errors.

Run it, press Tab to move the focus, Enter or Space to press the button, and Ctrl+Q to close. You can also click with the mouse.

# Core concepts

This chapter explains the ideas that the rest of the manual relies on. Read it once even if you know Swing well.

## Naming: how Swing maps to C

| Swing | NcurSwing | Rule |
|---|---|---|
| `new JButton("OK")` | `jbutton_new("OK")` | Constructor: `<class>_new` |
| `new JLabel("x", SwingConstants.RIGHT)` | `jlabel_new_align("x", SwingConstants_RIGHT)` | Overloaded constructors get a descriptive suffix |
| `button.setText("x")` | `jbutton_set_text(button, "x")` | Method: `<class>_<method>`, receiver first |
| `button.isSelected()` | `jcheckbox_is_selected(button)` | `is`/`get`/`set` keep their prefix |
| `JFrame.EXIT_ON_CLOSE` | `JFrame_EXIT_ON_CLOSE` | Constants: `Class_NAME` |
| `KeyEvent.VK_ENTER` | `VK_ENTER` | Key codes have the same names and values as Swing |
| `Color.RED` | `Color_RED` | |
| `panel.add(c)` | `jcontainer_add(panel, c)` | Methods inherited from `Container` |
| `c.setEnabled(false)` | `jcomponent_set_enabled(c, false)` | Methods inherited from `JComponent` |

## Objects and "inheritance"

C has no classes, so NcurSwing uses the classic "struct with a vtable" technique. Every widget struct starts with a `JComponent`, and every class has a static table of function pointers (paint, preferred size, key handling, mouse handling, layout, destroy, ...). That gives you two kinds of functions:

- **Class functions** take the exact type: `jlabel_set_text(JLabel *, ...)`, `jtable_get_selected_row(JTable *)`.
- **Inherited functions** take `void *` and accept **any** widget: everything named `jcomponent_*`, `jcontainer_*`, `jtextcomponent_*` and `abstractbutton_*`.

```c
JButton *b = jbutton_new("Save");
jcomponent_set_enabled(b, false); /* JComponent method on a JButton  */
jcomponent_set_tool_tip_text(b, "Save the file");
abstractbutton_set_mnemonic(b, 'S'); /* AbstractButton method            */
jbutton_set_mnemonic(b, 'S');        /* same thing, with the class name  */
```

Because inherited functions accept `void *`, the compiler cannot type-check them. Instead, **every call checks the object at run time**. Each object carries a magic number and a class descriptor. If you pass something that is not a widget, a widget that was already destroyed, or the wrong class (for example a `JList` to a `jtable_*` function), the program restores the terminal and stops with a clear message such as:

```
NcurSwing: jtable_get_selected_row: expected JTable but got JList
```

This turns most memory errors into an immediate, readable failure instead of silent corruption.

Some Swing classes are the same C type with different behavior. They are `typedef`s of each other, so all their functions apply:

| C type | Also usable as |
|---|---|
| `JTextField` | `JTextComponent`, `JTextArea`, `JPasswordField`, `JFormattedTextField` (the `jtextcomponent_*` functions accept all of them) |
| `AbstractButton` | `JButton`, `JToggleButton`, `JCheckBox`, `JRadioButton`, `JMenuItem`, `JMenu`, `JCheckBoxMenuItem`, `JRadioButtonMenuItem` |
| `JComponent` | `JPanel`, `Box`, `JMenuBar`, `JToolBar`, `JDesktopPane` |
| `NswWindow` | `JFrame`, `JDialog`, `JPopupMenu` (the `jframe_*` functions apply to dialogs) |
| `ListModel` | `DefaultListModel`, `ComboBoxModel` |
| `TableModel` | `DefaultTableModel`, `AbstractTableModel` |

To ask an object what it is: `jcomponent_get_class_name(c)` returns `"JButton"`, `"JTable"` and so on.

## Memory ownership

C has no garbage collector, so you need to know who frees what. The rules are short and consistent:

1. **A window owns everything inside it.** When a `JFrame` or `JDialog` is disposed (or the program exits), it destroys its content pane, all descendants, its menu bar and its listeners. You **never** free individual components that are inside a window.
2. **Layout managers and borders are freed by their last user.** A container frees its layout (`jcontainer_set_layout`, `jpanel_new_layout`) and a component frees its border (`jcomponent_set_border`) when they are destroyed or replaced. They can be shared, as in Swing: the same border on several components, or one layout for several containers. Each user counts, and the last one frees it. Compound and titled borders also count as users of the borders inside them. `border_free` and `layoutmanager_free` are only for objects nobody uses; the program stops with a message if one is still in use.
3. **A component destroyed from inside a listener is safe.** A "Remove" button can destroy itself (or its panel) from its own action listener. The component is taken out of the tree and its contents are freed at once, but its memory is only released when the current event is over, so the library can safely see that it was destroyed.
4. **Views own the models they create**, and they take ownership of a model you pass them **if no other view uses it yet** (your own listeners on the model do not count):
   - `jlist_new(NULL)`, `jtable_new_data(...)` and `jtree_new_root(...)` create a model, and the view frees it.
   - `jtable_new(model)` with a fresh model: the table now owns it.
   - If the same model is attached to a second view, it is freed when the **last** view using it is destroyed.
   - A `DefaultTreeModel` frees its whole node tree. Remove nodes through the model (`defaulttreemodel_remove_node_from_parent`) and then free them yourself; if you change nodes directly, call `treemodel_reload` before anything else.
   - A `SpinnerModel` can be shared by several `JSpinner`s; the last one frees it.
   - A model that no view ever used is freed with `listmodel_free`, `tablemodel_free`, `treemodel_free` or `spinnermodel_free`. Calling them on a model that a view still shows stops the program with a message (instead of a double free later).
5. **Removing is not freeing.** `jcontainer_remove(parent, child)` detaches the child and gives it back to you. Add it somewhere else or call `jcomponent_destroy(child)`. `jcontainer_remove_all(parent)` **does** destroy the children.
6. **Things that live outside the component tree are yours to free:**
   - `ButtonGroup` (`buttongroup_free`).
   - `Timer` (`timer_free`).
   - `SwingWorker` (`swingworker_free`; a running worker is freed when it finishes).
   - `Action`s: see below; `action_free` stops the program with a message if a button, menu item or key binding still uses the action.
   - `JFileChooser` (`jfilechooser_free`).
   - Strings returned by `joptionpane_show_input_dialog` (`free`).
   - `Action`s (`action_free`). Components that use an `Action` do not own it, because one `Action` is usually shared by a menu item, a toolbar button and a key binding. Create your actions once, keep them for the life of the program, and free them (if you want to) only after every component using them is gone.
7. **Cell editors are reference counted.** A `JTable` or `JTree` that receives a `CellEditor` keeps a reference to it, and the editor is freed when the last table or tree using it is destroyed. One editor can serve several columns and several tables. `celleditor_free` is only for an editor you created and never gave to anybody.
8. **Client properties are not owned.** `jcomponent_put_client_property(c, key, ptr)` stores the pointer as it is; what it points to stays yours.

## Strings

- All strings are **UTF-8** `const char *`. Widths are computed in terminal cells, so accented letters, CJK characters and symbols such as `▶` and `✓` work.
- Single characters (mnemonics, `key_char`, echo characters) are `wchar_t`, e.g. `'S'` or `L'ñ'`.
- **Setters copy.** `jlabel_set_text(l, buf)` copies `buf`, so you can reuse or free your buffer immediately.
- **Getters return a borrowed pointer.** `jtextfield_get_text(t)` returns a `const char *` that belongs to the component and stays valid **until the next change** to that component. To keep it, copy it:

```c
char *name = strdup(jtextfield_get_text(name_field)); /* now it is yours */
/* ... */
free(name);
```

- `tablemodel_get_value_at` and `jtable_get_value_at` return a pointer into a **rotating set of 16 internal buffers** when the model computes the value on the fly. It is safe to use several results in one expression (for example as arguments to one `snprintf`), but do not keep them across many calls. Copy what you need to keep.

## The event loop (EDT)

`nswing_main_loop()` is the Event Dispatch Thread. It is a single thread that:

1. waits (with `poll`) for keyboard/mouse input, timer deadlines or `invokeLater` requests,
2. dispatches each event to the right component and listeners,
3. lays out what was invalidated (`revalidate`) and repaints what changed (`repaint`), and
4. flushes the screen.

**All your listeners run on the EDT**, one at a time, exactly as in Swing. That gives you the same two golden rules:

- **Do not block the EDT.** A listener that sleeps or does a long computation freezes the UI. Use a `Timer` for periodic work and a `SwingWorker` for long work (see *Threads*).
- **Only touch components from the EDT.** From another thread, use `swingutilities_invoke_later` or the `SwingWorker` callbacks.

Modal dialogs run a **nested** event loop. `jdialog_set_visible(dlg, true)`, `joptionpane_show_*` and `jfilechooser_show_*` do not return until the dialog closes, but the screen keeps repainting and timers keep firing meanwhile. This is exactly Swing's behavior and lets you write natural sequential code:

```c
if (joptionpane_show_confirm_dialog(frame,
                                    "Delete the file?",
                                    "Confirm",
                                    JOptionPane_YES_NO_OPTION) == JOptionPane_YES_OPTION) {
    delete_file();
}
```

Related functions:

| Function | Purpose |
|---|---|
| `nswing_main_loop()` | Runs the EDT; returns the exit code |
| `nswing_exit(code)` | Like `System.exit`: ends the loop (the loop returns `code`) |
| `nswing_init()` | Optional; called automatically the first time it is needed |
| `nswing_shutdown()` | Restores the terminal; called automatically at exit |
| `swingutilities_is_event_dispatch_thread()` | `true` when called from the EDT |

## Listeners

Swing has two kinds of listeners, and NcurSwing represents them in two ways.

**Single-method listeners** (`ActionListener`, `ItemListener`, `ChangeListener`, `ListSelectionListener`, `TreeSelectionListener`, `CaretListener`, `AdjustmentListener`, `TableModelListener`, `PropertyChangeListener`...) are a plain function pointer. You register the function **together with a user-data pointer** that is passed back on every call:

```c
static void on_save(ActionEvent *e, void *data) {
    App *app = data; /* whatever you registered */
    save_document(app);
}
/* ... */
jbutton_add_action_listener(save_button, on_save, app);
```

The `void *data` is the C replacement for the variables a Java lambda or inner class would capture. The usual pattern is a struct with your application state (often `static`, so it lives for the whole program) and a pointer to it passed to every listener. All the examples in `examples/` follow this pattern with a `typedef struct { ... } App;`.

**Multi-method listeners** (`KeyListener`, `MouseListener`, `MouseMotionListener`, `FocusListener`, `WindowListener`, `DocumentListener`, `CellEditorListener`) are a struct of function pointers plus a `user_data` field. You fill in only the methods you need, which gives you Swing's `KeyAdapter`/`MouseAdapter` for free:

```c
static void key_pressed(KeyEvent *e, void *data){...}

KeyListener kl = {
    .key_pressed = key_pressed,
    .user_data = app
};
jcomponent_add_key_listener(text_field, &kl); /* the struct is copied */
```

The struct is **copied** when you register it, so a local variable is enough. Give it a name and set one field per line:

```c
FocusListener focus_listener = {
    .focus_lost = validate,
    .user_data = app,
};
jcomponent_add_focus_listener(field, &focus_listener);
```

Multi-method `add` functions return an **id** that you pass to the matching `remove` function. Single-method listeners are removed by giving the same function and data again (e.g. `abstractbutton_remove_action_listener(b, fn, data)`).

Listeners are called in the order they were added. If a listener needs to destroy the very component that fired the event (for example a "close tab" button inside the tab), do it with `swingutilities_invoke_later` so that the destruction happens after the listener returns.

## Models, views and renderers (MVC)

As in Swing, the data-heavy components separate **model** (the data), **view** (the component) and **renderer** (how one cell is painted).

| View | Default model (stores data) | Custom model (you supply functions) | Renderer |
|---|---|---|---|
| `JList` | `DefaultListModel` | `listmodel_new_custom(&ListModelFns, data)` | `ListCellRenderer` |
| `JComboBox` | `DefaultListModel` | same | (uses the list renderer) |
| `JTable` | `DefaultTableModel` | `tablemodel_new_custom(&TableModelFns, data)` | `TableCellRenderer` |
| `JTree` | `DefaultTreeModel` + `DefaultMutableTreeNode` | `treemodel_new_custom(&TreeModelFns, data)` | — |
| `JSpinner` | `spinnernumbermodel_new`, `spinnerlistmodel_new`, `spinnerdatemodel_new` | — | — |

`JTable` and `JTree` also have **cell editors**: the component shown over a cell while the user edits it (see *Cell editors*).

A custom model is the equivalent of extending `AbstractListModel`/`AbstractTableModel`. You pass a struct of callbacks plus a `void *data`, and the view **asks** you for the values it needs to paint, only for the visible rows. That is how `examples/big_table.c` shows a table with one million rows without storing them. When your data changes, tell the views by calling the `fire` functions (`listmodel_fire_contents_changed`, `tablemodel_fire_table_data_changed`, `treemodel_reload`...), exactly as in Swing.

## Sizes, layout and repainting

- Every component has a **preferred size** computed from its content (text length, number of columns, rows...). You can override it with `jcomponent_set_preferred_size(c, w, h)`, and set minimum/maximum sizes the same way.
- Layout managers position the children of a container when needed. After changing something that affects sizes, such as adding or removing components, call `jcomponent_revalidate(c)`. Text setters call it for you when the preferred size changes.
- `jcomponent_repaint(c)` schedules a repaint. Setters already repaint, so you only need it after custom painting.
- `jframe_pack(frame)` sizes the window to its preferred size; `jframe_set_size` sets it explicitly. `jframe_set_extended_state(frame, JFrame_MAXIMIZED_BOTH)` makes it fill the terminal, and it follows terminal resizes.

## Client properties and property changes

Every component can carry your own data under a name, like `putClientProperty` in Swing. It is the C way of attaching something to a widget without a global table:

```c
static void on_color(ActionEvent *e, void *data) {
    Color *c = jcomponent_get_client_property(e->source, "color");
    jcomponent_set_background(((App *)data)->preview, *c);
}
/* ... */
static Color colors[] = {Color_RED, Color_GREEN};
static const char *names[] = {"Red", "Green"};
for (int i = 0; i < 2; i++) {
    JButton *b = jbutton_new(names[i]);
    jcomponent_put_client_property(b, "color", &colors[i]); /* the pointer is stored, not copied */
    jbutton_add_action_listener(b, on_color, app);          /* one listener for every button */
}
```

Putting `NULL` removes the property. (`jcomponent_set_user_data`, from 0.3.0, is still there: it is one unnamed property.)

A **`PropertyChangeListener`** hears about changes to a component's properties. It receives the name of the property and the old and new value, in text form (`"true"`, `"42"`, `"Save"`) and, for pointer properties, as `old_object` / `new_object`:

```c
static void on_prop(PropertyChangeEvent *e, void *data) {
    if (strcmp(e->property_name, "enabled") == 0) {
        update_toolbar(data);
    }
}
jcomponent_add_property_change_listener(save_button, on_prop, app); /* every property */
int id = jcomponent_add_property_change_listener_for(field, "value", on_value, app); /* only one */
jcomponent_remove_property_change_listener(field, id);
```

These properties fire events: `enabled`, `visible`, `focusable`, `opaque`, `background`, `foreground`, `font`, `name`, `toolTipText`, `border`, `text` (labels and buttons), `selected` (buttons and check boxes), `editable` (text components), `value` (a `JFormattedTextField` that commits a new value) and every client property, under its own key. As in Swing, nothing is fired when the new value equals the old one. Your own components can fire their properties with `jcomponent_fire_property_change(c, "level", old, new)`. `examples/properties.c` shows a live log of the events.


# Windows: JFrame and JDialog

## JFrame

A `JFrame` is a top-level window drawn with a double border, a centered title and a `[×]` close box. Windows can overlap, and clicking a window that is behind brings it to the front. (Internal frames inside a `JDesktopPane` can also be dragged and resized with the mouse.)

```c
JFrame *f = jframe_new("Customers");
jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
jframe_set_size(f, 80, 24);               /* columns x rows */
jframe_set_location_relative_to(f, NULL); /* center on the terminal */
/* or: jframe_set_location(f, 2, 1); */
/* or: jframe_set_extended_state(f, JFrame_MAXIMIZED_BOTH);  fill the terminal */
jframe_set_visible(f, true);
```

| Function | Swing equivalent |
|---|---|
| `jframe_new(title)` | `new JFrame(title)` |
| `jframe_set_title / jframe_get_title` | `setTitle / getTitle` |
| `jframe_set_size(f, w, h)` | `setSize` |
| `jframe_pack(f)` | `pack()`: size to the preferred size of the contents |
| `jframe_set_location(f, x, y)` | `setLocation` |
| `jframe_set_location_relative_to(f, c)` | `setLocationRelativeTo` (NULL = center on screen) |
| `jframe_set_extended_state(f, JFrame_MAXIMIZED_BOTH)` | `setExtendedState`; follows terminal resizes |
| `jframe_set_visible / jframe_is_visible` | `setVisible / isVisible` |
| `jframe_set_default_close_operation(f, op)` | `setDefaultCloseOperation` |
| `jframe_set_undecorated(f, true)` | `setUndecorated` (no border or title) |
| `jframe_get_content_pane / jframe_set_content_pane` | `getContentPane / setContentPane` |
| `jframe_add(f, c)` / `jframe_add_with_constraints(f, c, constraints)` | `add(c)` / `add(c, constraints)`: adds to the content pane |
| `jframe_set_layout(f, layout)` | `setLayout`: sets the content pane's layout |
| `jframe_set_jmenu_bar(f, bar)` | `setJMenuBar` |
| `jframe_set_default_button(f, b)` | `getRootPane().setDefaultButton(b)`: Enter presses it |
| `jframe_get_focus_owner(f)` | `getFocusOwner()` |
| `jframe_add_window_listener(f, &wl)` | `addWindowListener` (returns an id) |
| `jframe_dispose(f)` | `dispose()`: destroys the window and everything in it |

Like in Swing, the **content pane** is a `JPanel` with a `BorderLayout`. `jframe_add`, `jframe_add_with_constraints` and `jframe_set_layout` operate on it, and so does `jcontainer_add(frame, c)` when you pass the frame itself.

### Close operations

| Constant | What `[×]` / Ctrl+Q does |
|---|---|
| `JFrame_HIDE_ON_CLOSE` (default, like Swing) | Hides the window |
| `JFrame_DISPOSE_ON_CLOSE` | Destroys the window |
| `JFrame_EXIT_ON_CLOSE` | Ends `nswing_main_loop` |
| `JFrame_DO_NOTHING_ON_CLOSE` | Nothing: you decide in `window_closing` |

`nswing_main_loop` also returns when no visible window is left.

### Asking before closing

The classic "save changes?" pattern uses `DO_NOTHING_ON_CLOSE` plus a `WindowListener`:

```c
static void on_closing(WindowEvent *e, void *data) {
    App *app = data;
    if (!app->modified) {
        nswing_exit(0);
        return;
    }
    int r = joptionpane_show_confirm_dialog(e->window,
                                            "Save changes before quitting?",
                                            "Quit",
                                            JOptionPane_YES_NO_CANCEL_OPTION);
    if (r == JOptionPane_YES_OPTION) {
        save(app);
        nswing_exit(0);
    } else if (r == JOptionPane_NO_OPTION) {
        nswing_exit(0);
    }
    /* CANCEL or Esc: stay open */
}
/* ... */
jframe_set_default_close_operation(frame, JFrame_DO_NOTHING_ON_CLOSE);
WindowListener window_listener = {
    .window_closing = on_closing,
    .user_data = app,
};
jframe_add_window_listener(frame, &window_listener);
```

`WindowListener` has `window_opened`, `window_closing`, `window_closed`, `window_activated` and `window_deactivated`. `examples/notepad.c` shows the whole pattern.

## JDialog

A `JDialog` is a window with an owner frame. It is drawn with a drop shadow, and Esc closes it. It can be **modal** (it blocks the code that shows it, and input to other windows, until it is closed) or **modeless**.

All the `jframe_*` functions also work on dialogs, and there are `jdialog_*` aliases for the common ones: `jdialog_add`, `jdialog_add_with_constraints`, `jdialog_pack`, `jdialog_set_size`, `jdialog_dispose`, `jdialog_get_content_pane`, `jdialog_set_default_button`, `jdialog_set_location_relative_to`, `jdialog_set_default_close_operation`.

### A modal dialog that returns a result

This is the standard way to build a custom input dialog. The dialog is shown with `jdialog_set_visible(dlg, true)`, which **does not return until the dialog is hidden**. The buttons just record the answer and hide the dialog. After `set_visible` returns you read the fields and then dispose the dialog.

```c
typedef struct {
    JDialog *dlg;
    JTextField *user;
    JPasswordField *pass;
    bool ok;
} Login;

static void login_ok(ActionEvent *e, void *d) {
    Login *l = d;
    l->ok = true;
    jframe_set_visible(l->dlg, false);
}
static void login_cancel(ActionEvent *e, void *d) {
    Login *l = d;
    jframe_set_visible(l->dlg, false);
}

/* Returns true and fills user/pass if the user pressed "Sign in". */
static bool ask_login(JFrame *owner, char *user, size_t ulen, char *pass, size_t plen) {
    Login l = {0};
    l.dlg = jdialog_new(owner, "Sign in", true); /* true = modal */
    l.user = jtextfield_new(18);
    l.pass = jpasswordfield_new(18);

    JPanel *form = jpanel_new_layout(gridlayout_new_gaps(2, 2, 1, 1));
    jcomponent_set_border(form, borderfactory_create_empty_border(1, 1, 1, 1));
    jcontainer_add(form, jlabel_new_align("User:", SwingConstants_RIGHT));
    jcontainer_add(form, l.user);
    jcontainer_add(form, jlabel_new_align("Password:", SwingConstants_RIGHT));
    jcontainer_add(form, l.pass);

    JPanel *buttons = jpanel_new();
    JButton *ok = jbutton_new("Sign in");
    JButton *cancel = jbutton_new("Cancel");
    jbutton_add_action_listener(ok, login_ok, &l);
    jbutton_add_action_listener(cancel, login_cancel, &l);
    jcontainer_add(buttons, ok);
    jcontainer_add(buttons, cancel);

    jdialog_add_with_constraints(l.dlg, form, BorderLayout_CENTER);
    jdialog_add_with_constraints(l.dlg, buttons, BorderLayout_SOUTH);
    jdialog_set_default_button(l.dlg, ok); /* Enter = Sign in */
    jdialog_set_default_close_operation(l.dlg, JFrame_HIDE_ON_CLOSE);
    jdialog_pack(l.dlg);
    jdialog_set_location_relative_to(l.dlg, owner);

    jdialog_set_visible(l.dlg, true); /* blocks here */

    if (l.ok) {
        snprintf(user, ulen, "%s", jtextfield_get_text(l.user));
        snprintf(pass, plen, "%s", jpasswordfield_get_password(l.pass));
    }
    jdialog_dispose(l.dlg); /* frees the dialog and its children */
    return l.ok;
}
```

Notice that the `Login` struct can live on the stack, because the function does not return while the dialog is open.

### Modeless dialogs

A modeless dialog (`jdialog_new(owner, title, false)`) returns from `set_visible` immediately and stays open next to the main window, like a tool palette. Create it once, keep the pointer, and use `HIDE_ON_CLOSE` so that you can show it again later. See `examples/dialogs.c`.

# Layout managers

Layout managers work exactly as in Swing. Every container has one, and it decides the position and size of the children based on their preferred, minimum and maximum sizes and on the constraints you give to `jcontainer_add_with_constraints`. All gaps and insets are in cells.

| Layout | Constructor | Constraints for `jcontainer_add_with_constraints` |
|---|---|---|
| `FlowLayout` | `flowlayout_new()`, `flowlayout_new_align(FlowLayout_LEFT)`, `flowlayout_new_full(align, hgap, vgap)` | none |
| `BorderLayout` | `borderlayout_new()`, `borderlayout_new_gaps(hgap, vgap)` | `BorderLayout_NORTH` / `SOUTH` / `EAST` / `WEST` / `CENTER` |
| `GridLayout` | `gridlayout_new(rows, cols)`, `gridlayout_new_gaps(rows, cols, hgap, vgap)` | none (fills row by row) |
| `BoxLayout` | `boxlayout_new(container, BoxLayout_X_AXIS / Y_AXIS)` | none |
| `CardLayout` | `cardlayout_new()`, `cardlayout_new_gaps(h, v)` | the card name (a string) |
| `GridBagLayout` | `gridbaglayout_new()` | `&GridBagConstraints` (copied) |
| absolute | `NULL` | none; use `jcomponent_set_bounds` |

Set the layout with `jpanel_new_layout(layout)` or `jcontainer_set_layout(container, layout)`. `jpanel_new()` uses a `FlowLayout`, as in Swing. **The container takes ownership of the layout.**

## FlowLayout

Places components in a row, using their preferred sizes, and wraps to the next row when there is no room. Default alignment is `CENTER` with a horizontal gap of 1 and no vertical gap.

```c
JPanel *buttons = jpanel_new_layout(flowlayout_new_full(FlowLayout_RIGHT, 2, 0));
jcontainer_add(buttons, jbutton_new("OK"));
jcontainer_add(buttons, jbutton_new("Cancel"));
```

Alignments: `FlowLayout_LEFT`, `CENTER`, `RIGHT`, `LEADING`, `TRAILING`. You can change them later with `flowlayout_set_alignment`, `flowlayout_set_hgap` and `flowlayout_set_vgap`.

## BorderLayout

Five regions. `NORTH` and `SOUTH` get their preferred height and the full width. `EAST` and `WEST` get their preferred width and the remaining height. `CENTER` gets everything else. This is the layout of every content pane, and the backbone of most windows: toolbar at the north, status bar at the south, main view in the center.

```c
JPanel *p = jpanel_new_layout(borderlayout_new());
jcontainer_add_with_constraints(p, toolbar, BorderLayout_NORTH);
jcontainer_add_with_constraints(p, jscrollpane_new(table), BorderLayout_CENTER);
jcontainer_add_with_constraints(p, status_label, BorderLayout_SOUTH);
```

`BorderLayout_PAGE_START`, `PAGE_END`, `LINE_START` and `LINE_END` are also defined.

## GridLayout

A grid of equal cells, filled row by row. It is ideal for keypads, button grids and simple two-column forms.

```c
JPanel *keys = jpanel_new_layout(gridlayout_new_gaps(4, 3, 1, 0)); /* 4 rows, 3 cols */
for (int i = 1; i <= 9; i++) {
    char t[4];
    snprintf(t, sizeof t, "%d", i);
    jcontainer_add(keys, jbutton_new(t));
}
```

If `rows` is 0 the number of rows is computed from the number of components, and the same goes for `cols`.

## BoxLayout and Box

Stacks components horizontally (`BoxLayout_X_AXIS`) or vertically (`BoxLayout_Y_AXIS`), respecting their maximum sizes and alignment, like Swing's `BoxLayout`. The `Box` helpers create invisible fillers:

| Function | Purpose |
|---|---|
| `box_create_horizontal_box()` / `box_create_vertical_box()` | A container with a `BoxLayout` |
| `box_create_horizontal_glue()` / `vertical_glue()` / `glue()` | Expands to take extra space |
| `box_create_horizontal_strut(w)` / `vertical_strut(h)` | Fixed gap |
| `box_create_rigid_area(w, h)` | Fixed-size empty block |

```c
JPanel *col = jpanel_new();
jcontainer_set_layout(col, boxlayout_new(col, BoxLayout_Y_AXIS));
jcontainer_add(col, jlabel_new("Options"));
jcontainer_add(col, jcheckbox_new("Auto save"));
jcontainer_add(col, box_create_vertical_strut(1));
jcontainer_add(col, jcheckbox_new("Backups"));
jcontainer_add(col, box_create_vertical_glue()); /* pushes the rest up */

/* a toolbar-like row with a button pushed to the right */
Box *row = box_create_horizontal_box();
jcontainer_add(row, jbutton_new("New"));
jcontainer_add(row, jbutton_new("Open"));
jcontainer_add(row, box_create_horizontal_glue());
jcontainer_add(row, jbutton_new("Help"));
```

To make all the buttons of a vertical box equally wide, give them an unlimited maximum width: `jcomponent_set_maximum_size(b, NSW_INFINITE, 1)`. `jcomponent_set_alignment_x/y` controls how a narrower component is aligned (`Component_LEFT_ALIGNMENT`, `CENTER_ALIGNMENT`, `RIGHT_ALIGNMENT`).

## CardLayout

Shows one child at a time, like a deck of cards. Each card is added with a name, and you switch cards by name or sequentially. It is perfect for wizards and for "pages" selected from a list.

```c
CardLayout *cards = cardlayout_new();
JPanel *deck = jpanel_new_layout(cards);
jcontainer_add_with_constraints(deck, page_general(), "general");
jcontainer_add_with_constraints(deck, page_network(), "network");
jcontainer_add_with_constraints(deck, page_advanced(), "advanced");

cardlayout_show(cards, deck, "network");
cardlayout_next(cards, deck); /* also: first, last, previous */
```

Keep the `CardLayout *` pointer (it is still owned by the panel) to switch cards later. `examples/layouts.c` uses a `CardLayout` to show one demo per layout.

## GridBagLayout

`GridBagLayout` is the most flexible layout and the one to use for real forms. Each component occupies one or more cells of a grid, and a `GridBagConstraints` struct says where, how big, how extra space is shared, and how the component sits inside its cells.

```c
GridBagConstraints c = gridbagconstraints_default(); /* Swing's default values */
```

| Field | Meaning | Default |
|---|---|---|
| `gridx`, `gridy` | Column and row of the top-left cell (`GridBagConstraints_RELATIVE` = next to the previous one) | `RELATIVE` |
| `gridwidth`, `gridheight` | Number of cells spanned (`GridBagConstraints_REMAINDER` = up to the end of the row/column) | 1 |
| `weightx`, `weighty` | How extra space is distributed among columns/rows (0 = never grow) | 0 |
| `fill` | `NONE`, `HORIZONTAL`, `VERTICAL`, `BOTH`: whether the component grows to fill its area | `NONE` |
| `anchor` | Where a smaller component sits: `CENTER`, `NORTH`, `NORTHEAST`, `EAST`, ..., `LINE_START`, `LINE_END` | `CENTER` |
| `insets` | External padding `{top, left, bottom, right}` | `{0,0,0,0}` |
| `ipadx`, `ipady` | Internal padding added to the preferred size | 0 |

All constants are prefixed `GridBagConstraints_`. The struct is **copied** by `jcontainer_add_with_constraints`, so you can reuse one variable for every component.

A typical two-column form, with labels aligned to the right and fields that grow:

```c
static void add_row(JPanel *form, int row, const char *label, void *field) {
    GridBagConstraints c = gridbagconstraints_default();
    c.gridx = 0;
    c.gridy = row;
    c.anchor = GridBagConstraints_EAST;
    c.insets = insets_make(0, 0, 0, 1); /* 1 column after the label */
    jcontainer_add_with_constraints(form, jlabel_new(label), &c);

    c = gridbagconstraints_default();
    c.gridx = 1;
    c.gridy = row;
    c.weightx = 1.0; /* the field column takes extra width */
    c.fill = GridBagConstraints_HORIZONTAL;
    jcontainer_add_with_constraints(form, field, &c);
}

JPanel *form = jpanel_new_layout(gridbaglayout_new());
add_row(form, 0, "Name:", jtextfield_new(20));
add_row(form, 1, "Email:", jtextfield_new(20));
add_row(form, 2, "Phone:", jformattedtextfield_new_mask("(###) ###-####"));

/* a text area that spans both columns and grows in both directions */
GridBagConstraints c = gridbagconstraints_default();
c.gridx = 0;
c.gridy = 3;
c.gridwidth = GridBagConstraints_REMAINDER;
c.weightx = 1;
c.weighty = 1;
c.fill = GridBagConstraints_BOTH;
c.insets.top = 1;
jcontainer_add_with_constraints(form, jscrollpane_new(jtextarea_new(4, 30)), &c);
```

Tips:

- A row or column only grows if at least one of its components has a non-zero weight. If no component has weight, the whole grid stays centered at its preferred size.
- Use `fill` to make a component grow inside its cell, and `anchor` to place it when it does not grow.
- A small helper like `gbc(x, y, w, h, wx, wy, fill, anchor)` makes long forms much shorter. See `examples/gridbag.c`.

## Absolute positioning (null layout)

With a `NULL` layout, nothing is positioned automatically. You call `jcomponent_set_bounds(c, x, y, w, h)` for each child, with coordinates relative to the container. It is useful for games, diagrams and custom canvases, but forms built this way do not adapt to resizing.

```c
JPanel *p = jpanel_new_layout(NULL);
JButton *b = jbutton_new("Click");
jcomponent_set_bounds(b, 4, 2, 12, 1);
jcontainer_add(p, b);
```

## Combining layouts

Real windows nest panels, each with the simplest layout that fits. A common recipe:

- The content pane uses a **BorderLayout**: menu bar or toolbar at the north, main view in the center, status bar at the south.
- The main view is a **JSplitPane** or a **JTabbedPane**.
- Forms are **GridBagLayout** panels.
- Button rows are **FlowLayout(RIGHT)** panels added to the south of a dialog.

# Borders

Borders draw a frame around a component and add insets. They are created with `BorderFactory` functions, and **each component owns its border** (create a new one per component).

| Function | Result |
|---|---|
| `borderfactory_create_line_border(color)` | Single line `┌─┐` |
| `borderfactory_create_styled_border(color, style)` | `BorderStyle_SINGLE`, `DOUBLE` `╔═╗`, `ROUNDED` `╭─╮`, `HEAVY` `┏━┓`, `ASCII` `+-+` |
| `borderfactory_create_etched_border()` | Two-tone line |
| `borderfactory_create_empty_border(top, left, bottom, right)` | Invisible padding |
| `borderfactory_create_titled_border(title)` | Line with a title: `┌ Title ──┐` |
| `borderfactory_create_titled_border_around(border, title)` | Title on any border |
| `borderfactory_create_compound_border(outside, inside)` | Two borders nested |

```c
jcomponent_set_border(panel, borderfactory_create_titled_border("Shipping address"));
jcomponent_set_border(form, borderfactory_create_empty_border(1, 2, 1, 2));
jcomponent_set_border(
    deck,
    borderfactory_create_compound_border(borderfactory_create_line_border(Color_INHERIT),
                                         borderfactory_create_empty_border(0, 1, 0, 1)));
```

`Color_INHERIT` uses the Look & Feel's border color. `border_get_insets(b, c)` tells you how much space a border takes.

# Basic components

## Common JComponent properties

Every widget supports these functions (they take `void *`):

| Function | Notes |
|---|---|
| `jcomponent_set_visible / is_visible / is_showing` | Hidden components take no space in the layout |
| `jcomponent_set_enabled / is_enabled` | Disabled components are drawn grayed out and ignore input |
| `jcomponent_set_focusable / is_focusable` | Whether Tab can reach it |
| `jcomponent_request_focus(c)` | Moves the keyboard focus (and scrolls it into view) |
| `jcomponent_has_focus(c)` | |
| `jcomponent_transfer_focus / transfer_focus_backward` | Like Tab / Shift+Tab from this component |
| `jcomponent_set_preferred_size / minimum_size / maximum_size` | In cells |
| `jcomponent_set_bounds / get_bounds / get_x / get_y / get_width / get_height` | Bounds relative to the parent |
| `jcomponent_get_location_on_screen` | |
| `jcomponent_set_foreground / set_background` | A `Color_*` value; `Color_INHERIT` = use the parent / Look & Feel |
| `jcomponent_set_font_style` | `Font_BOLD`, `Font_UNDERLINE`, `Font_REVERSE`, `Font_DIM`, `Font_ITALIC` (OR them together) |
| `jcomponent_set_opaque` | Opaque components paint their background |
| `jcomponent_set_border` | See *Borders* |
| `jcomponent_set_tool_tip_text` | See *Tooltips* |
| `jcomponent_set_name / get_name` | A free-form name, handy in shared listeners |
| `jcomponent_set_user_data / get_user_data` | Like `putClientProperty`: attach any pointer |
| `jcomponent_get_parent / get_top_level_ancestor` | |
| `jcomponent_repaint / revalidate` | |
| `jcomponent_destroy` | Frees a component that is not inside a window, or removes and frees one that is |

## JLabel

A read-only text. It supports several lines (`\n`), horizontal and vertical alignment, colors and styles.

```c
JLabel *title = jlabel_new_align("Monthly report", SwingConstants_CENTER);
jcomponent_set_font_style(title, Font_BOLD | Font_UNDERLINE);
jcomponent_set_foreground(title, Color_BRIGHT_CYAN);

JLabel *status = jlabel_new(" Ready");
jlabel_set_text(status, " 3 files saved");
```

A label can provide a **mnemonic for another component**, which is how Swing forms let you jump to a field with Alt+letter:

```c
JTextField *name = jtextfield_new(20);
JLabel *l = jlabel_new("Name:");
jlabel_set_displayed_mnemonic(l, 'N'); /* N is underlined */
jlabel_set_label_for(l, name);         /* Alt+N focuses the field */
```

## Buttons

`JButton`, `JToggleButton`, `JCheckBox` and `JRadioButton` are all `AbstractButton`s. They share these functions, which are available both as `abstractbutton_*` and with each class prefix (`jbutton_*`, `jcheckbox_*`, ...):

| Function | Notes |
|---|---|
| `_set_text / _get_text` | |
| `_set_mnemonic(b, 'S')` | First matching letter is underlined; Alt+S presses the button |
| `_set_action_command / _get_action_command` | Defaults to the text |
| `_set_selected / _is_selected` | Toggle, check box and radio button state |
| `_do_click(b)` | Presses it programmatically |
| `_add_action_listener(b, fn, data)` | Fired on press (Enter, Space, click, mnemonic) |
| `_add_item_listener(b, fn, data)` | Fired when the selected state changes (`ItemEvent_SELECTED` / `DESELECTED`) |
| `_add_change_listener(b, fn, data)` | Any state change |

```c
JButton *save = jbutton_new("Save");
jbutton_set_mnemonic(save, 'S');
jbutton_add_action_listener(save, on_save, app);
jframe_set_default_button(frame, save); /* Enter anywhere in the window */

JCheckBox *wrap = jcheckbox_new_selected("Word wrap", true);
if (jcheckbox_is_selected(wrap)) {
    ...

        JToggleButton *bold = jtogglebutton_new("Bold");
}
```

An action listener receives an `ActionEvent` with `source` (the button), `action_command`, `modifiers` and `when`. One listener can serve many buttons by switching on `e->action_command` or `e->source`:

```c
static void on_digit(ActionEvent *e, void *data) {
    Calculator *calc = data;
    append_digit(calc, e->action_command[0]);
}
```

### Radio buttons and ButtonGroup

Radio buttons become mutually exclusive when they are added to a `ButtonGroup`. The group is not a component: add the buttons to a panel too, and free the group at the end.

```c
ButtonGroup *size = buttongroup_new();
const char *names[] = {"Small", "Medium", "Large"};
for (int i = 0; i < 3; i++) {
    JRadioButton *r = jradiobutton_new_selected(names[i], i == 1);
    buttongroup_add(size, r);
    jcontainer_add(panel, r);
}
/* ... */
AbstractButton *sel = buttongroup_get_selection(size);
if (sel != NULL) {
    printf("%s\n", abstractbutton_get_text(sel));
} else {
    printf("(none)\n");
}
/* ... */
buttongroup_free(size); /* after nswing_main_loop returns */
```

The arrow keys move the focus between the radio buttons, and Space selects the focused one.

## Text components

All text components share the `jtextcomponent_*` functions:

| Function | Notes |
|---|---|
| `jtextcomponent_set_text / get_text` | `get_text` is borrowed: copy it to keep it |
| `jtextcomponent_get_length` | In characters |
| `jtextcomponent_set_caret_position / get_caret_position` | Character offsets |
| `jtextcomponent_select(t, start, end) / select_all` | |
| `jtextcomponent_get_selection_start / end / get_selected_text` | |
| `jtextcomponent_replace_selection(t, text)` | Inserts at the caret if there is no selection |
| `jtextcomponent_cut / copy / paste` | Clipboard shared by all fields; copying also reaches the system clipboard (see *Clipboard and pasting*) |
| `jtextcomponent_undo / redo / can_undo` | Unlimited undo per component |
| `jtextcomponent_set_editable / is_editable` | |
| `jtextcomponent_add_document_listener(t, &dl)` | `insert_update`, `remove_update`, `changed_update` |
| `jtextcomponent_add_caret_listener(t, fn, data)` | `CaretEvent` with `dot` and `mark` |
| `jtextcomponent_set_document_filter(t, &filter)` | Decides what every change really does (see *DocumentFilter*) |

Built-in editing keys: arrows, Home/End, Shift+arrows to select, Ctrl+Left/Right by word, Ctrl+A select all, Ctrl+C/X/V, Ctrl+Z/Y, Ctrl+U/K (delete to start/end of line), Backspace/Delete, and mouse selection with double click (word) and triple click (all).

### JTextField and JPasswordField

```c
JTextField *search = jtextfield_new(25); /* 25 columns wide */
JTextField *city = jtextfield_new_text("Madrid", 20);
jtextfield_add_action_listener(search, on_search, app); /* fired on Enter */

const char *q = jtextfield_get_text(search);

JPasswordField *pw = jpasswordfield_new(20); /* shows • or * */
const char *secret = jpasswordfield_get_password(pw);
jpasswordfield_set_echo_char(pw, L'*');
```

To react while the user types (live filtering, validation), use a `DocumentListener`:

```c
static void on_text_changed(DocumentEvent *e, void *data) {
    apply_filter(data);
}

DocumentListener dl = {.insert_update = on_text_changed,
                       .remove_update = on_text_changed,
                       .user_data = app};
jtextfield_add_document_listener(filter_field, &dl);
```

### JTextArea

A multi-line editor. Put it inside a `JScrollPane` for scrolling.

```c
JTextArea *area = jtextarea_new(10, 60); /* rows, columns */
jtextarea_set_line_wrap(area, true);
jtextarea_set_wrap_style_word(area, true); /* wrap at word boundaries */
jtextarea_set_tab_size(area, 4);
jtextarea_set_tab_inserts(area, true); /* Tab inserts \t instead of moving focus */
jframe_add_with_constraints(frame, jscrollpane_new(area), BorderLayout_CENTER);

jtextarea_append(area, "a new line\n");
jtextarea_insert(area, "start: ", 0);
jtextarea_replace_range(area, "X", 3, 5);

int caret = jtextcomponent_get_caret_position(area);
int line = jtextarea_get_line_of_offset(area, caret);
int col = caret - jtextarea_get_line_start_offset(area, line);
int lines = jtextarea_get_line_count(area);
```

`jtextarea_set_text` and `jtextarea_get_text` are aliases of the `jtextcomponent_` versions. By default Tab moves the focus out of a text area, as in Swing. Call `jtextarea_set_tab_inserts(area, true)` for editor-like behavior. Shift+Tab still moves the focus backwards out of the area.

`examples/notepad.c` is a complete notepad (open/save with `JFileChooser`, find, undo, word wrap toggle, line/column status bar, context menu). It is the best reference for text work.

### JFormattedTextField

A text field that only accepts valid input, with three flavors:

```c
/* Numbers */
JFormattedTextField *age = jformattedtextfield_new_number(FormattedTextField_INTEGER, 6);
jformattedtextfield_set_range(age, 0, 120);
jformattedtextfield_set_value(age, 30);

JFormattedTextField *price = jformattedtextfield_new_number(FormattedTextField_DECIMAL, 10);
jformattedtextfield_set_decimals(price, 2);
double p = jformattedtextfield_get_value(price);

/* Masks (MaskFormatter) */
JFormattedTextField *phone = jformattedtextfield_new_mask("(###) ###-####");
JFormattedTextField *date = jformattedtextfield_new_mask("##/##/####");

/* Custom validator */
static bool valid_email(const char *text, void *data) {
    return strchr(text, '@') != NULL;
}
JFormattedTextField *email = jformattedtextfield_new_validator(valid_email, NULL, 25);
```

Mask characters: `#` digit, `U` letter (converted to upper case), `L` letter (to lower case), `A` letter or digit, `?` any letter, `H` hexadecimal digit, `*` anything. Any other character is a literal that the caret skips.

When the field **loses focus**, the text is **committed** if it is valid or **reverted** to the last valid value if it is not, as in Swing's `COMMIT_OR_REVERT` policy. While the edited text is invalid it is shown in red, and Esc reverts it immediately. `jformattedtextfield_is_edit_valid(f)` tells you whether the current text is valid (for masks: complete), and `jformattedtextfield_commit_edit(f)` forces a commit.

Every time a new value is committed (by the user or by `jformattedtextfield_set_value`), the field fires the **`"value"` property**, exactly like Swing's `JFormattedTextField`. That is the right place to react to a new, valid number:

```c
static void on_price(PropertyChangeEvent *e, void *data) {
    recalculate_total(data); /* e->new_value is the new text, e.g. "12.50" */
}
jcomponent_add_property_change_listener_for(price, "value", on_price, app);
```

### DocumentFilter: controlling what can be typed

A `DocumentFilter` sits between the user and the text. **Every** change goes through it: typing, Backspace and Delete, cut and paste, a pasted block from the terminal, `set_text`, `jtextarea_append`... The filter receives the change that was requested and decides what really happens by calling the `filterbypass_*` functions. If it calls nothing, the change is rejected.

Three ready-made filters cover the common cases:

```c
DocumentFilter max = documentfilter_max_length(20); /* never more than 20 characters */
DocumentFilter up = documentfilter_upper_case();    /* everything becomes upper case */
DocumentFilter dig = documentfilter_digits_only();  /* other characters are dropped */
jtextcomponent_set_document_filter(name, &max);     /* the struct is copied */
jtextcomponent_set_document_filter(name, NULL);     /* removes it */
```

Writing your own is a matter of one or two functions. This one keeps a product code in upper case, only allows letters, digits and `-`, and never lets it pass 8 characters:

```c
static void code_replace(FilterBypass *fb, int offset, int length, const char *text, void *data) {
    char clean[64];
    size_t k = 0;
    for (const char *p = text; *p && k < sizeof clean - 1; p++) {
        if (isalnum((unsigned char)*p) || *p == '-') {
            clean[k] = (char)toupper((unsigned char)*p);
            k++;
        }
    }
    clean[k] = 0;
    int room = 8 - (filterbypass_get_length(fb) - length); /* what fits after the change */
    if (room < 0) {
        room = 0;
    }
    if ((int)k > room) {
        clean[room] = 0; /* cut what does not fit */
    }
    filterbypass_replace(fb, offset, length, clean); /* do the (modified) change */
}
static void code_insert(FilterBypass *fb, int offset, const char *text, void *data) {
    code_replace(fb, offset, 0, text, data);
}
/* ... */
DocumentFilter code_filter = {
    .insert_string = code_insert,
    .replace = code_replace,
};
jtextcomponent_set_document_filter(code, &code_filter);
```

| Method | Called for | Default when `NULL` |
|---|---|---|
| `insert_string(fb, offset, text, data)` | Typing or pasting with no selection | Calls `replace` if it exists, otherwise inserts |
| `remove(fb, offset, length, data)` | Backspace, Delete, Ctrl+U/K, cut | Removes |
| `replace(fb, offset, length, text, data)` | Typing or pasting over a selection, `set_text` | Replaces |

Inside the filter, `filterbypass_insert_string`, `filterbypass_remove` and `filterbypass_replace` change the text directly (they do not call the filter again), `filterbypass_get_length` returns the current length in characters, and `filterbypass_get_component` returns the text component. The caret ends after the last text the filter inserted.

Offsets and lengths are in **characters**, not bytes. Undo works as usual: Ctrl+Z undoes what the filter really did. Mask fields (`jformattedtextfield_new_mask`) already control every character and ignore filters.

A filter decides what the text *can contain*. To check that a *finished* value is acceptable before the user leaves the field (an age between 18 and 120, a valid e-mail), use an `InputVerifier` (see *Focus*). `examples/validation.c` uses both.

### Clipboard and pasting

Ctrl+C / Ctrl+X copy into a clipboard shared by every text component of the program, and **also into the system clipboard** through the terminal (the OSC 52 escape sequence). The user can then paste in any other program, even when your application runs on a remote machine over ssh. It works in xterm, kitty, iTerm2, WezTerm, Windows Terminal, foot, Alacritty and tmux (with `set -g set-clipboard on`). Terminals that do not support it simply ignore it.

Pasting from the desktop is done by the terminal itself (Ctrl+Shift+V, the middle button, Cmd+V...). NcurSwing turns on *bracketed paste*, so it knows that the text was pasted and not typed:

- the whole block is inserted as **one edit** (one Ctrl+Z removes it), through the `DocumentFilter` if there is one;
- line breaks inside it are text: they never press the default button or a menu shortcut;
- over a component that is not a text field (a list, a combo box), the characters are typed for type-ahead search, without the line breaks.

From code:

```c
clipboard_set_contents("text to copy");   /* also sent to the system clipboard */
const char *s = clipboard_get_contents(); /* what Ctrl+V would paste (borrowed) */
clipboard_set_system_enabled(false);      /* keep copies inside the program */
```

`NSWING_OSC52=0` turns the system copy off from the shell. The program cannot *read* the system clipboard (terminals do not allow it, for security reasons): what comes from outside arrives through a paste. `examples/clipboard.c` shows all of this.

## JSeparator

```c
jcontainer_add(panel, jseparator_new()); /* ──────── */
jcontainer_add(panel, jseparator_new_orientation(SwingConstants_VERTICAL)); /* │ */
```


# Lists and combo boxes

## JList

A `JList` shows a column of items and lets the user select one or several. As in Swing, the data lives in a **ListModel**, and the list is a view of it. Put the list in a `JScrollPane` so that it can scroll.

### Creating a list

```c
/* 1. From an array (a DefaultListModel is created and owned by the list) */
const char *fruits[] = {"Apple", "Banana", "Cherry", "Grape"};
JList *list = jlist_new_items(fruits, 4);

/* 2. With your own DefaultListModel, which you can modify later */
DefaultListModel *model = defaultlistmodel_new();
defaultlistmodel_add_element(model, "Apple");
defaultlistmodel_add_element(model, "Banana");
JList *list2 = jlist_new(model); /* the list takes ownership of the model */

/* 3. Empty list with an internal DefaultListModel */
JList *list3 = jlist_new(NULL);
DefaultListModel *m3 = jlist_get_model(list3);

jlist_set_visible_row_count(list, 8); /* preferred height when inside a JScrollPane */
jframe_add_with_constraints(frame, jscrollpane_new(list), BorderLayout_CENTER);
```

### DefaultListModel

| Function | Notes |
|---|---|
| `defaultlistmodel_add_element(m, s)` | Appends (the string is copied) |
| `defaultlistmodel_insert_element_at(m, s, i)` | |
| `defaultlistmodel_set_element_at(m, s, i)` | Replaces |
| `defaultlistmodel_remove_element_at(m, i)` / `remove_element(m, s)` | |
| `defaultlistmodel_clear(m)` | |
| `defaultlistmodel_index_of(m, s)` | -1 if absent |
| `listmodel_get_size(m)` / `listmodel_get_element_at(m, i)` | Work on every list model |

Every change notifies the views automatically.

### Selection

```c
jlist_set_selection_mode(list, ListSelectionModel_SINGLE_SELECTION);
/* or SINGLE_INTERVAL_SELECTION, or MULTIPLE_INTERVAL_SELECTION (Shift/Ctrl + click/arrows) */

int i = jlist_get_selected_index(list);         /* -1 if none */
const char *v = jlist_get_selected_value(list); /* NULL if none */

int sel[256];
int n = jlist_get_selected_indices(list, sel, 256); /* how many are selected */
for (int k = 0; k < n; k++) {
    printf("%s\n", listmodel_get_element_at(jlist_get_model(list), sel[k]));
}

jlist_set_selected_index(list, 0);
jlist_set_selection_interval(list, 2, 5);
jlist_add_selection_interval(list, 8, 9);
jlist_clear_selection(list);
jlist_ensure_index_is_visible(list, 99);
```

When you delete several selected items, delete them **from the highest index to the lowest**, so that the indices you still have to delete stay valid:

```c
int sel[256];
int n = jlist_get_selected_indices(list, sel, 256); /* ascending order */
for (int k = n - 1; k >= 0; k--) {
    defaultlistmodel_remove_element_at(model, sel[k]);
}
```

### Listening

```c
static void on_select(ListSelectionEvent *e, void *data) {
    if (e->value_is_adjusting) {
        return; /* the user is still dragging */
    }
    App *app = data;
    const char *v = jlist_get_selected_value(app->list);
    if (v != NULL) {
        jlabel_set_text(app->status, v);
    } else {
        jlabel_set_text(app->status, "(nothing selected)");
    }
}
static void on_open(ActionEvent *e, void *data) { /* Enter or double click */
    App *app = data;
    open_item(app, jlist_get_selected_index(app->list));
}
/* ... */
jlist_add_list_selection_listener(list, on_select, app);
jlist_add_action_listener(list, on_open, app);
```

Typing letters jumps to the next item that starts with them (type-ahead search). `jlist_location_to_index(list, point)` converts mouse coordinates to an index, which is useful inside a `MouseListener`.

### Custom list models

For large or computed data, write a custom model instead of copying everything into a `DefaultListModel`. You give two functions, and the list calls them only for the rows it paints:

```c
static int squares_size(void *data) {
    return 1000000;
}
static const char *squares_get(void *data, int i) {
    static char buf[64];
    snprintf(buf, sizeof buf, "%d² = %lld", i + 1, (long long)(i + 1) * (i + 1));
    return buf;
}
static const ListModelFns squares_fns = {
    .get_size = squares_size,
    .get_element_at = squares_get,
};

JList *list = jlist_new(listmodel_new_custom(&squares_fns, NULL));
```

When your underlying data changes, call `listmodel_fire_contents_changed(m, first, last)`, `listmodel_fire_interval_added(m, first, last)` or `listmodel_fire_interval_removed(m, first, last)` so that the list updates. You can also observe any list model with `listmodel_add_list_data_listener`.

### Cell renderers

A renderer paints one cell. It receives a `Graphics` already clipped to the cell, the value, the index, whether it is selected or focused, and the width:

```c
static void fruit_renderer(Graphics *g,
                           JList *list,
                           const char *value,
                           int index,
                           bool selected,
                           bool focused,
                           int width,
                           void *data) {
    if (selected) {
        graphics_set_background(g, Color_BLUE);
        graphics_set_color(g, Color_BRIGHT_WHITE);
    } else {
        if (index % 2 == 1) {
            graphics_set_color(g, Color_CYAN); /* odd rows */
        } else {
            graphics_set_color(g, Color_YELLOW); /* even rows */
        }
    }
    graphics_fill_rect(g, 0, 0, width, 1); /* paint the background */
    char buf[128];
    if (selected) {
        snprintf(buf, sizeof buf, "▶ %s", value);
    } else {
        snprintf(buf, sizeof buf, "• %s", value);
    }
    graphics_draw_string(g, buf, 0, 0);
}
/* ... */
jlist_set_cell_renderer(list, fruit_renderer, NULL);
```

`examples/lists.c` puts all of this together: adding, deleting and moving items, multiple selection, a custom model with 10,000 rows and a renderer.

## JComboBox

A drop-down list. It opens with a click, Alt+Down or Space, and typing jumps to matching items.

```c
const char *countries[] = {"Spain", "Mexico", "Argentina"};
JComboBox *combo = jcombobox_new_items(countries, 3);
jcombobox_set_selected_index(combo, 0);
jcombobox_add_action_listener(combo, on_country, app); /* fired when the selection changes */

int i = jcombobox_get_selected_index(combo);
const char *s = jcombobox_get_selected_item(combo);
```

| Function | Notes |
|---|---|
| `jcombobox_new(model)` | `NULL` = empty combo with its own model |
| `jcombobox_add_item / insert_item_at / remove_item_at / remove_all_items` | |
| `jcombobox_get_item_count / get_item_at` | |
| `jcombobox_set_selected_index / set_selected_item` | |
| `jcombobox_set_editable(c, true)` | The user can type a value that is not in the list; `get_selected_item` returns the typed text |
| `jcombobox_set_maximum_row_count(c, n)` | Height of the drop-down |
| `jcombobox_show_popup / hide_popup` | |
| `jcombobox_add_item_listener` | `ItemEvent` with `DESELECTED` then `SELECTED` |

**Dependent combos** (the second one's items depend on the first) are just a listener on the first that refills the second:

```c
static void on_country(ActionEvent *e, void *data) {
    App *a = data;
    int c = jcombobox_get_selected_index(a->country);
    jcombobox_remove_all_items(a->city);
    for (int i = 0; c >= 0 && cities[c][i]; i++) {
        jcombobox_add_item(a->city, cities[c][i]);
    }
}
```

See `examples/combobox.c`.

# Ranges: JSlider, JSpinner, JProgressBar

## JSlider

```c
JSlider *volume = jslider_new(0, 100, 40); /* min, max, value */
jslider_set_major_tick_spacing(volume, 25);
jslider_set_minor_tick_spacing(volume, 5);
jslider_set_paint_ticks(volume, true);
jslider_set_paint_labels(volume, true);
jslider_set_snap_to_ticks(volume, false);
jslider_add_change_listener(volume, on_volume, app);

static void on_volume(ChangeEvent *e, void *data) {
    App *a = data;
    if (jslider_get_value_is_adjusting(a->volume)) {
        return; /* optional: only final values */
    }
    set_volume(jslider_get_value(a->volume));
}

JSlider *v = jslider_new_orientation(SwingConstants_VERTICAL, 0, 10, 3);
jslider_set_inverted(v, true);
```

Keys: arrows (1 step), PgUp/PgDn (a block), Home/End. The mouse can click, drag and use the wheel.

## JSpinner

A field with ▲▼ arrows for numbers or for a list of values.

```c
JSpinner *age = jspinner_new(spinnernumbermodel_new(30, 0, 120, 1)); /* value, min, max, step */
JSpinner *price = jspinner_new(spinnernumbermodel_new(9.95, 0, 1000, 0.05));
jspinner_set_decimals(price, 2);

const char *months[] = {"January", "February", "March", /* ... */ "December"};
JSpinner *month = jspinner_new(spinnerlistmodel_new(months, 12));
jspinner_set_columns(month, 10);

JSpinner *any = jspinner_new(NULL); /* unbounded integer */

double a = jspinner_get_value(age);       /* numeric value */
const char *m = jspinner_get_text(month); /* displayed text */
int mi = jspinner_get_list_index(month);
jspinner_add_change_listener(age, on_change, app);
```

Keys: Up/Down, PgUp/PgDn (10 steps), the mouse wheel, clicking ▲▼, or typing a value.

### Dates and times: SpinnerDateModel

```c
time_t now = time(NULL);
JSpinner *day = jspinner_new(spinnerdatemodel_new(now, 0, 0, Calendar_DAY_OF_MONTH));
/* value, min, max (0 = no limit), the field changed by default */

JSpinner *when = jspinner_new(spinnerdatemodel_new(now, min_date, max_date, Calendar_MINUTE));
jspinner_set_date_format(when, "%d/%m/%Y %H:%M"); /* any strftime format, default "%Y-%m-%d" */

time_t t = jspinner_get_date(when);
jspinner_set_date(when, t + 86400); /* clamped to [min, max] */
```

As in Swing's `JSpinner.DateEditor`, **Up/Down change the field under the caret**: move the caret with Left/Right onto the month, the hour or the minutes and press Up/Down (or use the wheel). The caret starts on the model's default field. Adding a month or a year keeps the day when it exists and otherwise uses the last day of the month (31 January + 1 month = 28 or 29 February), as `java.util.Calendar` does. The user can also type a whole date and press Enter or Tab; text that does not match the format, or is outside the limits, is reverted.

| Field constant | Changes | Format codes |
|---|---|---|
| `Calendar_YEAR` | years | `%Y %y` |
| `Calendar_MONTH` | months | `%m %b %B` |
| `Calendar_DAY_OF_MONTH` | days | `%d %e %j %a %A` |
| `Calendar_WEEK_OF_YEAR` | weeks | `%V %U %W` |
| `Calendar_HOUR_OF_DAY` | hours | `%H %I %p` |
| `Calendar_MINUTE` / `Calendar_SECOND` | minutes / seconds | `%M` / `%S` |

Dates are `time_t` in local time; `jspinner_get_value` also returns the date, as a `double`. The `ChangeListener` fires on every change. `examples/dates.c` has a start date, an end date that can never be earlier, and a time.

## JCalendar and JDateChooser: choosing a date

Swing has no calendar of its own; these two follow the well-known `JCalendar` library. Both work completely without a mouse.

```c
JCalendar *calendar = jcalendar_new(0);                 /* 0 = today */
jcalendar_add_action_listener(calendar, on_chosen, app); /* Enter, Space or double click */
time_t day = jcalendar_get_date(calendar);               /* local midnight */

JDateChooser *delivery = jdatechooser_new(0);            /* a field with a [▼] button */
jdatechooser_set_date_format(delivery, "%d/%m/%Y");      /* default "%Y-%m-%d" */
jdatechooser_set_min_date(delivery, time(NULL));         /* no delivery in the past */
jdatechooser_add_change_listener(delivery, on_changed, app);

time_t holiday = jdatechooser_show_dialog(frame, "Holiday", 0); /* (time_t)-1 = cancelled */
time_t christmas = calendar_make_date(2026, 12, 25);            /* month 1-12 */
```

| Key | In a JCalendar |
|---|---|
| Left / Right | Previous / next day |
| Up / Down | Previous / next week |
| PgUp / PgDn | Previous / next month (31 January + 1 month = the last day of February) |
| Home / End | Previous / next year |
| T | Today |
| Enter / Space | Choose the day (action listeners) |

In a `JDateChooser` the user types the date (Enter or leaving the field takes it; a date that does not match the format is undone) or opens the calendar with **F4**, **Alt+Down** or the button, like a combo box. In the calendar of a date chooser a single click on a day chooses it.

Days outside `set_min_date` / `set_max_date` are dimmed and cannot be chosen; today is underlined. The month and day names follow the locale, so a Spanish system shows "diciembre 2026" and "lu ma mi ju vi sá do". The week starts on Monday; `jcalendar_set_first_day_of_week(c, Calendar_SUNDAY)` changes it. `examples/calendar.c` has an order date and a delivery date that cannot be earlier.

## JProgressBar

```c
JProgressBar *bar = jprogressbar_new(0, 100);
jprogressbar_set_string_painted(bar, true); /* shows "42%" */
jprogressbar_set_value(bar, 42);
jprogressbar_set_string(bar, "Copying..."); /* custom text; NULL = percentage */
jprogressbar_set_indeterminate(bar, true);  /* animated "busy" bar */

JProgressBar *vbar = jprogressbar_new_orientation(SwingConstants_VERTICAL, 0, 100);
double pct = jprogressbar_get_percent_complete(bar); /* 0.0 .. 1.0 */
```

The fill uses Unicode eighth-blocks, so the bar moves smoothly even when it is short. To update a progress bar from a background task, use a `SwingWorker` (see *Threads*).

# JTable in depth

`JTable` is the most important data component in most business applications, so this chapter covers it in detail: creating tables, **reading the selected row**, the difference between **view and model indices**, modifying data, sorting, filtering, editing, renderers and custom models.

## The three pieces

- The **TableModel** holds the data: number of rows and columns, column names, the value of each cell, whether a cell is editable, and the column class (text, number or boolean). All values are strings (`const char *`). Numbers are written as text (`"42000"`) and booleans as `"true"`/`"false"`.
- The **JTable** is the view. It paints the visible rows, manages selection, sorting, filtering and editing, and owns a `JTableHeader`.
- An optional **renderer** paints individual cells.

Always put a table inside a `JScrollPane`. The scroll pane shows the column header at the top and scrolls the rows.

```c
jframe_add_with_constraints(frame, jscrollpane_new(table), BorderLayout_CENTER);
```

## Creating a table

### From a 2-D array

```c
const char *cols[] = {"Name", "Department", "Age"};
const char *rows[] = {
    /* rows[r * ncols + c] */
    "Ann",
    "Engineering",
    "34",
    "Louis",
    "Sales",
    "45",
    "Martha",
    "Marketing",
    "29",
};
JTable *table = jtable_new_data(cols, 3, rows, 3);
```

### With a DefaultTableModel

This is the usual choice when the user adds and removes rows:

```c
const char *cols[] = {"Name", "Department", "Age", "Salary", "Remote"};
DefaultTableModel *model = defaulttablemodel_new(cols, 5, 0); /* 0 initial rows */
defaulttablemodel_set_column_class(model, 2, ColumnClass_NUMBER);
defaulttablemodel_set_column_class(model, 3, ColumnClass_NUMBER);
defaulttablemodel_set_column_class(model, 4, ColumnClass_BOOLEAN);

const char *row1[] = {"Ann Garcia", "Engineering", "34", "42000", "true"};
defaulttablemodel_add_row(model, row1);

JTable *table = jtable_new(model); /* the table now owns the model */
```

### With a custom model (AbstractTableModel)

You supply callbacks and the table asks for values on demand. This is the right tool when the data already lives in your own structs, comes from a database or file, or is too large to copy. There is a full section on it below.

## Configuring columns and appearance

| Function | Notes |
|---|---|
| `jtable_set_column_width(t, col, w)` | Preferred width in cells |
| `jtable_get_column_width(t, col)` | |
| `jtable_set_auto_resize_mode(t, mode)` | `JTable_AUTO_RESIZE_OFF` (horizontal scrolling), `AUTO_RESIZE_LAST_COLUMN`, `AUTO_RESIZE_ALL_COLUMNS` (default) |
| `jtable_set_column_alignment(t, col, SwingConstants_RIGHT)` | Numbers are right-aligned and booleans centered by default |
| `jtable_set_show_grid / set_show_vertical_lines` | Vertical lines `│` between columns |
| `jtable_set_selection_mode(t, mode)` | `ListSelectionModel_SINGLE_SELECTION`, `SINGLE_INTERVAL_SELECTION`, `MULTIPLE_INTERVAL_SELECTION` |
| `jtable_set_cell_selection_enabled(t, true)` | Select single cells instead of whole rows |
| `jtable_set_preferred_scrollable_viewport_size(t, w, h)` | Preferred size of the visible area |
| `jtable_set_fills_viewport_height(t, true)` | The table fills the scroll pane even when it has few rows |
| `jtable_set_auto_create_row_sorter(t, true)` | Clicking a header sorts (see *Sorting*) |

The user can resize columns by dragging the border between two header cells.

## Reading the selected row

This is the question everybody asks first: *"How do I get the values of the current row?"* The answer is the same as in Swing: you ask the table for the selected **row index**, and then you read the cells.

```c
int row = jtable_get_selected_row(table); /* -1 if nothing is selected */
if (row >= 0) {
    const char *name = jtable_get_value_at(table, row, 0);
    const char *salary = jtable_get_value_at(table, row, 3);
    printf("%s earns %s\n", name, salary);
}
```

`jtable_get_selected_row` returns a **view index**: the position of the row *as displayed on screen*. `jtable_get_value_at(table, view_row, col)` takes a view index too, so the two always go together and the result is always right, even when the table is sorted or filtered.

### View index vs. model index

When the table is **sorted** or **filtered**, the order on the screen is no longer the order in the model. Row 0 on screen might be row 17 in the model. That is why there are two kinds of index:

| Index | Meaning | Used by |
|---|---|---|
| **View** index | Position on screen (after sorting and filtering) | `jtable_get_selected_row(s)`, `jtable_get_value_at`, `jtable_set_value_at`, `jtable_set_row_selection_interval`, `jtable_edit_cell_at`, `jtable_get_row_count` |
| **Model** index | Position in the `TableModel` | every `tablemodel_*` and `defaulttablemodel_*` function, your own data arrays |

Convert between them with:

```c
int model_row = jtable_convert_row_index_to_model(table, view_row);
int view_row = jtable_convert_row_index_to_view(table, model_row); /* -1 if filtered out */
```

**Rule of thumb:** whenever you go from "what the user selected" to "your data" (the model, an array of structs, a database id), convert with `jtable_convert_row_index_to_model` first. Forgetting this is the classic Swing bug: everything works until the user sorts the table, and then you edit or delete the wrong record.

```c
int v = jtable_get_selected_row(table);
if (v >= 0) {
    int m = jtable_convert_row_index_to_model(table, v);
    TableModel *model = jtable_get_model(table);
    const char *name = tablemodel_get_value_at(model, m, 0); /* model index */
    Employee *emp = &employees[m];                           /* your own array: model index */
}
```

Without sorting or filtering both indices are equal, but writing the conversion anyway costs nothing and keeps the code correct when you add sorting later.

### Several selected rows

With `MULTIPLE_INTERVAL_SELECTION` the user can select many rows with Shift and Ctrl (keyboard or mouse), and Ctrl+A selects all:

```c
int rows[1024];
int n = jtable_get_selected_rows(table, rows, 1024); /* view indices, ascending */
for (int i = 0; i < n; i++) {
    int m = jtable_convert_row_index_to_model(table, rows[i]);
    printf("%s\n", tablemodel_get_value_at(jtable_get_model(table), m, 0));
}
int count = jtable_get_selected_row_count(table);
```

With cell selection enabled, `jtable_get_selected_column(table)` gives the column of the focused cell.

### Keeping the value

`jtable_get_value_at` and `tablemodel_get_value_at` return a pointer that you must **not** keep for long: for a `DefaultTableModel` it points to the stored cell, which changes when the cell is edited; for a custom model it points to one of 16 rotating internal buffers. Use it right away or copy it:

```c
char *name = strdup(jtable_get_value_at(table, row, 0)); /* yours: free() it later */
```

Or let the model write it into your own buffer with `tablemodel_copy_value_at` (model indices). The text stays yours, and it is not cut at 511 bytes. It returns the whole length, like `snprintf`, so a result `>= sizeof buffer` means the buffer was too small:

```c
char code[32];
int model_row = jtable_convert_row_index_to_model(table, row);
tablemodel_copy_value_at(jtable_get_model(table), model_row, 0, code, sizeof code);
```

## Reacting to the user

### Selection changes: ListSelectionListener

Called every time the selection changes (arrows, mouse, Shift/Ctrl, programmatic changes). This is the place to update a "details" panel:

```c
static void on_selection(ListSelectionEvent *e, void *data) {
    App *a = data;
    int v = jtable_get_selected_row(a->table);
    if (v < 0) {
        jlabel_set_text(a->details, "No employee selected");
        return;
    }
    char buf[256];
    snprintf(buf,
             sizeof buf,
             "%s · %s · %s years",
             jtable_get_value_at(a->table, v, 0),
             jtable_get_value_at(a->table, v, 1),
             jtable_get_value_at(a->table, v, 2));
    jlabel_set_text(a->details, buf);
}
/* ... */
jtable_add_list_selection_listener(table, on_selection, app);
```

### Enter and double click: ActionListener

`jtable_add_action_listener` is called when the user presses **Enter** or **double-clicks** a row. It is the natural place to open the selected record. The event's `action_command` is `"tableAction"`.

```c
static void on_open(ActionEvent *e, void *data) {
    App *a = data;
    int v = jtable_get_selected_row(a->table);
    if (v >= 0) {
        edit_employee(a, jtable_convert_row_index_to_model(a->table, v));
    }
}
/* ... */
jtable_add_action_listener(table, on_open, app);
```

If no action listener is registered, Enter simply moves to the next row, as in Swing.

### Data changes: TableModelListener

Register it on the **model** to learn about every change: edits by the user, rows added or removed by code, and so on. Typical uses are recomputing totals and marking the document as modified.

```c
static void on_model_changed(TableModelEvent *e, void *data) {
    App *a = data;
    /* e->type: TableModelEvent_UPDATE, INSERT or DELETE
       e->first_row .. e->last_row: model rows (HEADER_ROW = structure changed)
       e->column: the column, or TableModelEvent_ALL_COLUMNS */
    a->modified = true;
    update_total(a);
}
/* ... */
tablemodel_add_table_model_listener(model, on_model_changed, app);
```

### Mouse and keyboard

A table is a `JComponent`, so `jcomponent_add_mouse_listener` and `jcomponent_add_key_listener` work on it as on any other component. For example, you can bind the Delete key to "delete rows" with an action binding:

```c
jcomponent_bind_key(table,
                    JComponent_WHEN_FOCUSED,
                    keystroke_parse("DELETE"),
                    action_new("delete", on_delete, app));
```

A right-click context menu is just `jcomponent_set_component_popup_menu(table, popup)`.

## Changing the data

### Through the model (recommended)

```c
DefaultTableModel *m = jtable_get_model(table);

const char *row[] = {"New employee", "Unassigned", "30", "20000", "false"};
defaulttablemodel_add_row(m, row);                /* append */
defaulttablemodel_insert_row(m, 0, row);          /* insert at model row 0 */
defaulttablemodel_remove_row(m, 5);               /* model index */
defaulttablemodel_set_value_at(m, "45000", 2, 3); /* value, model row, column */
defaulttablemodel_set_row_count(m, 0);            /* clear the table */
defaulttablemodel_add_column(m, "Email");
```

Every change notifies the table (and your `TableModelListener`s) automatically, and keeps the current sort and filter applied.

### Through the table (view index)

```c
jtable_set_value_at(table, "45000", view_row, 3); /* converts to the model index for you */
```

### Deleting the selected rows correctly

Deleting several rows needs two precautions: convert to model indices, and delete **from the highest model index to the lowest** so that earlier deletions do not shift the rows you still have to delete:

```c
static int desc(const void *a, const void *b) {
    return *(const int *)b - *(const int *)a;
}

static void delete_selected(JTable *table) {
    int rows[1024];
    int n = jtable_get_selected_rows(table, rows, 1024);
    if (n == 0) {
        return;
    }
    for (int i = 0; i < n; i++) {
        rows[i] = jtable_convert_row_index_to_model(table, rows[i]);
    }
    qsort(rows, (size_t)n, sizeof rows[0], desc);
    DefaultTableModel *m = jtable_get_model(table);
    for (int i = 0; i < n; i++) {
        defaulttablemodel_remove_row(m, rows[i]);
    }
}
```

### Selecting and scrolling from code

```c
jtable_set_row_selection_interval(table, 10, 10);                   /* view indices */
jcomponent_scroll_rect_to_visible(table, rectangle_make(0, 10, 1, 1)); /* make row 10 visible */
jcomponent_request_focus(table);

jtable_clear_selection(table);
jtable_select_all(table);
jtable_change_selection(table,
                        row,
                        col,
                        false,
                        false); /* like a click; toggle/extend = Ctrl/Shift */
```

After adding a row, select and show it:

```c
defaulttablemodel_add_row(m, row);
int v = jtable_convert_row_index_to_view(table, tablemodel_get_row_count(m) - 1);
if (v >= 0) { /* -1 if the current filter hides it */
    jtable_set_row_selection_interval(table, v, v);
    jcomponent_scroll_rect_to_visible(table, rectangle_make(0, v, 1, 1));
}
```

## Column classes and booleans

The column class changes how a column is shown, sorted and edited:

| Class | Display | Sorting | Editing |
|---|---|---|---|
| `ColumnClass_STRING` (default) | Left-aligned text | Alphabetical | Text editor |
| `ColumnClass_NUMBER` | Right-aligned | Numeric (`"9" < "10"`) | Text editor |
| `ColumnClass_BOOLEAN` | `[x]` / `[ ]`, centered | false before true | Space or click toggles it |

Set it with `defaulttablemodel_set_column_class(model, col, class)`, or return it from `get_column_class` in a custom model.

## Sorting

```c
jtable_set_auto_create_row_sorter(table, true); /* the user can sort: header click or F3 */
jtable_sort_by_column(table, 2, 1); /* by code: 1 ascending, -1 descending, 0 unsorted */
```

**Several columns.** As Swing's `RowSorter.setSortKeys`, a table can be sorted by up to three columns: the first key decides, and the next ones break the ties.

```c
SortKey keys[] = {
    {.column = 1, .order = 1},  /* by shop */
    {.column = 2, .order = -1}, /* then by units, the biggest first */
};
jtable_set_sort_keys(table, keys, 2);

SortKey current[JTable_MAX_SORT_KEYS];
int count = jtable_get_sort_keys(table, current, JTable_MAX_SORT_KEYS);
```

The user does the same with the header: a click on a column makes it the **first** key (ascending; another click: descending; another one: that column leaves the sort) and the previous keys move down. The header shows ▲/▼ on the first key and △/▽ on the keys that break ties.

**Without a mouse**: Left/Right choose the current column (highlighted in the header while the table has the focus) and **F3** does what a click on its header does. **Ctrl+F3** removes the sort. `jtable_toggle_sort_order(table, column)` does it from the program.

**How a column is compared** (`TableRowSorter.setComparator`): by default numbers (`ColumnClass_NUMBER`) are read with a decimal point and the rest is text. A comparator per column changes that. The ready-made ones do not depend on the system language, which on a server is often `C`:

```c
jtable_set_column_comparator(table, 2, comparator_decimal_comma, NULL); /* "1.234,50 €" */
jtable_set_column_comparator(table, 3, comparator_date, "%d/%m/%Y");    /* any strptime format */
jtable_set_column_comparator(table, 0, comparator_natural, NULL);       /* "A2" before "A10" */
jtable_set_column_comparator(table, 0, NULL, NULL);                     /* back to the default */
```

| Comparator | Reads | Not a number / not a date |
|---|---|---|
| `comparator_decimal_comma` | `1.234,50 €`, `-3,5`: `.` groups thousands, `,` is the decimal | goes first |
| `comparator_decimal_point` | `1,234.50`: the other way round | goes first |
| `comparator_date` | the format given as data (`"%d/%m/%Y"`, `"%d/%m/%Y %H:%M"`) | goes first |
| `comparator_natural` | digits as numbers, letters without case: `b1 < B2 < B10` | — |

Your own comparator receives the two texts and returns < 0, 0 or > 0 (ascending; the table reverses it for descending):

```c
static int by_length(const char *a, const char *b, void *data) {
    return (int)strlen(a) - (int)strlen(b);
}
jtable_set_column_comparator(table, 1, by_length, NULL);
```

Sorting changes only the **view**. The model keeps its order, which is why view/model conversion matters. The selection follows the selected record when the order changes.

## Filtering

A `RowFilter` is a function that receives the **model** and a **model row** and returns `true` to show the row:

```c
static bool filter_rows(TableModel *m, int model_row, void *data) {
    App *a = data;
    const char *q = jtextfield_get_text(a->filter);
    if (!*q) {
        return true; /* empty filter: show all */
    }
    for (int c = 0; c < tablemodel_get_column_count(m); c++) {
        if (strcasestr(tablemodel_get_value_at(m, model_row, c), q)) {
            return true;
        }
    }
    return false;
}
static void on_filter_changed(DocumentEvent *e, void *data) {
    App *a = data;
    jtable_set_row_filter(a->table, filter_rows, a); /* re-applies the filter */
}
/* ... */
DocumentListener dl = {.insert_update = on_filter_changed,
                       .remove_update = on_filter_changed,
                       .user_data = app};
jtextfield_add_document_listener(app->filter, &dl);
```

(`strcasestr` needs `#define _GNU_SOURCE` before the includes on glibc, or write your own case-insensitive search.)

`jtable_set_row_filter(table, NULL, NULL)` removes the filter. `jtable_get_row_count(table)` returns the number of **visible** rows, and `tablemodel_get_row_count(model)` the total.

## Editing cells

Cells are edited in place. By default the editor is a text field; *Cell editors* below shows how to use a combo box, a spinner or any component instead.

| Action | Effect |
|---|---|
| **F2**, **double click**, or start **typing** | Start editing the focused cell (typing replaces the content) |
| **Enter** | Commit: the model's `set_value_at` is called |
| **Tab** / **Shift+Tab** | Commit and move to the next / previous cell |
| **Up** / **Down** | Commit and move to the row above / below (text editors) |
| Moving the focus away | Commit (or cancel, if the editor refuses the value) |
| **Esc** | Cancel |
| **Space** or click on a boolean cell | Toggle it |

What can be edited:

- **DefaultTableModel**: every column is editable by default. Use `defaulttablemodel_set_column_editable(model, col, false)` for read-only columns.
- **`jtable_new_data`**: same as `DefaultTableModel`.
- **Custom model**: only the cells for which `is_cell_editable` returns `true`. If you leave it `NULL`, nothing is editable.

From code:

| Function | Swing |
|---|---|
| `jtable_edit_cell_at(t, view_row, col)` | `editCellAt`; `false` if the cell is not editable |
| `jtable_is_editing(t)` | `isEditing` |
| `jtable_get_editing_row(t)` / `jtable_get_editing_column(t)` | `getEditingRow` / `getEditingColumn` (-1 when not editing) |
| `jtable_get_editor_component(t)` | `getEditorComponent` |
| `jtable_stop_cell_editing(t)` | `getCellEditor().stopCellEditing()`; `false` if the editor refused the value |
| `jtable_cancel_cell_editing(t)` | `getCellEditor().cancelCellEditing()` |

Call `jtable_stop_cell_editing` before reading the table to save it (a "Save" button, closing the window...), so that a value still being typed is not lost.

**Validating edits:** the simplest way is a validating editor (see below): the editor stays open until the value is right. With a custom model, `set_value_at` is also where the edited text arrives, so you can convert it there.

## Cell editors (TableCellEditor)

A **cell editor** creates the component shown over the cell while it is edited, and turns its content back into the text stored in the model. NcurSwing has the `DefaultCellEditor` family ready to use, and you can write your own.

```c
const char *depts[] = {"Sales", "IT", "HR", "Legal"};
jtable_set_column_cell_editor(table, 1, defaultcelleditor_new_combo(depts, 4, false));
jtable_set_column_cell_editor(table, 3, defaultcelleditor_new_spinner(18, 70, 1, 0));
jtable_set_column_cell_editor(table, 5, defaultcelleditor_new_mask("(###) ###-####"));
jtable_set_default_editor(table,
                          ColumnClass_NUMBER, /* every NUMBER column */
                          defaultcelleditor_new_number(FormattedTextField_INTEGER, 0, 999999));
```

| Constructor | Editor | Refuses |
|---|---|---|
| `defaultcelleditor_new_text()` | `JTextField` (the default) | nothing |
| `defaultcelleditor_new_combo(items, n, editable)` | `JComboBox`; editable lets the user type other values | nothing |
| `defaultcelleditor_new_spinner(min, max, step, decimals)` | `JSpinner` with a number model | text that is not a number in [min, max] |
| `defaultcelleditor_new_list_spinner(items, n)` | `JSpinner` with a list model | nothing |
| `defaultcelleditor_new_number(kind, min, max)` | integer/decimal `JFormattedTextField` (min = max: no range) | text out of range |
| `defaultcelleditor_new_mask(mask)` | `JFormattedTextField` with a mask | an incomplete mask |
| `defaultcelleditor_new_validated(fn, data)` | `JFormattedTextField` with your `TextValidator` | text for which `fn` returns `false` |

The editor for a cell is chosen as in Swing: the **column's** editor (`jtable_set_column_cell_editor`), otherwise the editor for the **column class** (`jtable_set_default_editor`), otherwise a text field. Boolean columns are toggled in place unless you give them an editor. `jtable_get_cell_editor(t, row, col)` returns the editor that would be used.

**Keys inside an editor.** Enter commits, Esc cancels and Tab commits and moves, for every editor. Up and Down commit and move in text editors, but **belong to the component** in combo boxes and spinners (they choose the item or step the value); press Enter to save. In a combo box, Alt+Down or F4 opens the list, and choosing an item from it commits at once. When an editor refuses the value, Enter does nothing (the terminal beeps) and the editor stays open until the value is right or the user presses Esc.

**Clicks to start.** Text editors start with a double click, combo boxes with a single click (as in Swing). Change it with `celleditor_set_click_count_to_start(editor, n)`.

**Sharing.** One editor can be given to several columns and several tables: each use keeps a reference, and the editor is freed with the last table that uses it. Do not free it yourself.

### Writing your own editor

Fill a `CellEditorFns` with two functions, and optionally a third one that validates:

```c
/* the "Remote" column ("yes"/"no") is edited with a check box */
static JComponent *
remote_component(void *data, JComponent *owner, const char *value, int row, int col) {
    return (JComponent *)jcheckbox_new_selected("remote", strcmp(value, "yes") == 0);
}
static const char *remote_value(void *data, JComponent *editor) {
    if (jcheckbox_is_selected((JCheckBox *)editor)) {
        return "yes";
    }
    return "no";
}
/* ... */
static const CellEditorFns fns = {.get_component = remote_component, .get_value = remote_value};
jtable_set_column_cell_editor(table, 6, celleditor_new_custom(&fns, NULL));
```

| Function | Swing | Notes |
|---|---|---|
| `get_component(data, owner, value, row, col)` | `getTableCellEditorComponent` | Creates a **new** component showing `value`. The table destroys it when editing ends |
| `get_value(data, editor)` | `getCellEditorValue` | The text to store. It may point into the component or a static buffer |
| `stop(data, editor)` (optional) | `stopCellEditing` | Return `false` to refuse the value; the editor stays open |
| `free_data(data)` (optional) | — | Frees `data` when the editor itself is freed |

The component can be anything, even a panel with several fields: the focus goes to its first focusable child. Keys the component does not use (Enter, Esc, Tab...) end the editing as described above.

### CellEditorListener

To know when an edit ends, for example to save the data or update a total:

```c
static void on_saved(ChangeEvent *e, void *data) {
    update_totals(data);
} /* e->source = the JTable */
static void on_cancelled(ChangeEvent *e, void *data) {
    set_status(data, "Cancelled");
}
CellEditorListener editor_listener = {
    .editing_stopped = on_saved,
    .editing_canceled = on_cancelled,
    .user_data = app,
};
celleditor_add_cell_editor_listener(editor, &editor_listener);
```

`examples/cell_editors.c` has a table where each of its eight columns is edited differently.

## Cell renderers

A `TableCellRenderer` paints one cell. It receives the cell's text, its selected/focused state, its **view** row and column, and its width. The `Graphics` comes prepared with the default colors for that state, so you only change what you need:

```c
static void salary_renderer(Graphics *g,
                            JTable *t,
                            const char *value,
                            bool selected,
                            bool focused,
                            int row,
                            int col,
                            int width,
                            void *data) {
    if (col == 3 && !selected) { /* color salaries */
        double s = atof(value);
        if (s >= 40000) {
            graphics_set_color(g, Color_BRIGHT_GREEN);
        } else if (s < 25000) {
            graphics_set_color(g, Color_BRIGHT_RED);
        }
    }
    graphics_fill_rect(g, 0, 0, width, 1); /* background */
    char buf[64];
    if (col == 3) {
        snprintf(buf, sizeof buf, "%*s", width, value); /* right-aligned */
    } else if (col == 4) {
        if (strcmp(value, "true") == 0) {
            snprintf(buf, sizeof buf, " [x]");
        } else {
            snprintf(buf, sizeof buf, " [ ]");
        }
    } else {
        snprintf(buf, sizeof buf, "%s", value);
    }
    graphics_draw_string(g, buf, 0, 0);
}
/* ... */
jtable_set_default_renderer(table, salary_renderer, NULL);
```

One renderer is used for all columns; switch on `col` to treat them differently. To get the **model** row inside a renderer, use `jtable_convert_row_index_to_model(t, row)`.

A renderer can also be given to **one column** (`TableColumn.setCellRenderer` in Swing). It takes priority over the table's default renderer:

```c
static void stars(Graphics *g,
                  JTable *t,
                  const char *value,
                  bool selected,
                  bool focused,
                  int row,
                  int col,
                  int width,
                  void *data) {
    graphics_fill_rect(g, 0, 0, width, 1);
    int stars = atoi(value);
    for (int i = 0; i < 5; i++) {
        if (i < stars) {
            graphics_draw_char(g, L'★', 1 + i, 0); /* full star */
        } else {
            graphics_draw_char(g, L'☆', 1 + i, 0); /* empty star */
        }
    }
}
jtable_set_column_cell_renderer(table, 7, stars, NULL); /* NULL renderer: back to the default */
```

## Custom table models (AbstractTableModel)

In a real application your data usually lives in your own structs. Instead of copying it into a `DefaultTableModel` and keeping two copies in sync, write a custom model that reads your structs directly. This is exactly what extending `AbstractTableModel` does in Swing.

```c
typedef struct {
    char name[64];
    char dept[32];
    int age;
    double salary;
    bool remote;
} Employee;
typedef struct {
    Employee *items;
    int count;
    int capacity;
} EmployeeList;

static int emp_rows(void *d) {
    EmployeeList *list = d;
    return list->count;
}
static int emp_cols(void *d) {
    return 5;
}
static const char *emp_col_name(void *d, int c) {
    static const char *names[] = {"Name", "Department", "Age", "Salary", "Remote"};
    return names[c];
}
/* Write numbers into buf and return it; return stored strings directly. */
static const char *emp_value(void *d, int r, int c, char *buf, size_t n) {
    EmployeeList *list = d;
    Employee *e = &list->items[r];
    switch (c) {
        case 0:
            return e->name;
        case 1:
            return e->dept;
        case 2:
            snprintf(buf, n, "%d", e->age);
            return buf;
        case 3:
            snprintf(buf, n, "%.0f", e->salary);
            return buf;
        case 4:
            if (e->remote) {
                return "true";
            }
            return "false";
    }
    return "";
}
static bool emp_editable(void *d, int r, int c) {
    return c != 0;
} /* name is read-only */
static void emp_set(void *d, const char *v, int r, int c) {
    EmployeeList *list = d;
    Employee *e = &list->items[r];
    switch (c) {
        case 1:
            snprintf(e->dept, sizeof e->dept, "%s", v);
            break;
        case 2: {
            int a = atoi(v);
            if (a > 0 && a < 120) {
                e->age = a;
            }
        } break; /* validation */
        case 3:
            e->salary = atof(v);
            break;
        case 4:
            e->remote = strcmp(v, "true") == 0;
            break;
    }
}
static int emp_class(void *d, int c) {
    if (c == 2 || c == 3) {
        return ColumnClass_NUMBER; /* age, salary: right-aligned, numeric order */
    }
    if (c == 4) {
        return ColumnClass_BOOLEAN; /* remote: drawn as [x] */
    }
    return ColumnClass_STRING;
}
static const TableModelFns employee_fns = {
    .get_row_count = emp_rows,
    .get_column_count = emp_cols,
    .get_column_name = emp_col_name,
    .get_value_at = emp_value,
    .is_cell_editable = emp_editable,
    .set_value_at = emp_set,
    .get_column_class = emp_class,
};

static EmployeeList staff;
TableModel *model = tablemodel_new_custom(&employee_fns, &staff);
JTable *table = jtable_new(model);
```

The `TableModelFns` fields, in order:

| Field | Required | Meaning |
|---|---|---|
| `get_row_count(data)` | yes | Number of rows |
| `get_column_count(data)` | yes | Number of columns |
| `get_column_name(data, col)` | no | `NULL` gives "A", "B", "C"... |
| `get_value_at(data, row, col, buf, bufsize)` | yes | Text of a cell. Either return a pointer to your own string, or write into `buf` (512 bytes) and return `buf` |
| `is_cell_editable(data, row, col)` | no | `NULL` = read-only table |
| `set_value_at(data, value, row, col)` | no | Called when an edit is committed. `value` is only valid during the call, so copy it |
| `get_column_class(data, col)` | no | `NULL` = all `ColumnClass_STRING` |

The `row` passed to these callbacks is always a **model** index, i.e. an index into your array.

**When you change your data yourself**, tell the table, exactly as with `fireTable...` in Swing:

```c
staff.items[staff.count] = new_employee;
staff.count++;
tablemodel_fire_table_rows_inserted(model, staff.count - 1, staff.count - 1);

/* removing index i */
memmove(&staff.items[i], &staff.items[i + 1], sizeof(Employee) * (size_t)(staff.count - i - 1));
staff.count--;
tablemodel_fire_table_rows_deleted(model, i, i);

tablemodel_fire_table_rows_updated(model, i, i); /* row i changed */
tablemodel_fire_table_cell_updated(model, i, 3); /* one cell changed */
tablemodel_fire_table_data_changed(model);       /* anything changed */
tablemodel_fire_table_structure_changed(model);  /* columns changed */
```

Edits made by the user through the table (via `set_value_at`) are notified automatically.

A custom model is also how you show huge or computed data: `examples/big_table.c` shows **one million rows** that are computed when painted and never stored.

## A complete example

The program below puts everything in this chapter together:

- a custom model over an array of structs;
- sorting, live filtering and in-place editing;
- a details label that follows the selection;
- Enter or double click to show the selected record;
- adding and deleting rows (with correct view → model conversion);
- a total that is recomputed when the data changes.

```c
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <nswing.h>

typedef struct {
    char name[48];
    char dept[24];
    int age;
    double salary;
    bool remote;
} Employee;

typedef struct {
    Employee items[512];
    int count;
    TableModel *model;
    JTable *table;
    JTextField *filter;
    JLabel *details;
    JLabel *total;
} App;

/* ---------- the model ---------- */
static int rows(void *d) {
    App *app = d;
    return app->count;
}
static int cols(void *d) {
    return 5;
}
static const char *col_name(void *d, int c) {
    static const char *n[] = {"Name", "Department", "Age", "Salary", "Remote"};
    return n[c];
}
static const char *value(void *d, int r, int c, char *buf, size_t n) {
    App *app = d;
    Employee *e = &app->items[r];
    switch (c) {
        case 0:
            return e->name;
        case 1:
            return e->dept;
        case 2:
            snprintf(buf, n, "%d", e->age);
            return buf;
        case 3:
            snprintf(buf, n, "%.0f", e->salary);
            return buf;
        default:
            if (e->remote) {
                return "true";
            }
            return "false";
    }
}
static bool editable(void *d, int r, int c) {
    return true;
}
static void set_value(void *d, const char *v, int r, int c) {
    App *app = d;
    Employee *e = &app->items[r];
    switch (c) {
        case 0:
            snprintf(e->name, sizeof e->name, "%s", v);
            break;
        case 1:
            snprintf(e->dept, sizeof e->dept, "%s", v);
            break;
        case 2: {
            int a = atoi(v);
            if (a >= 16 && a <= 99) {
                e->age = a;
            }
        } break;
        case 3: {
            double s = atof(v);
            if (s >= 0) {
                e->salary = s;
            }
        } break;
        case 4:
            e->remote = strcmp(v, "true") == 0;
            break;
    }
}
static int col_class(void *d, int c) {
    if (c == 2 || c == 3) {
        return ColumnClass_NUMBER;
    }
    if (c == 4) {
        return ColumnClass_BOOLEAN;
    }
    return ColumnClass_STRING;
}
static const TableModelFns fns = {
    .get_row_count = rows,
    .get_column_count = cols,
    .get_column_name = col_name,
    .get_value_at = value,
    .is_cell_editable = editable,
    .set_value_at = set_value,
    .get_column_class = col_class,
};

/* ---------- helpers ---------- */
static void update_total(App *a) {
    double sum = 0;
    for (int i = 0; i < a->count; i++) {
        sum += a->items[i].salary;
    }
    char buf[128];
    snprintf(buf,
             sizeof buf,
             " %d of %d employees shown · total payroll %.0f",
             jtable_get_row_count(a->table),
             a->count,
             sum);
    jlabel_set_text(a->total, buf);
}
static Employee *selected_employee(App *a) {
    int v = jtable_get_selected_row(a->table); /* view index */
    if (v < 0) {
        return NULL;
    }
    int m = jtable_convert_row_index_to_model(a->table, v); /* model index = array index */
    return &a->items[m];
}

/* ---------- listeners ---------- */
static void on_selection(ListSelectionEvent *e, void *d) {
    App *a = d;
    Employee *emp = selected_employee(a);
    char buf[160];
    if (emp) {
        const char *remote = "";
        if (emp->remote) {
            remote = " (remote)";
        }
        snprintf(buf,
                 sizeof buf,
                 " %s works in %s, is %d and earns %.0f%s",
                 emp->name,
                 emp->dept,
                 emp->age,
                 emp->salary,
                 remote);
    } else {
        snprintf(buf, sizeof buf, " No employee selected");
    }
    jlabel_set_text(a->details, buf);
}
static void on_open(ActionEvent *e, void *d) {
    App *a = d;
    Employee *emp = selected_employee(a);
    if (!emp) {
        return;
    }
    char buf[200];
    snprintf(buf,
             sizeof buf,
             "%s\nDepartment: %s\nAge: %d\nSalary: %.0f",
             emp->name,
             emp->dept,
             emp->age,
             emp->salary);
    joptionpane_show_message_dialog(a->table, buf, "Employee", JOptionPane_INFORMATION_MESSAGE);
}
static void on_model_changed(TableModelEvent *e, void *d) {
    update_total(d);
    on_selection(NULL, d);
}

static bool filter_rows(TableModel *m, int r, void *d) {
    App *a = d;
    const char *q = jtextfield_get_text(a->filter);
    return !*q || strcasestr(a->items[r].name, q) || strcasestr(a->items[r].dept, q);
}
static void on_filter(DocumentEvent *e, void *d) {
    App *a = d;
    jtable_set_row_filter(a->table, filter_rows, a);
    update_total(a);
    on_selection(NULL, a); /* the selected row may have been filtered out */
}

static void on_add(ActionEvent *e, void *d) {
    App *a = d;
    if (a->count == 512) {
        return;
    }
    Employee *emp = &a->items[a->count];
    a->count++;
    snprintf(emp->name, sizeof emp->name, "New employee");
    snprintf(emp->dept, sizeof emp->dept, "Unassigned");
    emp->age = 30;
    emp->salary = 20000;
    emp->remote = false;
    tablemodel_fire_table_rows_inserted(a->model, a->count - 1, a->count - 1);
    int v = jtable_convert_row_index_to_view(a->table, a->count - 1);
    if (v >= 0) {
        jtable_set_row_selection_interval(a->table, v, v);
        jcomponent_scroll_rect_to_visible(a->table, rectangle_make(0, v, 1, 1));
        jtable_edit_cell_at(a->table, v, 0); /* start typing the name */
    }
}
static int desc(const void *x, const void *y) {
    return *(const int *)y - *(const int *)x;
}
static void on_delete(ActionEvent *e, void *d) {
    App *a = d;
    int sel[512];
    int n = jtable_get_selected_rows(a->table, sel, 512);
    if (n == 0) {
        return;
    }
    if (joptionpane_show_confirm_dialog(a->table,
                                        "Delete the selected employees?",
                                        "Delete",
                                        JOptionPane_YES_NO_OPTION) != JOptionPane_YES_OPTION) {
        return;
    }
    for (int i = 0; i < n; i++) {
        sel[i] = jtable_convert_row_index_to_model(a->table, sel[i]);
    }
    qsort(sel, (size_t)n, sizeof sel[0], desc); /* highest model index first */
    for (int i = 0; i < n; i++) {
        int m = sel[i];
        memmove(&a->items[m], &a->items[m + 1], sizeof(Employee) * (size_t)(a->count - m - 1));
        a->count--;
        tablemodel_fire_table_rows_deleted(a->model, m, m);
    }
}

int main(void) {
    static App a;
    const Employee seed[] = {
        {"Ann Garcia", "Engineering", 34, 42000, true},
        {"Louis Perez", "Sales", 45, 38000, false},
        {"Martha Lopez", "Marketing", 29, 31000, true},
        {"George Ruiz", "Engineering", 51, 56000, false},
        {"Lucy Gomez", "HR", 38, 29500, false},
        {"Paul Diaz", "Support", 24, 21000, true},
        {"Helen Torres", "Engineering", 31, 47000, true},
        {"Ray Moreno", "Sales", 40, 36000, false},
    };
    a.count = (int)(sizeof seed / sizeof seed[0]);
    memcpy(a.items, seed, sizeof seed);

    JFrame *f = jframe_new("Employees");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    a.model = tablemodel_new_custom(&fns, &a);
    a.table = jtable_new(a.model);
    jtable_set_auto_create_row_sorter(a.table, true);
    jtable_set_selection_mode(a.table, ListSelectionModel_MULTIPLE_INTERVAL_SELECTION);
    jtable_set_column_width(a.table, 0, 20);
    jtable_add_list_selection_listener(a.table, on_selection, &a);
    jtable_add_action_listener(a.table, on_open, &a);
    tablemodel_add_table_model_listener(a.model, on_model_changed, &a);
    jframe_add_with_constraints(f, jscrollpane_new(a.table), BorderLayout_CENTER);

    JPanel *top = jpanel_new_layout(flowlayout_new_full(FlowLayout_LEFT, 1, 0));
    JLabel *fl = jlabel_new("Filter:");
    a.filter = jtextfield_new(20);
    jlabel_set_displayed_mnemonic(fl, 'F');
    jlabel_set_label_for(fl, a.filter);
    DocumentListener filter_listener = {
        .insert_update = on_filter,
        .remove_update = on_filter,
        .user_data = &a,
    };
    jtextfield_add_document_listener(a.filter, &filter_listener);
    JButton *add = jbutton_new("Add");
    JButton *del = jbutton_new("Delete");
    jbutton_set_mnemonic(add, 'A');
    jbutton_set_mnemonic(del, 'D');
    jbutton_add_action_listener(add, on_add, &a);
    jbutton_add_action_listener(del, on_delete, &a);
    jcontainer_add(top, fl);
    jcontainer_add(top, a.filter);
    jcontainer_add(top, add);
    jcontainer_add(top, del);
    jframe_add_with_constraints(f, top, BorderLayout_NORTH);

    JPanel *bottom = jpanel_new_layout(gridlayout_new(2, 1));
    a.details = jlabel_new(" ");
    a.total = jlabel_new(" ");
    jcontainer_add(bottom, a.details);
    jcontainer_add(bottom, a.total);
    jframe_add_with_constraints(f, bottom, BorderLayout_SOUTH);

    update_total(&a);
    on_selection(NULL, &a);
    jframe_set_size(f, 76, 20);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    jcomponent_request_focus(a.table);
    return nswing_main_loop();
}
```

Things to try: sort by Salary, select a row and press Enter, type "eng" in the filter, press Delete with several rows selected (Shift+Down), edit an age with F2 (invalid ages are ignored by `set_value`), and watch the totals update.

`examples/table.c` shows the same ideas with a `DefaultTableModel` plus a renderer, and `examples/big_table.c` shows a computed million-row model with a "go to row" dialog.

# JTree

`JTree` shows hierarchical data with expandable nodes (`▸`/`▾`) and connecting lines (`├─ └─ │`).

## DefaultMutableTreeNode and DefaultTreeModel

```c
DefaultMutableTreeNode *root = defaultmutabletreenode_new("Company");
DefaultMutableTreeNode *eng = defaultmutabletreenode_new("Engineering");
defaultmutabletreenode_add(root, eng);
defaultmutabletreenode_add(eng, defaultmutabletreenode_new("Ann"));
defaultmutabletreenode_add(eng, defaultmutabletreenode_new("George"));
defaultmutabletreenode_add(root, defaultmutabletreenode_new("Sales"));

DefaultTreeModel *model = defaulttreemodel_new(root);
JTree *tree = jtree_new(model); /* the tree owns the model, which owns the nodes */
/* shortcut: JTree *tree = jtree_new_root(root); */

jtree_set_root_visible(tree, true);
jtree_set_shows_root_handles(tree, true);
jtree_expand_node(tree, eng);
jframe_add_with_constraints(frame, jscrollpane_new(tree), BorderLayout_CENTER);
```

A node can carry your own data: `defaultmutabletreenode_new_data(text, user_object, allows_children)`, then `defaultmutabletreenode_get_user_object(node)`.

Node functions: `_add`, `_insert`, `_remove`, `_remove_from_parent`, `_get_child_count`, `_get_child_at`, `_get_parent`, `_get_index`, `_is_leaf`, `_get_level`, `_to_string`, `_set_text`, `_set_allows_children`, `_free` (frees a whole subtree that is not in a model).

## Selection and events

```c
static void on_tree_select(TreeSelectionEvent *e, void *data) {
    DefaultMutableTreeNode *n = e->new_node; /* NULL if the selection was cleared */
    if (n) {
        printf("%s (level %d)\n",
               defaultmutabletreenode_to_string(n),
               defaultmutabletreenode_get_level(n));
    }
}
jtree_add_tree_selection_listener(tree, on_tree_select, app);
jtree_add_tree_expansion_listener(tree, on_expand, app); /* TreeExpansionEvent: node, expanded */
jtree_add_action_listener(tree, on_open_node, app);      /* Enter or double click */

DefaultMutableTreeNode *sel = jtree_get_selected_node(tree); /* getLastSelectedPathComponent() */
jtree_set_selected_node(tree, some_node);
jtree_scroll_node_to_visible(tree, some_node);
```

Keys: Up/Down move, Right expands (or goes to the first child), Left collapses (or goes to the parent), Space toggles, Home/End, typing searches, and F2 renames the node if the tree is editable.

## Changing the tree

Change the tree **through the model** so that the views are notified:

```c
DefaultMutableTreeNode *parent = jtree_get_selected_node(tree);
DefaultMutableTreeNode *child = defaultmutabletreenode_new("New node");
defaulttreemodel_insert_node_into(model,
                                  child,
                                  parent,
                                  defaultmutabletreenode_get_child_count(parent));
jtree_expand_node(tree, parent);

defaulttreemodel_remove_node_from_parent(model, node); /* detaches the node... */
defaultmutabletreenode_free(node);                     /* ...and you free it */

defaultmutabletreenode_set_text(node, "Renamed");
defaulttreemodel_node_changed(model, node);
```

If you modify many nodes directly, call `treemodel_reload(model)` once at the end.

## Editing nodes

A tree can let the user rename its nodes in place, with the same cell editors as `JTable`:

```c
jtree_set_editable(tree, true); /* F2 renames the selected node */
jtree_set_cell_editor(tree, defaultcelleditor_new_validated(valid_name, NULL)); /* optional */
```

F2 opens an editor over the selected node with its whole name selected, so typing replaces it. Enter saves, Esc cancels, and Up/Down save and move. With a validated editor, an invalid name keeps the editor open. A combo box editor (`defaultcelleditor_new_combo`) makes the user choose from a list instead.

The new text reaches the model through `treemodel_value_for_path_changed(model, node, text)` (Swing's `valueForPathChanged`). A `DefaultTreeModel` renames the node. A custom model receives it in its `value_for_path_changed` callback; without that callback the node cannot be renamed.

| Function | Swing |
|---|---|
| `jtree_set_editable(t, b)` / `jtree_is_editable(t)` | `setEditable` / `isEditable` |
| `jtree_set_cell_editor(t, editor)` | `setCellEditor` (`NULL`: text field) |
| `jtree_start_editing_at_node(t, node)` | `startEditingAtPath` |
| `jtree_stop_editing(t)` / `jtree_cancel_editing(t)` | `stopEditing` / `cancelEditing` |
| `jtree_is_editing(t)` / `jtree_get_editing_node(t)` | `isEditing` / `getEditingPath` |

To add a node and let the user name it straight away:

```c
DefaultMutableTreeNode *n = defaultmutabletreenode_new("new folder");
defaulttreemodel_insert_node_into(model, n, parent, -1);
jtree_expand_node(tree, parent);
jtree_start_editing_at_node(tree, n);
```

`examples/tree_editing.c` shows a file tree that refuses names with `/`, and a second tree edited with a combo box.

## Custom tree models

As with lists and tables, a `TreeModel` can be a set of callbacks over your own data, loaded lazily when nodes are expanded. Nodes are plain `void *` pointers that you define:

```c
typedef struct TreeModelFns {
    void *(*get_root)(void *data);
    int (*get_child_count)(void *data, void *node);
    void *(*get_child)(void *data, void *node, int index);
    bool (*is_leaf)(void *data, void *node);
    const char *(*to_string)(void *data, void *node);
    /* optional (0.4.0): the user renamed "node" in an editable JTree */
    void (*value_for_path_changed)(void *data, void *node, const char *new_value);
} TreeModelFns;

static const TreeModelFns my_fns = {.get_root = my_root_fn,
                                    .get_child_count = my_count,
                                    .get_child = my_child,
                                    .is_leaf = my_leaf,
                                    .to_string = my_text};
JTree *fs = jtree_new(treemodel_new_custom(&my_fns, my_root));
```

Fill the struct with designated initializers (`.get_root = ...`) as above, so that it keeps compiling if later versions add more optional callbacks.

`examples/tree.c` uses this to browse the file system: a directory's contents are only read when the user expands it. In the listeners, `e->new_node` and `jtree_get_selected_node` return your own node pointers.


# Containers

## JScrollPane

Wraps any component that may be bigger than the space available. Scroll bars appear when needed (by default), and the view scrolls with the wheel, the scroll bars, PgUp/PgDn inside lists, tables and text, and **automatically to the focused component** when you Tab through a long form.

```c
JScrollPane *sp = jscrollpane_new(big_panel);
jscrollpane_set_vertical_scroll_bar_policy(sp, ScrollPaneConstants_VERTICAL_SCROLLBAR_ALWAYS);
jscrollpane_set_horizontal_scroll_bar_policy(sp, ScrollPaneConstants_HORIZONTAL_SCROLLBAR_NEVER);
jcomponent_set_border(sp, borderfactory_create_titled_border("Results"));
```

| Function | Notes |
|---|---|
| `jscrollpane_set_viewport_view(sp, c)` | Replaces the view |
| `jscrollpane_get_viewport(sp)` → `jviewport_get_view_position / set_view_position / get_extent_size` | Low-level scrolling |
| `jscrollpane_set_column_header_view(sp, c)` | A fixed header (JTable sets its own) |
| `jscrollpane_get_vertical_scroll_bar / get_horizontal_scroll_bar` | The `JScrollBar`s |
| `jcomponent_scroll_rect_to_visible(c, rect)` | Scrolls any ancestor viewport so that `rect` (in `c`'s coordinates) is visible |

Lists, tables, trees and text areas know how to scroll by rows. Any other component scrolls by cells.

## JScrollBar

Scroll bars can also be used on their own, as a range control:

```c
JScrollBar *sb =
    jscrollbar_new(SwingConstants_HORIZONTAL, 30, 10, 0, 110); /* value, extent, min, max */
jscrollbar_add_adjustment_listener(sb, on_adjust, app);
static void on_adjust(AdjustmentEvent *e, void *data) {
    printf("value %d\n", e->value);
}
```

## JSplitPane

Two components separated by a movable divider. The divider can be dragged with the mouse, or moved with the keyboard by pressing F8 and then the arrows (Shift+arrow moves it 5 cells).

```c
JSplitPane *split = jsplitpane_new(JSplitPane_HORIZONTAL_SPLIT, /* left | right */
                                   jscrollpane_new(list),
                                   jscrollpane_new(details));
jsplitpane_set_divider_location(split, 25);               /* in cells */
jsplitpane_set_divider_location_proportional(split, 0.3); /* or as a fraction */
jsplitpane_set_resize_weight(split, 0.0);                 /* extra space goes to the right side */
jsplitpane_add_change_listener(split, on_divider_moved, app);
int pos = jsplitpane_get_divider_location(split);
```

`JSplitPane_VERTICAL_SPLIT` puts one component above the other. Split panes can be nested to create three or more areas (see `examples/split.c`). `jsplitpane_set_left_component / set_right_component` (or `_top_ / _bottom_`) replace a side.

## JTabbedPane

```c
JTabbedPane *tabs = jtabbedpane_new(); /* or jtabbedpane_new_placement(SwingConstants_BOTTOM) */
jtabbedpane_add_tab(tabs, "General", general_panel);
jtabbedpane_add_tab_tip(tabs, "Network", network_panel, "Proxy and ports");
jtabbedpane_set_mnemonic_at(tabs, 0, 'G'); /* Alt+G selects it */
jtabbedpane_set_enabled_at(tabs, 1, false);
jtabbedpane_add_change_listener(tabs, on_tab_changed, app);

int i = jtabbedpane_get_selected_index(tabs);
JComponent *c = jtabbedpane_get_selected_component(tabs);
jtabbedpane_set_selected_index(tabs, 0);
jtabbedpane_remove_tab_at(tabs, 2); /* destroys that tab's component */
```

Other functions: `insert_tab`, `get_tab_count`, `get_component_at`, `index_of_component`, `set_title_at`, `get_title_at`.

Switching tabs: click, Ctrl+PgUp / Ctrl+PgDn from anywhere in the window, Left/Right when the tab strip has the focus, or the tab's mnemonic.

## JToolBar

A row (or column) of buttons, usually created from `Action`s so that they share state with the menus:

```c
JToolBar *tb = jtoolbar_new(); /* or jtoolbar_new_orientation(SwingConstants_VERTICAL) */
jtoolbar_add_action(tb, new_action);
jtoolbar_add_action(tb, open_action);
jtoolbar_add_separator(tb);
jtoolbar_add_action(tb, save_action);
jcontainer_add(tb, box_create_horizontal_glue()); /* anything else can be added too */
jframe_add_with_constraints(frame, tb, BorderLayout_NORTH);
```

## JDesktopPane and JInternalFrame

An MDI desktop: windows inside a window. Internal frames can be moved by dragging their title, resized by dragging the `◢` corner, maximized with `[□]` or a double click on the title, and closed with `[×]`. With the keyboard, Ctrl+F6 goes to the next frame, Ctrl+F4 closes it and Ctrl+F10 maximizes it.

```c
JDesktopPane *desk = jdesktoppane_new();
jframe_add_with_constraints(frame, desk, BorderLayout_CENTER);

JInternalFrame *f =
    jinternalframe_new("Note 1", true, true, true); /* resizable, closable, maximizable */
jinternalframe_add_with_constraints(f, jscrollpane_new(jtextarea_new(6, 30)), BorderLayout_CENTER);
jinternalframe_pack(f);
jcomponent_set_location(f, 2, 1);
jcontainer_add(desk, f);
jinternalframe_set_selected(f, true);

int n = jdesktoppane_get_frame_count(desk);
JInternalFrame *active = jdesktoppane_get_selected_frame(desk);
```

See `examples/desktop.c` (notes and a calculator in internal frames).

# Menus

## Menu bar, menus and items

```c
JMenuBar *bar = jmenubar_new();

JMenu *file = jmenu_new("File");
jmenuitem_set_mnemonic(file, 'F'); /* Alt+F opens it */

JMenuItem *open = jmenuitem_new_mnemonic("Open...", 'O');
jmenuitem_set_accelerator(open, keystroke_parse("ctrl O")); /* works without opening the menu */
jmenuitem_add_action_listener(open, on_open, app);
jmenu_add(file, open);

jmenu_add_separator(file);

JMenu *recent = jmenu_new("Recent"); /* a submenu is just a JMenu inside a JMenu */
jmenu_add(recent, jmenuitem_new("report.txt"));
jmenu_add(file, recent);

JMenuItem *print = jmenuitem_new("Print...");
jcomponent_set_enabled(print, false); /* grayed out */
jmenu_add(file, print);

jmenubar_add(bar, file);
jframe_set_jmenu_bar(frame, bar);
```

Menu items are `AbstractButton`s: they have `set_text`, `set_mnemonic`, `set_action_command`, `add_action_listener`, `set_selected` and so on, under the prefixes `jmenuitem_`, `jcheckboxmenuitem_` and `jradiobuttonmenuitem_`.

Using menus: **F10** opens the first menu, and **Alt+letter** opens the menu with that mnemonic. Inside an open menu, Up/Down move, Left/Right switch to the neighbouring menu or open and close submenus, Enter or the item's letter activates it, and Esc closes the menu. Accelerators are shown right-aligned in the menu (e.g. `Ctrl+O`) and work at any time while the window is active.

## Check box and radio button items

```c
JCheckBoxMenuItem *wrap = jcheckboxmenuitem_new("Word wrap", false);
jcheckboxmenuitem_add_item_listener(wrap, on_wrap, app); /* ItemEvent: SELECTED / DESELECTED */
jmenu_add(view, wrap);

ButtonGroup *theme = buttongroup_new();
const char *names[] = {"Metal", "Dark", "Plain"};
for (int i = 0; i < 3; i++) {
    JRadioButtonMenuItem *r = jradiobuttonmenuitem_new(names[i], i == 0);
    jradiobuttonmenuitem_set_action_command(r, names[i]);
    jradiobuttonmenuitem_add_action_listener(r, on_theme, NULL);
    buttongroup_add(theme, r);
    jmenu_add(view, r);
}
```

## Items created from Actions

`jmenu_add_action(menu, action)` and `jmenuitem_new_action(action)` build an item whose text, mnemonic, accelerator, tooltip and enabled state come from an `Action` and stay in sync with it (see *Actions and key bindings*).

## Popup (context) menus

```c
JPopupMenu *popup = jpopupmenu_new();
jpopupmenu_add(popup, jmenuitem_new("Cut"));
jpopupmenu_add(popup, jmenuitem_new("Copy"));
jpopupmenu_add_separator(popup);
jpopupmenu_add_action(popup, paste_action);

jcomponent_set_component_popup_menu(text_area, popup);
```

The popup opens with a **right click** on the component (or any child without its own popup), or with **Shift+F10** / **Ctrl+F10** on the focused component. You can also open it yourself with `jpopupmenu_show(popup, invoker, x, y)`.

# Dialogs

## JOptionPane

All the standard dialogs are modal, block until answered, and wrap long messages automatically. `parent` can be any component (the dialog is centered on its window) or `NULL`.

### Messages

```c
joptionpane_show_message_dialog(frame,
                                "The file was saved.",
                                "Save",
                                JOptionPane_INFORMATION_MESSAGE);
```

Message types and their icons: `JOptionPane_INFORMATION_MESSAGE` `(i)`, `WARNING_MESSAGE` `(!)`, `ERROR_MESSAGE` `(x)`, `QUESTION_MESSAGE` `(?)`, `PLAIN_MESSAGE` (no icon). Use `\n` for explicit line breaks.

### Confirmations

```c
int r = joptionpane_show_confirm_dialog(frame,
                                        "Save changes?",
                                        "Notepad",
                                        JOptionPane_YES_NO_CANCEL_OPTION);
switch (r) {
    case JOptionPane_YES_OPTION:
        save();
        break;
    case JOptionPane_NO_OPTION:
        break;
    case JOptionPane_CANCEL_OPTION: /* fall through */
    case JOptionPane_CLOSED_OPTION:
        return; /* Esc or [×] */
}
```

Option types: `JOptionPane_YES_NO_OPTION`, `YES_NO_CANCEL_OPTION`, `OK_CANCEL_OPTION`. `joptionpane_show_confirm_dialog_type(...)` also takes a message type to choose the icon.

### Text input

```c
char *name = joptionpane_show_input_dialog(frame, "What is your name?", "Input", "Ada");
if (name) { /* NULL = cancelled */
    greet(name);
    free(name); /* the string is yours */
}
```

### Choosing from a list

```c
const char *langs[] = {"C", "Java", "Python", "Rust"};
int i = joptionpane_show_input_dialog_choices(frame, "Favorite language:", "Choose", langs, 4, 0);
if (i >= 0) {
    printf("%s\n", langs[i]); /* -1 = cancelled */
}
```

### Custom buttons

```c
const char *opts[] = {"Retry", "Ignore", "Abort"};
int i = joptionpane_show_option_dialog(frame,
                                       "Read error on sector 7.",
                                       "Disk error",
                                       JOptionPane_DEFAULT_OPTION,
                                       JOptionPane_ERROR_MESSAGE,
                                       opts,
                                       3,
                                       0); /* returns the index, -1 = closed */
```

## JFileChooser

```c
JFileChooser *fc = jfilechooser_new(NULL); /* NULL = current directory */
jfilechooser_set_dialog_title(fc, "Open a document");
jfilechooser_add_choosable_file_filter(fc, "Text files (*.txt, *.md)", "txt,md");
jfilechooser_add_choosable_file_filter(fc, "C sources (*.c, *.h)", "c,h");
if (jfilechooser_show_open_dialog(fc, frame) == JFileChooser_APPROVE_OPTION) {
    const char *path = jfilechooser_get_selected_file(fc); /* absolute path */
    load(path);
}
jfilechooser_free(fc);
```

| Function | Notes |
|---|---|
| `jfilechooser_show_open_dialog / show_save_dialog / show_dialog(fc, parent, "Export")` | Return `JFileChooser_APPROVE_OPTION` or `CANCEL_OPTION` |
| `jfilechooser_set_file_selection_mode` | `JFileChooser_FILES_ONLY`, `DIRECTORIES_ONLY`, `FILES_AND_DIRECTORIES` |
| `jfilechooser_set_accept_all_file_filter_used(fc, false)` | Remove the "All files" filter |
| `jfilechooser_set_file_hiding_enabled(fc, false)` | Show dot-files (also a check box in the dialog) |
| `jfilechooser_set_current_directory / get_current_directory` | |
| `jfilechooser_set_selected_file(fc, "untitled.txt")` | Suggested name in save dialogs |

In the dialog the user can navigate with the list (Enter or double click opens a folder), use the Up and Home buttons, or type a path directly in the name field. A save dialog does **not** ask about overwriting; check whether the file exists yourself and ask with `joptionpane_show_confirm_dialog` (see `examples/notepad.c`).

## JColorChooser

```c
Color c = jcolorchooser_show_dialog(frame, "Text color", Color_BRIGHT_CYAN);
if (c != Color_INHERIT) {
    jcomponent_set_foreground(label, c); /* Color_INHERIT = cancelled */
}
```

The chooser offers the 16 terminal colors with a live preview.

## Custom dialogs

For anything else, build a `JDialog` as shown in the *Windows* chapter: a form, OK/Cancel buttons that record the answer and hide the dialog, `jdialog_set_visible(dlg, true)` to wait, then read the fields and dispose.

# Events in depth

## Keyboard events and the dispatch order

Every key press creates a `KeyEvent`:

```c
typedef struct KeyEvent {
    JComponent *source;
    int key_code;     /* VK_* : VK_ENTER, VK_F5, 'A'..'Z', '0'..'9', ... */
    wchar_t key_char; /* the typed character, or KeyEvent_CHAR_UNDEFINED */
    int modifiers;    /* InputEvent_SHIFT_DOWN_MASK | CTRL_DOWN_MASK | ALT_DOWN_MASK */
    bool consumed;    /* set to true to stop further processing */
} KeyEvent;
```

The event travels through these steps, and stops as soon as somebody sets `consumed = true`:

1. **KeyListeners** of the focused component (`key_pressed`, then `key_typed` for printable keys, then `key_released`).
2. **Key bindings** of the focused component with `WHEN_FOCUSED`.
3. The **component itself** (a text field inserts the character, a list moves the selection...).
4. Each **ancestor**, from parent to window: its KeyListeners, its `WHEN_ANCESTOR_OF_FOCUSED_COMPONENT` bindings, and its own key handling.
5. **`WHEN_IN_FOCUSED_WINDOW`** bindings of any component in the window.
6. **Menu accelerators** of the window's menu bar.
7. **Global keys:** Tab/Shift+Tab (focus traversal), F1 (tooltip), F10 (menu), Shift+F10 (context menu), Alt+letter (mnemonics), Esc (close dialog or menu), Enter (default button), arrows (focus traversal when unused), and Ctrl+C (quit, exit code 130, if nothing used it).

Ctrl+Q is handled first of all: it closes the active window according to its close operation.

To **block** a key, consume it in a KeyListener. For example, this field accepts only digits:

```c
static void digits_only(KeyEvent *e, void *data) {
    if (e->key_char != KeyEvent_CHAR_UNDEFINED && e->key_char >= 32 &&
        (e->key_char < '0' || e->key_char > '9')) {
        e->consumed = true;
    }
}
KeyListener digits_listener = {
    .key_pressed = digits_only,
};
jcomponent_add_key_listener(field, &digits_listener);
```

(For real numeric input, prefer `JFormattedTextField`.)

Terminals do not report key releases, so `key_released` is called right after `key_pressed`.

## Mouse events

```c
typedef struct MouseEvent {
    JComponent *source;
    int id; /* MouseEvent_MOUSE_PRESSED, RELEASED, CLICKED, MOVED, DRAGGED, WHEEL */
    int x;  /* relative to the component */
    int y;
    int x_on_screen;
    int y_on_screen;
    int button;      /* MouseEvent_BUTTON1 (left), BUTTON2 (middle), BUTTON3 (right) */
    int click_count; /* 2 = double click, 3 = triple click */
    int modifiers;
    int wheel_rotation; /* -1 up, +1 down */
    bool consumed;
} MouseEvent;
```

| Registration | Methods |
|---|---|
| `jcomponent_add_mouse_listener(c, &MouseListener)` | `mouse_pressed`, `mouse_released`, `mouse_clicked`, `mouse_entered`, `mouse_exited` |
| `jcomponent_add_mouse_motion_listener(c, &MouseMotionListener)` | `mouse_moved`, `mouse_dragged` |
| `jcomponent_add_mouse_wheel_listener(c, fn, data)` | wheel events |

While a button is held down, all events go to the component where the press started (mouse capture), so dragging works even when the pointer leaves the component. `examples/tooltips.c` draws on a canvas with the mouse, and `examples/events.c` logs every event.

## Focus

- **Tab / Shift+Tab** move the focus through the focusable components of the window, in the order they were added.
- Unused **arrow keys** also move the focus (as in many TUI programs). For example, Down moves from a button to the next field.
- `jcomponent_request_focus(c)` moves it from code, and `jcomponent_set_focusable(c, false)` removes a component from the cycle.
- `FocusListener` has `focus_gained` and `focus_lost`. Its `FocusEvent` carries `opposite`, the component that lost or gains the focus.

```c
static void validate_on_leave(FocusEvent *e, void *data) {
    if (!*jtextfield_get_text(e->source)) {
        jlabel_set_text(data, "This field is required");
    }
}
FocusListener leave_listener = {
    .focus_lost = validate_on_leave,
    .user_data = error_label,
};
jcomponent_add_focus_listener(name_field, &leave_listener);
```

### InputVerifier: not leaving an invalid field

A `FocusListener` can only *report* a problem after the focus has gone. An **`InputVerifier`** stops the focus from leaving the component while its value is wrong, as in Swing:

```c
static bool verify_age(JComponent *c, void *data) {
    const char *t = jtextfield_get_text((JTextField *)c);
    char *end;
    long v = strtol(t, &end, 10);
    bool ok = *t && !*end && v >= 18 && v <= 120;
    if (ok) {
        jcomponent_set_background(c, Color_INHERIT);
    } else {
        jcomponent_set_background(c, Color_RED); /* show the error */
    }
    return ok;
}
jcomponent_set_input_verifier(age, verify_age, app);
```

Whenever the focus is about to leave `age` (Tab, Shift+Tab, arrows, a mouse click on another component, `jcomponent_request_focus`), `verify_age` is called first. If it returns `false`, the focus stays, the terminal beeps, and a click on another component is ignored, so a "Save" button cannot be pressed with a wrong age. The verifier is a good place to show the error, as above.

Some buttons must work even with invalid data: "Cancel", "Help", "Close". Mark them, and moving the focus to them does not run the verifier (Swing's `setVerifyInputWhenFocusTarget(false)`):

```c
jcomponent_set_verify_input_when_focus_target(cancel_button, false);
```

`jcomponent_verify_input(c)` runs the verifier on demand, which is useful in a "Save" listener to check every field, including the ones the user never visited:

```c
static void on_save(ActionEvent *e, void *data) {
    App *a = data;
    if (!jcomponent_verify_input(a->age)) {
        jcomponent_request_focus(a->age);
        return;
    }
    if (!jcomponent_verify_input(a->email)) {
        jcomponent_request_focus(a->email);
        return;
    }
    save(a);
}
```

Closing the window and opening menus are never blocked. Remove a verifier with `jcomponent_set_input_verifier(c, NULL, NULL)`.

## Mnemonics

A mnemonic underlines a letter and makes Alt+letter activate the component. Buttons, check boxes, radio buttons, menus and menu items use `set_mnemonic`. Labels use `jlabel_set_displayed_mnemonic` together with `jlabel_set_label_for`, and tabs use `jtabbedpane_set_mnemonic_at`. Inside an open menu the letter alone is enough.

## Other event types (summary)

| Listener | Registered with | Event fields |
|---|---|---|
| `ActionListener` | buttons, menu items, text fields (Enter), combo boxes, lists/tables/trees (Enter, double click), `Timer`, `Action` | `source`, `action_command`, `modifiers`, `when` |
| `ItemListener` | toggle buttons, check boxes, radio buttons, check/radio menu items, combo boxes | `item`, `state_change` |
| `ChangeListener` | buttons, sliders, spinners, progress bars, tabbed panes, split panes | `source` |
| `DocumentListener` | text components | `offset`, `length` |
| `CaretListener` | text components | `dot`, `mark` |
| `ListSelectionListener` | `JList`, `JTable` | `first_index`, `last_index`, `value_is_adjusting` |
| `ListDataListener` | list models | `type`, `index0`, `index1` |
| `TableModelListener` | table models | `type`, `first_row`, `last_row`, `column` |
| `TreeSelectionListener` / `TreeExpansionListener` | `JTree` | `old_node`, `new_node` / `node`, `expanded` |
| `AdjustmentListener` | `JScrollBar` | `value` |
| `WindowListener` | `JFrame`, `JDialog` | `window`, `id` |
| `PropertyChangeListener` | any component | `property_name`, `old_value`, `new_value`, `old_object`, `new_object` |
| `CellEditorListener` | `CellEditor` | `editing_stopped` / `editing_canceled`, `source` = the table or tree |

# Actions and key bindings

## Action

An `Action` bundles a command with its presentation: name, tooltip, accelerator, mnemonic and enabled state. You create it once and use it in a menu, a toolbar and a key binding. **Disabling the action disables all of them at once**, and renaming it renames them all.

```c
Action *save = action_new("Save", on_save, app);
action_set_short_description(save, "Save the document (Ctrl+S)"); /* tooltip */
action_set_accelerator(save, keystroke_parse("ctrl S"));
action_set_mnemonic(save, 'S');

jmenu_add_action(file_menu, save);     /* menu item  */
jtoolbar_add_action(toolbar, save);    /* toolbar button */
JButton *b = jbutton_new_action(save); /* any button */

action_set_enabled(save, false); /* all three are disabled */
action_set_name(save, "Save *"); /* all three show the new text */
action_perform(save, NULL);      /* run it from code */
```

`examples/actions.c` demonstrates this with a toolbar, a menu and an F9 key that locks and unlocks the Save action.

## KeyStroke

```c
KeyStroke ks = keystroke_parse("ctrl S");
KeyStroke ks2 = keystroke_parse("alt shift F4");
KeyStroke ks3 = keystroke_get_key_stroke(VK_DELETE, 0);
const char *text = keystroke_to_string(ks); /* "Ctrl+S" */
```

`keystroke_parse` accepts the modifiers `ctrl`/`control`, `alt`/`meta` and `shift` (case-insensitive, separated by spaces or `+`), and the keys:

- a letter or digit;
- `F1` to `F12`;
- `ENTER`, `ESCAPE`/`ESC`, `TAB`, `SPACE`, `BACK_SPACE`, `DELETE`, `INSERT`;
- `HOME`, `END`, `PAGE_UP`, `PAGE_DOWN`, `UP`, `DOWN`, `LEFT`, `RIGHT`.

## InputMap and ActionMap

Key bindings attach a `KeyStroke` to an `Action` on a component, with one of Swing's three conditions:

| Condition | Active when |
|---|---|
| `JComponent_WHEN_FOCUSED` | The component itself has the focus |
| `JComponent_WHEN_ANCESTOR_OF_FOCUSED_COMPONENT` | The component or one of its descendants has the focus |
| `JComponent_WHEN_IN_FOCUSED_WINDOW` | Anything in the same window has the focus (global shortcut) |

```c
/* Swing style: InputMap (key -> name) + ActionMap (name -> action) */
JPanel *content = jframe_get_content_pane(frame);
jcomponent_input_map_put(content,
                         JComponent_WHEN_IN_FOCUSED_WINDOW,
                         keystroke_parse("ctrl T"),
                         "insertTime");
jcomponent_action_map_put(content, "insertTime", action_new("insertTime", on_insert_time, app));

/* Shortcut: both in one call */
jcomponent_bind_key(table,
                    JComponent_WHEN_FOCUSED,
                    keystroke_parse("DELETE"),
                    action_new("delete", on_delete, app));
```

A binding whose action is disabled is ignored, and the key continues to the next step of the dispatch order.

**Terminal limits:** some terminals do not send certain combinations (Ctrl+Tab, Ctrl+Shift+letter, Ctrl+Enter, Ctrl+digit). For important shortcuts prefer Ctrl+letter, Alt+letter and the function keys. Remember that a few Ctrl+letters are taken by the terminal or the library: Ctrl+Q closes the window, and Ctrl+C copies in text fields (or quits); Ctrl+S and Ctrl+Z are fine because NcurSwing turns off flow control and job control while it runs.

# Threads: Timer, invokeLater and SwingWorker

The EDT is single-threaded, so three tools keep the interface responsive.

## Timer

A `Timer` calls an `ActionListener` **on the EDT** after a delay, once or repeatedly. Use it for clocks, animations, auto-save and polling.

```c
static void tick(ActionEvent *e, void *data) {
    char buf[16];
    time_t t = time(NULL);
    strftime(buf, sizeof buf, "%H:%M:%S", localtime(&t));
    jlabel_set_text(data, buf);
}
/* ... */
Timer *clock = timer_new(1000, tick, clock_label); /* every 1000 ms */
timer_start(clock);
/* ... */
timer_stop(clock);
timer_free(clock); /* after the main loop */
```

Other functions: `timer_set_repeats(t, false)` (one-shot), `timer_set_initial_delay`, `timer_set_delay`, `timer_restart`, `timer_is_running` and `timer_set_action_command`.

## invokeLater and invokeAndWait

```c
static void show_result(void *data) { /* runs on the EDT */
    Result *r = data;
    jlabel_set_text(r->label, r->text);
    free(r);
}
/* from any thread: */
swingutilities_invoke_later(show_result, result);
```

`swingutilities_invoke_later` is safe to call from any thread and wakes the EDT immediately. `swingutilities_invoke_and_wait(fn, data)` does the same but waits until `fn` has run. Call it only from a background thread, never from the EDT. `swingutilities_is_event_dispatch_thread()` tells you where you are.

## SwingWorker

`SwingWorker` runs a function on a **background thread** (pthreads) and delivers its results safely to the EDT:

| Callback | Thread | Purpose |
|---|---|---|
| `background(w, data)` | background | The long work. Must **not** touch components. Returns a result pointer. |
| `swingworker_publish(w, chunk)` | called from background | Sends an intermediate result |
| `process(w, chunk, data)` | EDT | Receives each published chunk |
| `swingworker_set_progress(w, 0..100)` | called from background | Reports progress |
| progress listener `(w, progress, data)` | EDT | Receives progress (`swingworker_set_progress_listener`) |
| `done(w, result, data)` | EDT | Called once at the end (also after a cancellation) |

```c
static void *count_primes(SwingWorker *w, void *data) { /* background thread */
    long found = 0;
    for (int n = 2; n <= 200000 && !swingworker_is_cancelled(w); n++) {
        if (is_prime(n) && ++found % 1000 == 0) {
            char *msg = malloc(48);
            snprintf(msg, 48, "%ld primes so far\n", found);
            swingworker_publish(w, msg); /* -> process() on the EDT */
        }
        if (n % 2000 == 0) {
            swingworker_set_progress(w, n / 2000);
        }
    }
    long *result = malloc(sizeof *result);
    *result = found;
    return result;
}
static void process(SwingWorker *w, void *chunk, void *data) { /* EDT */
    App *a = data;
    jtextarea_append(a->log, chunk);
    free(chunk);
}
static void progress(SwingWorker *w, int p, void *data) { /* EDT */
    jprogressbar_set_value(((App *)data)->bar, p);
}
static void done(SwingWorker *w, void *result, void *data) { /* EDT */
    App *a = data;
    if (!swingworker_is_cancelled(w)) {
        printf("found %ld\n", *(long *)result);
    }
    free(result);
    jcomponent_set_enabled(a->start_button, true);
}
/* ... */
a->worker = swingworker_new(count_primes, process, done, a);
swingworker_set_progress_listener(a->worker, progress);
swingworker_execute(a->worker);
/* ... */
swingworker_cancel(a->worker); /* the background function should check is_cancelled() */
```

`swingworker_is_done(w)` becomes true as soon as the background function has returned, as Swing's `isDone()`; `done` then runs on the EDT. Free a worker with `swingworker_free`. If it is still running, it is freed by itself as soon as its work ends and `done` has run (the event loop must still be running for that). It is also safe to free it before `done` has run: `done` still runs, and the worker is freed right after it. A worker cannot be executed twice: create a new one for each run.

When the program ends with a worker still running, cancel it and wait for it after the main loop:

```c
int rc = nswing_main_loop();
if (worker) {
    swingworker_cancel(worker);
    while (!swingworker_is_done(worker)) {
        usleep(10000);
    }
    swingworker_free(worker); /* after the loop, done() is run here */
}
```

(In 0.3.0, `swingworker_is_done` only became true after `done` had run on the EDT, so this loop could wait forever once the main loop had ended. 0.4.0 fixes it.) `examples/progress.c` is a complete example with Start/Cancel buttons.

# Look & Feel and custom painting

## Look & Feel

Three Look & Feels are built in:

| Name | Appearance |
|---|---|
| `Metal` (default) | Dotted `░` desktop, blue windows, cyan focus, drop shadows |
| `Dark` | Black windows with magenta accents, drop shadows |
| `Plain` | The terminal's own colors, focus shown with reverse video, no shadows; good for light terminals |

```c
uimanager_set_look_and_feel("Dark"); /* at start-up or at any time (repaints everything) */
```

or from the shell: `NSWING_LAF=Plain ./my_app`.

`uimanager_get_look_and_feel()` returns the current `LookAndFeel` struct. Its fields (colors for each kind of component, the desktop character, whether to draw shadows and Unicode lines...) can be read to style custom components consistently, or modified to create your own theme:

```c
LookAndFeel *laf = uimanager_get_look_and_feel();
laf->desktop_bg = Color_BLACK;
laf->selection_bg = Color_MAGENTA;
laf->shadows = false;
```

## Themes: UIManager.put and theme files

`uimanager_put(key, value)` changes one property of the current Look & Feel by name, with the value as text, like Swing's `UIManager.put("Button.background", ...)`. The screen is repainted at once:

```c
uimanager_put("button_focus_bg", "#ff5f00");
uimanager_put("field_focus_style", "bold|underline");
uimanager_put("shadows", "false");
uimanager_put("desktop_char", "·");
```

It returns `false` for an unknown key or a value it cannot read. The keys are the field names of `LookAndFeel` (`background`, `button_fg`, `selection_bg`, `title_style`, `menu_sel_bg`, `tab_sel_fg`, `progress_fg`...); `uimanager_get_keys(&n)` lists them all. Values are colors (see *Colors and styles*), styles (`plain`, `bold`, `italic`, `underline`, `reverse`, `dim`, `blink`, joined with `|`), booleans (`true`/`false`, `yes`/`no`, `on`/`off`) or one character.

A **theme file** is the same thing in a text file, one `key = value` per line:

```ini
# ocean.theme
base = Dark                    # start from Metal, Dark or Plain
name = Ocean
background = #1c1c3a
foreground = #d0d0ff
button_focus_bg = #0087d7
selection_bg = #0087af
title_style = bold
shadows = true
```

```c
if (!uimanager_load_theme("ocean.theme")) { /* not found or with errors */
}
```

or, without changing the program, `NSWING_LAF=path/to/ocean.theme ./my_app`. Lines starting with `#` are comments, keys are not case sensitive, and `.` or `-` in a key are read as `_` (`Selection.BG` = `selection_bg`). Every valid line is applied even when another line has an error; the function returns `false` if there was any error and, when called before the UI starts, prints the line numbers on `stderr`. `examples/themes/` has three themes (`ocean`, `amber`, `paper`) and `examples/colors.c` switches between them at run time.

## Colors and styles

The basic colors are the 16 terminal colors: `Color_BLACK`, `RED`, `GREEN`, `YELLOW`, `BLUE`, `MAGENTA`, `CYAN`, `WHITE` (= `LIGHT_GRAY`), `GRAY` (= `DARK_GRAY`), and the `BRIGHT_` variants. `Color_DEFAULT` is the terminal's default color and `Color_INHERIT` means "use the parent's or the Look & Feel's color". Styles (`Font_*`) are bit flags: `BOLD`, `ITALIC`, `UNDERLINE`, `REVERSE`, `DIM`, `BLINK`.

Since 0.4.0 you can also use the **256-color palette** and **RGB colors**:

```c
jcomponent_set_background(panel, color_index(236));       /* xterm palette, 0..255 */
jcomponent_set_foreground(label, Color_RGB(255, 135, 0)); /* constant expression */
jcomponent_set_foreground(label, color_rgb(r, g, b));     /* the same, as a function */
Color c = color_decode("#1e90ff");   /* also "rgb(30,144,255)", "orange", "bright_red", "208" */
int n = color_get_terminal_colors(); /* 8, 16, 256... (after the UI started) */
```

Palette colors 16 to 231 are a 6×6×6 RGB cube and 232 to 255 are 24 grays. An RGB color is shown as the nearest palette color (an exact system color is preferred when there is one). On a terminal with only 8 or 16 colors, every color, including the palette ones, is shown as the nearest available color, so a program written with RGB colors still works everywhere. `color_decode` returns `Color_INHERIT` for text it cannot read.

## Custom painting

To draw your own content, which is what overriding `paintComponent(Graphics g)` does in Swing, set a paint callback on a `JPanel`:

```c
static void paint_chart(JComponent *c, Graphics *g, void *data) {
    Chart *ch = data;
    int w = jcomponent_get_width(c);
    int h = jcomponent_get_height(c);
    graphics_set_color(g, Color_GRAY);
    graphics_draw_box(g, 0, 0, w, h, BorderStyle_ROUNDED);
    for (int i = 0; i < ch->n && i < w - 2; i++) {
        int bar = ch->values[i] * (h - 2) / ch->max;
        graphics_set_color(g, Color_BRIGHT_GREEN);
        graphics_draw_vline(g, 1 + i, h - 1 - bar, bar); /* draws │ characters */
    }
    graphics_set_font_style(g, Font_BOLD);
    graphics_draw_string(g, ch->title, 2, 0);
}
/* ... */
JPanel *canvas = jpanel_new();
jcomponent_set_preferred_size(canvas, 40, 12);
jcomponent_set_paint_callback(canvas, paint_chart, &chart);
/* when the data changes: */
jcomponent_repaint(canvas);
```

`Graphics` coordinates are relative to the component, and drawing is clipped to it.

| Function | Notes |
|---|---|
| `graphics_set_color / set_background / get_color / get_background` | |
| `graphics_set_font_style / get_font_style` | |
| `graphics_draw_string(g, utf8, x, y)` | Returns the width drawn |
| `graphics_draw_char(g, wch, x, y)` | One character, e.g. `L'█'` |
| `graphics_fill_rect(g, x, y, w, h)` | Fills with spaces in the background color |
| `graphics_draw_rect` / `graphics_draw_box(g, x, y, w, h, BorderStyle_*)` | Box-drawing frames |
| `graphics_draw_hline / draw_vline` | `─` and `│` lines |
| `nswing_string_width(utf8)` | Width of a string in cells |

Combine a paint callback with mouse listeners to build interactive widgets. `examples/tooltips.c` has a small drawing canvas.

# Tooltips

```c
jcomponent_set_tool_tip_text(save_button, "Save the current document");
tooltipmanager_set_initial_delay(500); /* ms before showing (default 750) */
tooltipmanager_set_enabled(true);
```

A tooltip appears when the mouse rests over the component, or when the user presses **F1** (or Ctrl+F1) on the focused component. Any key hides it. Buttons created from an `Action` take the action's short description as their tooltip.


# Structuring a real application

The examples follow a structure that scales well. It is worth copying:

1. **One state struct per window.** It holds the widgets you need to reach later (fields, tables, labels) and your data. Make it `static` in `main` (or allocate it), and pass its address as the user data of every listener.
2. **One small function per listener**, named after what it reacts to (`on_save`, `on_selection`, `on_filter`).
3. **Helper functions that build parts of the UI** and return a panel (`build_toolbar(app)`, `build_form(app)`). They keep `main` short and readable.
4. **Actions for commands** that appear in several places (menu, toolbar, shortcuts).
5. **Models over your own data**: custom table, list and tree models that read your structs directly, so there is a single copy of the data.
6. **Long work in a SwingWorker**, periodic work in a Timer.
7. **Validation at the edges**: `DocumentFilter` for what a field may contain, `InputVerifier` for values that must be right before the user moves on, validating cell editors in tables.
8. **Build the window in a function** (`build_main_window(app)`), so that `main` and your tests can both call it (see *Testing your application*).
9. At the end of `main`, after `nswing_main_loop()` returns, free what is not owned by a window: button groups, timers, workers, file choosers and your own data.

```c
typedef struct {
    JFrame *frame;
    JTable *table;
    TableModel *model;
    JLabel *status;
    Action *save;
    Action *delete_row;
    Customer *customers;
    int count;
    bool modified;
} App;

static JComponent *build_toolbar(App *a);
static JComponent *build_table(App *a);
static JMenuBar *build_menus(App *a);

int main(int argc, char **argv) {
    static App a;
    const char *file = "customers.csv";
    if (argc > 1) {
        file = argv[1]; /* another file given on the command line */
    }
    load_customers(&a, file);
    a.frame = jframe_new("Customers");
    jframe_set_default_close_operation(a.frame, JFrame_DO_NOTHING_ON_CLOSE);
    WindowListener window_listener = {
        .window_closing = on_closing,
        .user_data = &a,
    };
    jframe_add_window_listener(a.frame, &window_listener);
    create_actions(&a);
    jframe_set_jmenu_bar(a.frame, build_menus(&a));
    jframe_add_with_constraints(a.frame, build_toolbar(&a), BorderLayout_NORTH);
    jframe_add_with_constraints(a.frame, build_table(&a), BorderLayout_CENTER);
    a.status = jlabel_new(" Ready");
    jframe_add_with_constraints(a.frame, a.status, BorderLayout_SOUTH);
    jframe_set_extended_state(a.frame, JFrame_MAXIMIZED_BOTH);
    jframe_set_visible(a.frame, true);
    int rc = nswing_main_loop();
    free_customers(&a);
    return rc;
}
```

`examples/notepad.c` (a complete text editor) and `examples/table.c` (a data grid) are good starting points for real programs.

## Debugging tips

- Build with `-g -fsanitize=address,undefined` while developing. Together with the run-time type checks of NcurSwing, most mistakes show up immediately with a clear message and a stack trace.
- `printf` does not work while the UI is running, because the screen belongs to ncurses. Write to a log file (`fprintf(logf, ...)`), to `stderr` redirected to a file (`./app 2>log.txt`), or show messages in a `JLabel` or `JTextArea`.
- The terminal is restored automatically on normal exit, on `nswing_exit`, on fatal errors and on `SIGTERM`, `SIGSEGV`, `SIGABRT` and `SIGHUP`. If a crash ever leaves it in a strange state, type `reset` and press Enter.
- To test without a real terminal (scripts, CI), use the headless test mode described in the next chapter. `nswtest_dump(stdout)` prints the whole virtual screen, which is also a handy way to look at a layout.

# Testing your application

NcurSwing can run **without a terminal**, on a virtual screen held in memory. Your tests build the real windows with the real code, press keys and click with the mouse exactly as a user would, and then check the components or **read what was painted**. They run anywhere: `make test`, a CI server, a pipe, an ssh session with no TTY. This is what AssertJ-Swing or FEST give you in Java.

Include `nswing_test.h` and use `nswtest_init` instead of the main loop:

```c
#include <nswing.h>
#include <nswing_test.h>
#include <assert.h>

int main(void) {
    nswtest_init(80, 24); /* a virtual 80x24 terminal */
    App app;
    JFrame *f = build_main_window(&app); /* the same function your main() uses */
    jframe_set_visible(f, true);
    nswtest_flush(); /* layout + paint */

    nswtest_type("milk"); /* keys go to the focus owner */
    nswtest_press("ENTER");
    nswtest_click_component(app.add, 1, 0, 1); /* one click on the "Add" button */
    assert(listmodel_get_size(app.items) == 1);
    assert(nswtest_screen_contains("1 item(s)"));

    int x;
    int y;
    nswtest_find_text("milk", &x, &y); /* where it is on the screen */
    nswtest_click(x, y, 1, 2);         /* double click there */

    nswtest_shutdown(); /* destroys the windows and the screen */
    return 0;
}
```

| Function | What it does |
|---|---|
| `nswtest_init(cols, rows)` / `nswtest_shutdown()` | Start / end the virtual screen (instead of `nswing_init` / the main loop) |
| `nswtest_flush()` | Runs pending `invokeLater` tasks, lays out and paints. Every input function below already calls it |
| `nswtest_press("ctrl S")` | One key, written as for `keystroke_parse`: `"TAB"`, `"shift TAB"`, `"F2"`, `"alt DOWN"`, `"ENTER"`... |
| `nswtest_key(VK_F5, InputEvent_CTRL_DOWN_MASK)` | The same with codes |
| `nswtest_type("text")` | Types each character (UTF-8) |
| `nswtest_paste("text")` | As if the user pasted it from the terminal (bracketed paste) |
| `nswtest_click(x, y, button, count)` | Clicks on screen coordinates; `count` 2 is a double click |
| `nswtest_click_component(c, dx, dy, count)` | Clicks inside a component |
| `nswtest_wheel(x, y, rotation)` | Mouse wheel (-1 up, +1 down) |
| `nswtest_drag(x1, y1, x2, y2)` | Press the left button at one point, move with it held down, release at the other (dividers, sliders, scroll thumbs, internal frames) |
| `nswtest_mouse_move(x, y)` | Move the mouse without a button (hover) |
| `nswtest_set_modal_handler(fn, data)` | The function that answers modal dialogs (see below) |
| `nswtest_run_timers()` | Fires every running `Timer` once, without waiting |
| `nswtest_screen_line(y)` | The text of one screen row (UTF-8) |
| `nswtest_screen_contains(text)` / `nswtest_find_text(text, &x, &y)` | Searching the screen |
| `nswtest_cell(x, y, &ch, &fg, &bg, &style)` | The character, colors and style of one cell |
| `nswtest_focus_owner()` | The component with the focus |
| `nswtest_dump(stdout)` | Prints the whole screen, for debugging |

Keys and clicks go through exactly the same code as real ones: listeners, key bindings, mnemonics, the default button, focus traversal and `InputVerifier`s all behave as in the real program. `SwingWorker` threads run for real, so wait for them with `swingworker_is_done` and `nswtest_flush`.

**Modal dialogs.** `JOptionPane`, `JFileChooser`, `JColorChooser` and a modal `JDialog` wait for an answer. In test mode the library calls your *modal handler* instead, with the dialog already painted; the handler answers it like a user (keys, clicks) and the dialog call returns its result. It is called again for nested dialogs (an error message inside a file chooser). Opening a modal dialog without a handler stops the test with a clear message.

```c
static void press_yes(JFrame *dialog, void *data) {
    CHECK_SCREEN("Delete the file?");
    nswtest_press("ENTER"); /* the default button: Yes */
}

nswtest_set_modal_handler(press_yes, NULL);
CHECK_INT(joptionpane_show_confirm_dialog(frame,
                                          "Delete the file?",
                                          "Confirm",
                                          JOptionPane_YES_NO_OPTION),
          JOptionPane_YES_OPTION);
```

`examples/headless_test.c` is a complete small application with its test. The library's own suite, in `tests/`, uses a tiny framework (`tests/check.h`, about forty lines) that you can copy into your project. `make test` runs it; `make test-asan` runs it with AddressSanitizer, which also finds memory leaks. Run your own tests the same way during development.

# Differences from Swing

NcurSwing follows Swing wherever it can. These are the places where a terminal or C forces a difference:

| Topic | Swing | NcurSwing |
|---|---|---|
| Units | Pixels | Character cells; a button is 1 row high |
| Fonts | Any font, size and style | Only styles (bold, italic, underline, reverse, dim, blink) |
| Colors | 24-bit RGB | 16 colors, the 256-color palette and RGB, shown as the nearest color the terminal has |
| Images and icons | `ImageIcon` | Not available; use Unicode symbols in text (`✓ ✗ ▶ ★ ⚠`) |
| Memory | Garbage collected | Windows own their contents; see *Memory ownership* |
| Strings | `String` objects | UTF-8 `const char *`; getters return borrowed pointers |
| Listeners | Interfaces, lambdas | Function pointer + `void *user_data`; structs for multi-method listeners |
| Overriding methods | Subclassing | Callbacks (`set_paint_callback`, custom models, renderers) |
| Table values | `Object` | Strings, plus a column class (string, number, boolean); editors convert to and from text |
| Property names | `"Button.background"` | `"button_bg"` (the `LookAndFeel` field names) |
| `keyReleased` | Real key release | Emulated right after `keyPressed` |
| Horizontal grid lines in `JTable` | Optional | Not drawn (each row is one text line) |
| System clipboard | Read and write | Write (copy) through the terminal with OSC 52; reading only happens when the user pastes |
| Drag and drop | Supported | Not available |
| `JEditorPane`, `JTextPane`, `JLayeredPane`, `JWindow` | Available | Not implemented |
| Ctrl+C | Copy | Copy in text fields; otherwise quits the program |

# Troubleshooting and FAQ

**Lines and borders show as `?` or garbage.**
The locale is not UTF-8. Run `locale` and make sure `LANG` or `LC_ALL` ends in `.UTF-8`, e.g. `export LANG=C.UTF-8`. Also make sure you link with `ncursesw` (wide), not `ncurses`.

**The mouse does not work.**
Use a terminal that supports xterm mouse reporting (practically all of them do). In tmux add `set -g mouse on`. In GNU screen, mouse support is limited.

**A shortcut such as Ctrl+Tab or Ctrl+Shift+S does nothing.**
Many terminals do not send these combinations at all. Use Ctrl+letter, Alt+letter or function keys for shortcuts.

**Alt+letter does nothing on macOS.**
In Terminal.app enable *Use Option as Meta key*, and in iTerm2 set the Option key to *Esc+*.

**My window is empty or too small.**
Call `jframe_pack` or `jframe_set_size` before `jframe_set_visible`. If you add components after the window is visible, call `jcomponent_revalidate(container)`.

**"expected JTable but got JList" (or similar) and the program stops.**
You passed the wrong object to a function, or an object that was already destroyed. The message tells you the function. Use AddressSanitizer to find where the object was freed.

**I edited or deleted the wrong row after sorting the table.**
You used a view index as a model index. Convert with `jtable_convert_row_index_to_model` (see *View index vs. model index*).

**A string I got from a component changed or became garbage.**
Getters return borrowed pointers that change when the component changes. Copy the string with `strdup` if you need it later.

**The UI freezes during a long operation.**
The work is running on the EDT. Move it to a `SwingWorker`.

**A pasted block of text pressed my default button / triggered shortcuts.**
Your terminal does not support bracketed paste, or `NSWING_NO_PASTE` is set. Most modern terminals support it; in tmux it works out of the box.

**Ctrl+C does not reach the clipboard of my desktop.**
The terminal must support OSC 52. In tmux add `set -g set-clipboard on`; some terminals have a setting that must allow programs to write to the clipboard. Check that `NSWING_OSC52` is not `0`.

**The colors look different from the RGB values I chose.**
The terminal only has 256 (or 16) colors, and each RGB color is shown as the nearest one. Check `color_get_terminal_colors()` and `TERM` (use `xterm-256color`).

**Can I use it from C++?**
Yes. The headers have `extern "C"` guards.

# Appendix A: the examples

Every file in `examples/` is a complete program. Build them all with `make` and run them with `./build/<name>`.

| Example | What it shows |
|---|---|
| `hello` | The minimal program: JFrame, JLabel, JButton, ActionListener |
| `form` | A sign-up form: GridLayout, TitledBorder, text and password fields, check boxes, radio buttons + ButtonGroup, mnemonics, default button, validation |
| `layouts` | FlowLayout, BorderLayout, GridLayout, BoxLayout, null layout, all in a CardLayout |
| `events` | KeyListener, MouseListener, wheel, FocusListener, DocumentListener, ItemListener, WindowListener, Timer |
| `notepad` | A complete text editor: menus, accelerators, JFileChooser, find, undo, word wrap, context menu, status bar, "save changes?" on exit |
| `lists` | JList + DefaultListModel (add/delete/move), multiple selection, custom model with 10,000 rows, cell renderer |
| `combobox` | Plain, editable and dependent combo boxes |
| `progress` | JProgressBar (determinate, indeterminate, vertical) and SwingWorker with publish/process, progress and cancellation |
| `slider` | JSlider with ticks, labels, snapping, vertical; ChangeListener |
| `spinner` | JSpinner with number and list models |
| `formatted` | JFormattedTextField: integer range, decimals, masks, custom validator |
| `table` | JTable + DefaultTableModel: sorting, filtering, editing, booleans, renderer, add/delete rows |
| `big_table` | A custom AbstractTableModel with 1,000,000 computed rows and a "go to row" dialog |
| `menus` | Menu bar, submenus, accelerators, check and radio menu items, disabled items, popup menu |
| `dialogs` | Every JOptionPane, a custom modal login JDialog, a modeless JDialog, JColorChooser |
| `tabs` | JTabbedPane on top and at the bottom, mnemonics, disabled tab, adding and closing tabs |
| `split` | Nested JSplitPanes with a list, a text area and a table |
| `tree` | JTree with DefaultTreeModel (add/delete/rename) and a lazy file-system TreeModel |
| `desktop` | JDesktopPane with internal frames: notes and a calculator |
| `gridbag` | A GridBagLayout form that adapts to the window size |
| `actions` | One Action in a menu, a toolbar and a shortcut; InputMap/ActionMap |
| `scroll` | JScrollPane with 200 buttons, scroll bar policies, a standalone JScrollBar |
| `tooltips` | Tooltips, mouse drawing with Graphics, KeyListener, switching Look & Feel |
| `swingset` | Almost every component, in tabs |
| `cell_editors` | **0.4.0**: a JTable whose eight columns use different editors (validated text, combo, list spinner, number spinner, number field, mask, a hand-written check box editor) and a per-column star renderer |
| `calendar` | **0.6.0**: JCalendar on the screen, an order date and a delivery date (JDateChooser, never earlier than the order) and the date dialog; all without a mouse |
| `tree_editing` | **0.4.0**: editable JTree: F2 rename with validation, add a child and name it, delete; a tree edited with a combo box |
| `validation` | **0.4.0**: InputVerifier (age, e-mail) with a Cancel button that bypasses it; DocumentFilters (a hand-written one, digits only, max length) |
| `properties` | **0.4.0**: PropertyChangeListener log and client properties |
| `dates` | **0.4.0**: SpinnerDateModel: dates, times, formats and limits |
| `colors` | **0.4.0**: the 256-color palette, RGB, theme files and `uimanager_put` at run time |
| `clipboard` | **0.4.0**: system clipboard (OSC 52) and bracketed paste |
| `headless_test` | **0.4.0**: a small application tested without a terminal (run it anywhere) |

# Appendix B: keyboard and mouse reference

## Global keys

| Key | Action |
|---|---|
| Tab / Shift+Tab | Next / previous component |
| Arrows (when unused) | Move the focus |
| Enter | Press the focused button, or the window's default button |
| Space | Press the focused button, toggle the focused check box |
| Alt+letter | Mnemonic: button, check box, label, menu, tab |
| F10 | Open the menu bar |
| Shift+F10 / Ctrl+F10 / Alt+Enter | Context menu of the focused component |
| F1 / Ctrl+F1 | Show or hide the tooltip of the focused component |
| Esc | Close the menu or the dialog; cancel cell editing; revert a formatted field |
| Ctrl+Q | Close the active window |
| Ctrl+C | Copy in text fields; otherwise quit (exit code 130) |
| Ctrl+PgUp / Ctrl+PgDn, Alt+PgUp / Alt+PgDn | Previous / next tab (from anywhere inside the tabbed pane) |
| F8 then arrows | Move a JSplitPane divider (Shift = 5 cells) |
| Ctrl+F6 / Ctrl+F4 / Ctrl+F10 | Next internal frame / close it / maximize it |

## Text

| Key | Action |
|---|---|
| Shift+arrows, Shift+Home/End | Select |
| Ctrl+Left / Ctrl+Right | Move by word |
| Ctrl+A | Select all |
| Ctrl+C / Ctrl+X / Ctrl+V | Copy / cut / paste |
| Ctrl+Z / Ctrl+Y | Undo / redo |
| Ctrl+U / Ctrl+K | Delete to the start / end of the line |
| Double / triple click | Select a word / everything |

## Lists, tables and trees

| Key | Action |
|---|---|
| Up / Down, PgUp / PgDn, Home / End | Move the selection (Ctrl+Home/End in tables: first/last row) |
| Shift + movement | Extend the selection |
| Space (lists) / Ctrl+Space (tables) | Toggle the current row in multiple selection |
| Ctrl+A | Select all (tables) |
| Enter / double click | Action listener (open) |
| Typing | Jump to the matching item (lists, combos, trees); start editing (tables) |
| F2 | Edit the current cell (tables) or rename the selected node (editable trees) |
| F3 / Ctrl+F3 | Sort by the current column, as a click on its header / remove the sort (tables) |
| F4 / Alt+Down | Open the list of a combo box or the calendar of a date chooser |
| While editing a cell | Enter saves, Esc cancels, Tab/Shift+Tab save and move; Up/Down save and move (text editors) or belong to the editor (combo boxes, spinners) |
| Space | Toggle a boolean cell (tables); expand/collapse (trees) |
| Left / Right | Collapse / expand (trees); previous / next cell (tables) |

## Mouse

Click to focus and press; double click to open or edit; triple click selects all text; right click opens the context menu; the wheel scrolls; drag to select text, move scroll bar thumbs, sliders and dividers, resize table columns, and move or resize internal frames. Clicking a table header sorts by that column.

## Without a mouse, and on the Linux text console

Every component can be used with the keyboard alone: there is no function that only a mouse reaches, except resizing table columns and moving or resizing internal frames with the mouse (programs set column widths with `jtable_set_column_width`).

The **Linux text console** (`TERM=linux`, the screen you get with Ctrl+Alt+F3 or on a computer without a desktop) has two limits, and the library adapts to both:

- **Its fonts only have the classic PC symbols** (CP437). On `TERM=linux` the library replaces every other symbol it draws with the closest one: heavy and rounded borders become double and square ones, ▸ becomes ►, ✓ becomes √, the eighths of a progress bar become whole blocks. `NSWING_GLYPHS=console` forces this on any terminal and `NSWING_GLYPHS=full` turns it off. It has 8 background colors: bright colors become bold text, and bright backgrounds the normal ones.
- **It does not tell Ctrl or Shift on the arrows and the F-keys, and Alt+F1…F12 switch consoles.** These keys work everywhere, so a program for the console should use them:

| Works on the console | Does not (use the one on the left) |
|---|---|
| Tab / Shift+Tab | — |
| F1…F12, Enter, Esc, arrows, Home/End, PgUp/PgDn, Insert/Delete | Shift+F-keys, Ctrl+F-keys, Ctrl/Shift+arrows |
| Ctrl+letter (Ctrl+S, Ctrl+N...) and Alt+letter (mnemonics) | Alt+F1…F12 (they switch consoles) |
| Alt+Enter: context menu | Shift+F10 / Ctrl+F10 |
| Alt+PgUp / Alt+PgDn: tabs | Ctrl+PgUp / Ctrl+PgDn |
| F3 three times on the first sort column | Ctrl+F3 |
| Ctrl+A to select all the text | Shift+arrows to select part of it |

For a program that runs on the console, give your own commands **F-keys or Ctrl+letter** accelerators, keep F1–F4, F8 and F10 in mind (the library uses them in some components) and test it with `NSWING_GLYPHS=console`. `tests/test_console.c` builds a sale screen and uses it with these keys only.

## Programs for servers: Ubuntu Server, SSH, tmux

A program made with NcurSwing runs the same on a desktop terminal and on a server without a desktop. These cases are tested (each one starting the program, using it with the keyboard and quitting):

| Situation | What the library does |
|---|---|
| Linux text console (`TERM=linux`) | Only the symbols of the console fonts; keys of the table above |
| SSH from PuTTY, Windows Terminal, macOS (`xterm`, `xterm-256color`, `putty`) | Everything, mouse included if the client sends it |
| Inside tmux or screen (`tmux-256color`, `screen`) | Everything |
| Old terminals (`vt100`, `vt220`, `ansi`) | Everything, without colors where there are none |
| Language `C` / `POSIX`, no UTF-8 (minimal servers, some SSH sessions) | ASCII only: lines with `- | +`, and the application's texts without accents ("Ferretería" is shown "Ferreteria", "ñ" as "n", "€" as "E") |
| A small window (down to 10 x 3) or a window resized while the program runs | Everything is laid out again; nothing breaks |
| `TERM=dumb` or an unknown `TERM` | The program does not start and says why and how to fix it |

`NSWING_GLYPHS` forces a symbol set: `full` (Unicode), `console` (the Linux console fonts) or `ascii`.

**Recommendations for a computer that runs your program:**

- Use a UTF-8 language so accents are shown: `LANG=es_ES.UTF-8` (or `C.UTF-8`) in `/etc/default/locale` or in the user's `~/.profile`. Without it the program still works, in ASCII.
- On the text console, a font with Spanish letters and lines: `sudo dpkg-reconfigure console-setup` (UTF-8, "Latin1 and Latin5", Terminus or Fixed), and the keyboard layout with `sudo dpkg-reconfigure keyboard-configuration`.
- The mouse on the text console needs the `gpm` service (`sudo apt install gpm`); without it, everything works with the keyboard.
- To start the program when the user logs in on the console, call it at the end of that user's `~/.profile` (for example `exec /usr/local/bin/my-program`).
- Design screens for 80 columns x 24 rows: it is the size of the text console and the default of most terminals.

# Appendix C: Swing class index

| Swing class | NcurSwing type | Constructor(s) |
|---|---|---|
| `JFrame` | `JFrame` | `jframe_new` |
| `JDialog` | `JDialog` | `jdialog_new(owner, title, modal)` |
| `JPanel` | `JPanel` | `jpanel_new`, `jpanel_new_layout` |
| `Box` | `Box` | `box_new`, `box_create_horizontal_box`, `box_create_vertical_box` |
| `JLabel` | `JLabel` | `jlabel_new`, `jlabel_new_align` |
| `JButton` | `JButton` | `jbutton_new`, `jbutton_new_action` |
| `JToggleButton` | `JToggleButton` | `jtogglebutton_new`, `jtogglebutton_new_selected` |
| `JCheckBox` | `JCheckBox` | `jcheckbox_new`, `jcheckbox_new_selected` |
| `JRadioButton` | `JRadioButton` | `jradiobutton_new`, `jradiobutton_new_selected` |
| `ButtonGroup` | `ButtonGroup` | `buttongroup_new` |
| `JTextField` | `JTextField` | `jtextfield_new`, `jtextfield_new_text` |
| `JPasswordField` | `JPasswordField` | `jpasswordfield_new` |
| `JTextArea` | `JTextArea` | `jtextarea_new`, `jtextarea_new_text` |
| `JFormattedTextField` | `JFormattedTextField` | `jformattedtextfield_new_number`, `_new_mask`, `_new_validator` |
| `JSeparator` | `JSeparator` | `jseparator_new`, `jseparator_new_orientation` |
| `JScrollPane` | `JScrollPane` | `jscrollpane_new` |
| `JScrollBar` | `JScrollBar` | `jscrollbar_new` |
| `JList` | `JList` | `jlist_new`, `jlist_new_items` |
| `DefaultListModel` | `DefaultListModel` | `defaultlistmodel_new` |
| `AbstractListModel` | `ListModel` | `listmodel_new_custom` |
| `JComboBox` | `JComboBox` | `jcombobox_new`, `jcombobox_new_items` |
| `JSlider` | `JSlider` | `jslider_new`, `jslider_new_orientation` |
| `JSpinner` | `JSpinner` | `jspinner_new` + `spinnernumbermodel_new` / `spinnerlistmodel_new` / `spinnerdatemodel_new` |
| `JProgressBar` | `JProgressBar` | `jprogressbar_new`, `jprogressbar_new_orientation` |
| `JTable` | `JTable` | `jtable_new`, `jtable_new_data` |
| `DefaultTableModel` | `DefaultTableModel` | `defaulttablemodel_new` |
| `AbstractTableModel` | `TableModel` | `tablemodel_new_custom` |
| `JTree` | `JTree` | `jtree_new`, `jtree_new_root` |
| `DefaultMutableTreeNode` | `DefaultMutableTreeNode` | `defaultmutabletreenode_new`, `_new_data` |
| `DefaultTreeModel` | `DefaultTreeModel` | `defaulttreemodel_new` |
| `TreeModel` (custom) | `TreeModel` | `treemodel_new_custom` |
| `JSplitPane` | `JSplitPane` | `jsplitpane_new` |
| `JTabbedPane` | `JTabbedPane` | `jtabbedpane_new`, `jtabbedpane_new_placement` |
| `JToolBar` | `JToolBar` | `jtoolbar_new`, `jtoolbar_new_orientation` |
| `JDesktopPane` | `JDesktopPane` | `jdesktoppane_new` |
| `JInternalFrame` | `JInternalFrame` | `jinternalframe_new` |
| `JMenuBar` | `JMenuBar` | `jmenubar_new` |
| `JMenu` | `JMenu` | `jmenu_new` |
| `JMenuItem` | `JMenuItem` | `jmenuitem_new`, `_new_mnemonic`, `_new_action` |
| `JCheckBoxMenuItem` | `JCheckBoxMenuItem` | `jcheckboxmenuitem_new` |
| `JRadioButtonMenuItem` | `JRadioButtonMenuItem` | `jradiobuttonmenuitem_new` |
| `JPopupMenu` | `JPopupMenu` | `jpopupmenu_new` |
| `JOptionPane` | — | `joptionpane_show_message_dialog`, `_confirm_dialog`, `_input_dialog`, `_input_dialog_choices`, `_option_dialog` |
| `JFileChooser` | `JFileChooser` | `jfilechooser_new` |
| `JColorChooser` | — | `jcolorchooser_show_dialog` |
| `FlowLayout`, `BorderLayout`, `GridLayout`, `BoxLayout`, `CardLayout`, `GridBagLayout` | `LayoutManager` | `flowlayout_new...`, `borderlayout_new...`, `gridlayout_new...`, `boxlayout_new`, `cardlayout_new...`, `gridbaglayout_new` |
| `BorderFactory` | `Border` | `borderfactory_create_...` |
| `AbstractAction` | `Action` | `action_new` |
| `KeyStroke` | `KeyStroke` | `keystroke_parse`, `keystroke_get_key_stroke` |
| `Timer` | `Timer` | `timer_new` |
| `SwingWorker` | `SwingWorker` | `swingworker_new` |
| `SwingUtilities.invokeLater` | — | `swingutilities_invoke_later` |
| `UIManager.setLookAndFeel` | `LookAndFeel` | `uimanager_set_look_and_feel` |
| `UIManager.put` | — | `uimanager_put`, `uimanager_load_theme` |
| `TableCellEditor`, `TreeCellEditor`, `DefaultCellEditor` | `CellEditor` | `defaultcelleditor_new_text`, `_new_combo`, `_new_spinner`, `_new_list_spinner`, `_new_number`, `_new_mask`, `_new_validated`; `celleditor_new_custom` |
| `CellEditorListener` | `CellEditorListener` | `celleditor_add_cell_editor_listener` |
| `InputVerifier` | `InputVerifier` (function) | `jcomponent_set_input_verifier` |
| `DocumentFilter` | `DocumentFilter` | `jtextcomponent_set_document_filter`, `documentfilter_max_length`, `_upper_case`, `_digits_only` |
| `PropertyChangeListener` | `PropertyChangeListener` | `jcomponent_add_property_change_listener`, `_for` |
| `JComponent.putClientProperty` | — | `jcomponent_put_client_property`, `jcomponent_get_client_property` |
| `SpinnerDateModel` | `SpinnerModel` | `spinnerdatemodel_new` |
| `Color(r, g, b)` | `Color` | `Color_RGB`, `color_rgb`, `color_index`, `color_decode` |
| `Toolkit.getSystemClipboard` | — | `clipboard_set_contents`, `clipboard_get_contents` |


