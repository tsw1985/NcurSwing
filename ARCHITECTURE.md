# NcurSwing architecture

How the library is built inside. For how to *use* it, read the manual
(`doc/NcurSwing-Manual.pdf`); for how to *write* code in it, read `CODING_STYLE.md`.

## 1. The idea

NcurSwing copies the design of Java Swing in C, on top of ncurses:

| Swing (Java) | NcurSwing (C) |
|---|---|
| `new JButton("OK")` | `jbutton_new("OK")` |
| `button.addActionListener(l)` | `jbutton_add_action_listener(button, function, user_data)` |
| class hierarchy (`JButton extends AbstractButton extends JComponent`) | a struct that starts with its parent struct, plus a table of functions (`ComponentClass`) |
| garbage collector | explicit ownership rules (section 6) |
| Event Dispatch Thread | `nswing_main_loop()`, a single-threaded loop |

The public API keeps Swing's names, so the Swing documentation is a valid guide for the behavior.

## 2. Folders

| Folder | Contents |
|---|---|
| `include/` | The **public API**: `nswing.h` (includes `nswing_ext.h`) and `nswing_test.h` (headless test mode). Applications include only these. |
| `src/` | The implementation. `nsw_internal.h` is the internal header shared by the `.c` files; applications never include it. |
| `tests/` | Headless tests (`make test`). `check.h` is the small test framework. |
| `examples/` | One program per topic, plus `book-contact/` (a complete MVC application) and `app-template/` (start of a new application). |
| `doc/` | The manual: Markdown chapters turned into a PDF by `doc/build.sh`. |
| `tools/` | Project scripts, such as `check_style.py`. |

## 3. Source files

| File | What it contains |
|---|---|
| `component.c` | `JComponent` and containers: hierarchy, sizes, colors, painting order, layout, client properties, property change events. The base of everything. |
| `events.c` | The event loop (EDT): ncurses start-up, keyboard and mouse decoding, focus, timers, `invokeLater`, popups, modal dialogs, tooltips, and the headless test mode. |
| `graphics.c` | `Graphics`: clipped drawing on the screen, colors, Look & Feel and themes. |
| `jframe.c` | `JFrame` / `JDialog` windows and their window stack. |
| `layouts.c`, `gridbag.c` | Layout managers: Flow, Border, Grid, Box, Card and GridBag. |
| `jlabel.c`, `buttons.c`, `text.c`, `lists.c`, `ranges.c`, `scroll.c`, `containers.c` | The components, grouped by family (see the comment at the top of each file). |
| `table.c`, `tree.c`, `celleditor.c` | `JTable`, `JTree` with their models, and the cell editors they share. |
| `dialogs.c` | `JOptionPane`, `JFileChooser`, `JColorChooser`, built from the library's own components. |
| `actions.c` | `KeyStroke`, `Action`, key bindings, clipboard, `SwingWorker`. |
| `borders.c` | Borders. |
| `util.c` | Growable lists (`NswList`), listener records (`NswRec`) and UTF-8 helpers. |

## 4. Components: structs and classes

Every component struct **starts with a `JComponent`** (its "parent part"), so a pointer to a
`JTable` is also a valid pointer to a `JComponent`:

```c
struct JTable {
    JComponent base;      /* must be the first field */
    TableModel *model;
    ...
};
```

What each kind of component does differently is in its **`ComponentClass`**, a table of function
pointers (`src/nsw_internal.h`): `paint`, `preferred_size`, `process_key`, `process_mouse`,
`destroy`, ... A class can point to its `super` class. This is how Java's virtual methods are
written in C.

**Safety checks.** Every component has a `magic` number set at creation and cleared when it is
destroyed. Public functions convert their argument with `nsw_c(pointer)` or
`nsw_cast(pointer, &jtable_class)`; if the pointer is not a live component of the right class, the
program stops with a clear message ("expected JTable but got JButton") instead of corrupting
memory.

To add a new component:

1. Define its struct (first field `JComponent base`) and a `static const ComponentClass`.
2. Write `name_new()` that calls `nsw_new_component(sizeof(MyType), &my_class)`.
3. Implement the class functions it needs, and a `destroy` that frees its own fields only.
4. Declare the public functions in `include/nswing_ext.h`, write a test and an example.

## 5. The event loop (EDT)

