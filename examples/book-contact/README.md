# book-contact: a phone book with NcurSwing

A very small CRUD (create, read, update, delete) of contacts with three fields,
**Name**, **First Name** and **Phone**, saved in the file `contact.dat`.
It is split into Model-View-Controller so that each file does one thing.

```sh
make            # builds the NcurSwing library (if needed) and ./book-contact
./book-contact  # or: ./book-contact other-file.dat
make test       # tests of the model, the main window and the dialogs (no terminal needed)
```

## The files

| Part | File | What it does |
|---|---|---|
| Model | `contact.h`, `contact.c` | `Contact` and `ContactBook`: add, update, remove, search, validation rules, load/save `contact.dat`. Plain C, no windows. |
| Shared state | `app.h` | The `App` struct: the book, the widgets the program needs later, and the Actions. |
| Controller | `controller.h`, `controller.c` | The commands. Each one asks a view, changes the model and refreshes the window. Also creates the `Action`s. |
| Views | `views.h` | The functions of every view. |
| | `main_window.c` | JFrame with the JTable (a custom `TableModel` that reads the book), the search box (`RowFilter`) and the status bar. |
| | `menu.c` | Menu bar, toolbar and the table's right-click menu, all built from the same Actions. |
| | `contact_dialog.c` | The form in a modal `JDialog` (GridBagLayout, `DocumentFilter`s, error message). |
| | `add_contact.c` | "Add" = the form, empty. |
| | `edit_contact.c` | "Edit" = the form, filled. |
| | `delete_contact.c` | "Delete" = a `JOptionPane` confirmation. |
| Program | `main.c` | Loads the book, creates the actions and the window, runs the loop, frees everything. |
| Tests | `tests/test_book.c` | Model tests, and headless tests of the main window and of the dialogs (answered with `nswtest_set_modal_handler`). |

## How a command travels (example: "Edit")

1. The user presses **Ctrl+E**, clicks **Edit** in the toolbar or the menu, double-clicks a row, or presses Enter on it.
2. All of them run the same `Action`, whose listener calls `controller_edit_contact(app)` (`controller.c`).
3. The controller asks the main window which contact is selected (`main_window_selected_contact`), copies it, and calls the view `edit_contact_view` (`edit_contact.c`).
4. The view opens the modal form (`contact_dialog_run`). `jdialog_set_visible(dialog, true)` **waits** there until the user closes it. "Save" checks the data with the model's rule `contact_validate`; if it is wrong, the error is shown and the dialog stays open.
5. Back in the controller: `contactbook_update` changes the model, and `main_window_refresh` tells the table (`tablemodel_fire_table_data_changed`) and updates the status bar and the title (`*` = not saved).

Add and delete follow exactly the same steps.

## Keys

| Key | Command |
|---|---|
| Ctrl+N | Add a contact |
| Ctrl+E, Enter, double click | Edit the selected contact |
| Ctrl+D | Delete the selected contact |
| Ctrl+S | Save to `contact.dat` |
| Ctrl+Q, `[×]` | Quit (asks to save the changes) |
| Alt+R | Go to the search box |
| F1 | About |
| Right click / Shift+F10 | Popup menu on the table |
| Click a column header | Sort by that column |

In the form: Tab moves between fields, Enter saves, Esc cancels, Alt+N / Alt+F / Alt+P jump to a field.

## What it uses from NcurSwing

JFrame, modal JDialog, JMenuBar/JMenu, JToolBar, JPopupMenu, Action (one command in four places,
enabled only when a contact is selected), JTable with a custom TableModel, sorting and RowFilter,
JTextField with DocumentListener (live search) and DocumentFilter (phone and length limits),
GridBagLayout, BorderLayout, FlowLayout, TitledBorder, JLabel with mnemonics, JOptionPane,
WindowListener (ask before closing) and the headless test mode (`nswing_test.h`).

## The file

`contact.dat` is plain text, one contact per line with the three fields separated by a tab:

```
Ana	García	+34 600 111 222
```

The first time, when the file does not exist yet, the program starts with three sample contacts.
