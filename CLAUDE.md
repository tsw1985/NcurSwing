# NcurSwing: instructions for AI assistants

NcurSwing is a C11 library that copies Java Swing on top of ncurses. Read these two files before
changing code; they are part of these instructions:

- `CODING_STYLE.md`: how the code must look. **The main rule: a person who is learning to program
  must be able to read it.** No `?:`, no compound literals, one declaration per line, braces
  always, full-word names, short functions.
- `ARCHITECTURE.md`: how the library is organized, and who frees what.

**The API is frozen.** Since 1.0.0, programs are written against this library and must never
have to change when it is updated. Read "Compatibility of the public API" below before you
touch anything in `include/`.

## Commands

```sh
make                 # library + examples
make test            # headless tests (no terminal needed)
make test-asan       # tests with AddressSanitizer: required after any memory change
make valgrind        # tests under valgrind: no error and no byte left at exit (slower)
make format          # apply .clang-format
make check           # check-format + check-style + test + check-abi
make check-abi       # the library against the saved 1.x libraries (abidiff)
cd examples/book-contact && make test   # the example application has its own tests
```

## Rules for every change

1. **Before you say a task is finished, `make check` and `make test-asan` must pass** with no
   compiler warning, and `make valgrind` too when the change allocates or frees memory.
   Report the real result; if something fails, say so.
2. Follow `CODING_STYLE.md` in all new or changed code. When you touch a function that still uses
   short names (`n`, `ix`, `roww`), rename them to full words (`e` for events and `g` for
   `Graphics` are allowed, as in Swing).
3. New features and bug fixes need a test in `tests/` (headless mode). A bug fix test must fail
   without the fix.
4. Keep the Swing names and behavior. When Swing has the feature, copy its API
   (`jtable_set_row_height` = `JTable.setRowHeight`) and mention it in a comment.
5. The public API is `include/`, and it is frozen: see the next section. Every new public
   function is documented in the manual (`doc/*.md`) and, when useful, in an example.
6. Code, comments and documentation are written in **English**. Talk to the user in the language
   they use.
7. Do not commit, push or tag: the user does that.
8. If a task needs a tool that is not installed (pandoc, clang-format, ...), ask the user to
   install it instead of working around it.
9. Do not add dependencies beyond ncursesw, pthreads and the C standard library.
10. The library is MPL 2.0: every new file in `src/` or `include/` starts with the license
    notice shown in `CONTRIBUTING.md`. Examples are CC0 (no notice needed).

## Compatibility of the public API (since 1.0.0)

A program written for 1.0 must compile, link and run **unchanged** with every later 1.x, and a
program already compiled must keep running when only the library is replaced. So, in
`include/`:

1. **Never remove or rename** a function, macro, constant, type or struct field.
2. **Never change a function's signature**: parameter types, their number and order, the return
   type. Parameter *names* may change.
3. **Never change the value** of a constant (`VK_F3`, `JFrame_EXIT_ON_CLOSE`, ...).
4. **Never change what a function does**, except to fix a bug. If a different behavior is
   needed, add a new function or an option that is off by default.
5. **Public structs** that the program creates or fills (listeners, `*Fns`, `DocumentFilter`,
   `GridBagConstraints`): never add, remove or reorder fields. A new field takes the place of
   one of the `reserved` pointers at the end (same size), and the library must treat zero
   there as "not given", which is the old behavior. Structs that only the library creates
   (events, `LookAndFeel`) may get new fields at the end.
6. **Only add.** New features are new functions (`jtable_set_foo`), new constants, new types.
7. If something old is wrong or badly named, keep it working and mark it deprecated in a
   comment pointing to the new function; never remove it within 1.x.
8. Ownership and lifetime rules of existing functions never change (who frees what, what is
   borrowed).

Three checks enforce this, and **none of them may be edited to make a change pass**:

- `tests/test_api_1_0.c` (generated, part of `make test`) declares every 1.0 function again and
  checks every constant: a changed signature does not compile, a removed function does not link.
- `make check-abi` compares the library with `abi/libnswing-1.0.so.xz` using abidiff: a changed
  struct or parameter type fails, new functions are fine.
- `check-style` requires the structs of rule 5 to be declared with `= {...}`, so their unnamed
  and `reserved` fields are zero.

If a request can only be done by breaking a rule above, **stop and tell the user**: that would
be version 2.0, which is the user's decision. When the user releases a new minor version, run
`make freeze-api abi-baseline` once (it writes `tests/test_api_1_<minor>.c` and
`abi/libnswing-1.<minor>.so.xz`; both refuse to overwrite an existing file).

Bug fixes go in a new patch version (1.0.1), new functions in a new minor version (1.1.0):
update `NSWING_VERSION` in `include/nswing.h` and `CHANGELOG.md`.

## Things that are easy to get wrong

- A listener may destroy the component that called it: after calling listeners, check
  `c->magic == NSW_MAGIC` before touching the component (valid: destroyed components are
  freed only after the event, see ARCHITECTURE.md section 6).
- Modal dialogs in headless tests need `nswtest_set_modal_handler` (it answers them).
- Never `free(x); x = nsw_strdup(value);` in a setter: use `nsw_set_string(&x, value)`, which
  copies first (value may point to the old text).
- Shared objects (borders, layouts, models, cell editors, actions) are counted: retain and
  release them, never free them directly.
- Check indices that come from the application before any memcpy/memmove or array access.
- `JPopupMenu` is a separate window: it is not freed with the component that uses it.
- Getters return borrowed pointers; `tablemodel_get_value_at` rotates 16 buffers (the
  library itself should use `tablemodel_copy_value_at` when it keeps the text).
- Everything declared in `src/nsw_internal.h` is hidden from `libnswing.so` (`#pragma GCC
  visibility`): a function that must be public goes in `include/`, not there.
- Examples use only the public API, never `src/nsw_internal.h`.