`nswing_main_loop()` (in `events.c`) repeats one **step** until the program exits or the last
window closes:

1. Wait with `poll()` for keyboard/mouse input, the next timer, or an `invokeLater` request.
2. Decode the input and send it to the right component: keys to the focus owner (key bindings,
   mnemonics and accelerators first), mouse events to the component under the pointer.
3. Run listeners. **All listeners run on this single thread**, one at a time.
4. If something called `nsw_invalidate()`, lay out the windows again and repaint them, then
   flush the screen.

Modal dialogs (`jdialog_set_visible(dialog, true)`, `joptionpane_show_*`) run the same step in a
**nested loop** until the dialog closes, so the calling code simply waits for the answer.

Other threads (for example a `SwingWorker`) never touch components; they ask the EDT to do it with
`swingutilities_invoke_later`, which wakes the loop through a pipe.

**Headless test mode** (`include/nswing_test.h`) replaces the terminal with a virtual screen of a
given size. Tests type keys, click, and read the screen back, without a real terminal.

## 6. Who frees what (ownership)

C has no garbage collector, so every object has exactly one owner. The complete list for users is
in the manual, chapter *Memory ownership*. The rules that matter most inside the library:

- **A window owns its whole component tree.** Destroying a window destroys its children, menu
  bar, layout managers, borders and listeners. Inside the library, never free a child directly.
- **A view adopts a model that no other view shows** (the application's own listeners do not
  count); a model shared by several views is freed with the last one. Cell editors, spinner
  models, borders and layout managers are **reference counted** (`users`): every user retains
  them and the last release frees them (`nsw_border_retain/release`,
  `nsw_layout_retain/release`, `nsw_celleditor_ref/unref`).
- **Public `*_free` functions refuse objects still in use** (`listmodel_free`,
  `tablemodel_free`, `treemodel_free`, `spinnermodel_free`, `border_free`,
  `layoutmanager_free`, `action_free`): they stop with a message instead of letting a later
  double free corrupt memory. An `Action` counts its buttons (`comps`) and key bindings
  (`bindings`).
- **Popup menus are separate windows.** A `JPopupMenu` attached with
  `jcomponent_set_component_popup_menu` is *not* freed with the component.
- **Every window is registered** (`g_all_windows` in `jframe.c`), shown or hidden. When any
  component is destroyed, `nsw_windows_forget` clears every pointer a window keeps to it:
  focus owner, default button, owner (dialogs) and invoker (popups).
- **Setters copy strings before freeing the old one** (`nsw_set_string`), so
  `set_x(o, get_x(o))` is safe; getters return borrowed pointers that stay valid until the
  next change of that component.
- **Destroyed components are freed after the event (deferred free).** A listener can destroy
  the component that called it. `jcomponent_destroy` frees everything the component owns and
  clears `magic`, but the struct itself goes to a list that `nsw_free_destroyed_components`
  empties when the event is over (end of `step()` outside modal loops, `nswtest_flush` outside
  a modal handler, shutdown, exit). Code that runs after calling listeners checks
  `c->magic == NSW_MAGIC` — valid C, because the memory still exists.
- **Indices that come from the application are checked before any memory access**: model
  events with wrong rows (`list_data_changed`, table `model_changed`), text positions
  (`doc_insert`/`doc_remove`), terminal input (`csi_parameters`, the 1M characters paste
  limit).

Every ownership bug found so far was caught by `make test-asan`: run it after any change that
creates, frees or transfers memory.

## 7. Building and checking

| Command | What it does |
|---|---|
| `make` | Library (`build/libnswing.a`, `build/libnswing.so`) and all examples |
| `make test` | Headless test suite |
| `make test-asan` | The same with AddressSanitizer and UBSan (memory errors and leaks) |
| `make analyze` | Static analysis with `gcc -fanalyzer` (every code path, without running it) |
| `make coverage` | Percentage of each source file that the tests run |
| `make valgrind` | The tests under valgrind: also finds uninitialized reads, and fails if any byte is left at exit (ncurses' own data is suppressed in `tools/valgrind.supp`) |
| `make format` | Applies `.clang-format` to every C file |
| `make check` | `check-format` + `check-style` + `test`: run before every commit |
| `sudo make install`, `make deb` | Install the library, or build a Debian package |
| `doc/build.sh` | Rebuilds the manual (needs pandoc and Chrome) |
