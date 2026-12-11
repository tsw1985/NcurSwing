# NcurSwing coding style

## The one principle

**Someone who is learning to program for the first time must be able to read this code.**

Every rule below follows from it. When a rule is not enough to decide, choose the version that
needs less knowledge of C to understand. Longer code is fine; clever code is not.

Two tools enforce most of the rules. Run them before every commit:

```sh
make format        # fixes the layout (clang-format, rules in .clang-format)
make check         # check-format + check-style + tests: must print no problem
```

Rules marked **[auto]** are checked by `make check`. The others are checked in code review.

---

## 1. Layout

- **[auto]** 4 spaces per level, never tabs. Lines of at most 100 columns.
- **[auto]** Braces always, even for one statement. The opening brace stays on the same line:

  ```c
  if (count == 0) {
      return;
  }
  ```

- **[auto]** One statement per line. Nothing is squeezed onto one line:
  no `if (x) return;`, no `case A: f(); break;` on one line, no one-line functions.
- **[auto]** A call that does not fit on one line puts one argument per line.
- One blank line between functions. Blank lines inside a function separate its steps.

## 2. Simple expressions

- **[auto] No ternary operator `?:`.** Use `if` / `else`:

  ```c
  /* no */
  int width = vertical ? 1 : 3;

  /* yes */
  int width = 3;
  if (vertical) {
      width = 1;
  }
  ```

  When the same choice appears in many places, write a small function with a clear name
  (for example `nsw_glyph(L'▶', '>')`, `nsw_str_or(title, "Untitled")`).

- **[auto] One declaration per line**: `int x;` and `int y;` on two lines, never `int x, y;`.
  This also applies to struct fields.
- **[auto] One assignment per statement**: `a = 0; b = 0;`, never `a = b = 0;`.
- **[auto] No assignment inside a condition.** Do it on the line before:

  ```c
  /* no */
  while ((entry = readdir(dir))) { ... }

  /* yes */
  while (true) {
      struct dirent *entry = readdir(dir);
      if (entry == NULL) {
          break; /* no more entries */
      }
      ...
  }
  ```

- **[auto] `++` and `--` only as a statement of their own** (`count++;`) or in the header
  of a `for`. Never inside another expression:

  ```c
  /* no */
  items[count++] = item;

  /* yes */
  items[count] = item;
  count++;
  ```

- **[auto] No `goto`.**
- Compare explicitly when it helps the reader: `if (pointer != NULL)`, `if (count == 0)`.
  `if (visible)` is fine for a `bool`.
- Do not depend on operator precedence that a beginner would have to look up. Add parentheses,
  or better, split the expression into named variables.
- No comma operator, no bit tricks to save a line (`x & 3` instead of `x % 4`), no pointer
  arithmetic when an index works (`text[i]` instead of `*(text + i)`).

## 3. Structs

- **[auto] No compound literals** (`(Dimension){10, 2}`, `&(KeyListener){...}`).
  Declare a variable with a name, one field per line:

  ```c
  KeyListener key_listener = {
      .key_pressed = on_key_pressed,
      .user_data = app,
  };
  jcomponent_add_key_listener(field, &key_listener);
  ```

  The trailing comma after the last field keeps clang-format from joining the lines.
- Small value types have constructors, like `new Dimension(w, h)` in Java:
  `dimension_make`, `point_make`, `rectangle_make`, `insets_make`.
- **[auto]** Always use designated initializers (`.field = value`), never positional ones
  (`{on_stopped, on_canceled, &a}`): the reader must see which field gets which value.
- **[auto]** Listener and model structs (`KeyListener`, `TableModelFns`, `DocumentFilter`, ...)
  are always declared with `= {...}`, never empty and then filled field by field: the fields
  you do not name, and the `reserved` fields at the end, must be zero (a later 1.x version may
  give them a meaning, and zero means "not used"). `= {0}` is fine when you fill it later.

## 4. Names

- **Full words.** `table`, `column`, `width`, `selected_row`, `listener`; not `t`, `c`, `w`,
  `sr`, `l`. A one-letter name is only acceptable for:
  - a loop counter (`i`, `j`, `k`) and coordinates (`x`, `y`, `w`, `h` next to them);
  - `e` for the event a listener receives and `g` for `Graphics`, as in every Swing program.
- Name a variable after **what it is**, not its type, when it matters: the container of a layout
  is `container` and each of its components is `child`.
- Functions: `class_verb_object` in `snake_case`, following the Swing method they copy:
  `jtable_get_selected_row` = `JTable.getSelectedRow`.
- Types: `CamelCase` like Swing (`JTable`, `TableModel`). Constants: `Class_NAME`
  (`JFrame_EXIT_ON_CLOSE`).
- Internal functions shared between files start with `nsw_` and are declared in
  `src/nsw_internal.h`. Functions used in one file only are `static`.
- A `bool` reads like a question: `visible`, `is_editing`, `has_focus`.

> In 0.5.0 the library was renamed to follow these rules (`JTable *t` became `table`, `void *d`
> became `data`, ...). Some short local names remain (`n`, `ix`, `roww`): **when you change a
> function, give them full names.**

## 5. Functions

- One function does one thing, and its name says what. If you need "and" to describe it,
  split it.
- Aim for functions that fit on one screen (about 40 lines). A long function is split into
  steps with names.
- At most about 5 parameters. More than that: pass a struct.
- Return early for errors and special cases instead of nesting `if`s:

  ```c
  if (table == NULL) {
      return;
  }
  /* the normal case, not indented */
  ```

## 6. Comments

- Comments explain **why**, or what a block does as a whole. Do not repeat the code
  (`i++; /* add one to i */`).
- Every public function in `include/` has a comment when its name does not say everything
  (ownership, NULL, units, what it returns on error).
- Write comments and documentation in English. The code is read by people from anywhere.
- Mention the Swing equivalent when there is one: `/* JTable.setRowSorter */`.

## 7. Memory and errors

- Follow the ownership rules of the manual (chapter *Memory ownership*) and of
  `ARCHITECTURE.md`. Whoever creates something must know who frees it; write it in a comment
  when it is not obvious.
- `malloc` / `calloc` / `realloc` results are always checked:
  `if (pointer == NULL) { nsw_fatal("out of memory"); }`.
- Copy strings that you keep (`nsw_strdup`). Never keep a pointer returned by a getter.
- `make test-asan` must stay clean: no leak, no invalid access.

## 8. Tests

- Every new feature and every bug fix comes with a test in `tests/` (headless mode,
  `include/nswing_test.h`). A bug fix test must fail without the fix.
- Tests follow the same style rules as the library.

## 9. Examples

- Examples in `examples/` are teaching material: they follow every rule, and they only use the
  public API (`#include <nswing.h>`), never `src/nsw_internal.h`.
