# Contributing to NcurSwing

Thank you for wanting to improve NcurSwing. Fixes, new components, tests, documentation and
bug reports are all welcome.

**If you fixed or improved something for your own program, please send it here.** You keep
the credit, everybody gets the fix, and you do not have to carry your own patched copy of the
library through every new version. (If you distribute a program built with modified library
files, the MPL 2.0 asks you to publish those files anyway: sending them here is the easiest
way to do it.)

## Reporting a bug

Open an issue with:

- what you did, what you expected and what happened;
- the smallest program that shows it (a headless test is perfect, see `include/nswing_test.h`);
- your terminal and system: `echo $TERM $LANG`, the distribution, and the NcurSwing version
  (`NSWING_VERSION` in `nswing.h`).

## Sending a change

1. Fork the repository and make a branch for your change.
2. Read [`CODING_STYLE.md`](CODING_STYLE.md) and [`ARCHITECTURE.md`](ARCHITECTURE.md). The main
   rule: **someone who is learning to program must be able to read the code.**
3. Add a test in `tests/` (headless, no terminal needed). A bug fix needs a test that fails
   without the fix.
4. Before you send it, everything must pass:

   ```sh
   make format       # fixes the layout (needs clang-format)
   make check        # style + tests + compatibility (needs abigail-tools)
   make test-asan    # memory errors (AddressSanitizer)
   make valgrind     # when your change allocates or frees memory
   ```

5. Open a pull request that explains what the change does and why.

## Compatibility: the one rule that is never bent

Programs are written against this library, and they must never have to change when it is
updated. Inside a major version (1.x):

- nothing public (`include/`) is removed, renamed or changed: no function, parameter, macro,
  constant, type or struct field;
- new features are **new** functions;
- the behavior of a function only changes to fix a bug.

`make check` enforces this (`tests/test_api_1_0.c` and `make check-abi`). Those checks are never
edited to make a change pass. The full rules are in [`CLAUDE.md`](CLAUDE.md), section
"Compatibility of the public API".

## License of your contribution

NcurSwing is under the [Mozilla Public License 2.0](LICENSE). By sending a contribution you
confirm that you wrote it (or have the right to send it), and that it is distributed under the
MPL 2.0, like the rest of the library. Changes to the examples (`examples/`) are under CC0 1.0,
like the examples. New files of the library start with the same notice as the existing ones:

```c
/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
```

You may add your own name on a new line (`Copyright (c) 2026 Your Name`) in files you changed
substantially.

## Using AI assistants

Allowed, under the same rules as any other change. The instructions for them are in
[`CLAUDE.md`](CLAUDE.md) (and [`AGENTS.md`](AGENTS.md)). You are responsible for every line you
send: read it, understand it, and make sure the checks pass.
