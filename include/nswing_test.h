/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/*
 * NcurSwing - headless test mode (new in 0.4.0).
 *
 * Runs the whole toolkit on a virtual screen: no terminal is needed, so the tests
 * of your application can run in `make test`, in CI or over a pipe. You build the
 * windows as usual, but instead of nswing_main_loop() you drive them with these
 * functions and look at what was painted:
 *
 *     nswtest_init(80, 24);
 *     JFrame *f = build_my_window();
 *     jframe_set_visible(f, true);
 *     nswtest_flush();                       // layout + paint
 *     nswtest_type("hello");                 // keystrokes go to the focus owner
 *     nswtest_press("TAB");
 *     assert(nswtest_screen_contains("hello"));
 *     nswtest_shutdown();
 *
 * Every input function runs the pending invokeLater tasks and repaints before it
 * returns.
 *
 * Modal dialogs (JOptionPane, modal JDialog, JFileChooser, JColorChooser) wait for an
 * answer. In test mode the library calls your "modal handler" instead, with the dialog
 * already painted; it answers like a user would, and the dialog call then returns:
 *
 *     static void press_yes(JFrame *dialog, void *data) {
 *         nswtest_press("ENTER");
 *     }
 *     nswtest_set_modal_handler(press_yes, NULL);
 *     int answer = joptionpane_show_confirm_dialog(...);   // returns YES
 *
 * Opening a modal dialog without a handler stops the test with a clear message.
 */
#ifndef NSWING_TEST_H
#define NSWING_TEST_H

#include <stdio.h>
#include "nswing.h"

#ifdef __cplusplus
extern "C" {
#endif

void nswtest_init(int cols, int rows); /* instead of nswing_init(): virtual screen */
void nswtest_shutdown(void);           /* destroys every window and the screen */
void nswtest_flush(void);              /* invokeLater tasks + layout + paint */
void nswtest_run_timers(void);         /* fires every running Timer once, now */

/* keyboard (to the focus owner of the active window, exactly like real keys) */
void nswtest_key(int key_code, int modifiers); /* VK_* + InputEvent_*_DOWN_MASK */
void nswtest_press(const char *keystroke);     /* "TAB", "shift TAB", "ctrl S", "F2", "ENTER" */
void nswtest_type(const char *utf8);           /* one key per character */
void nswtest_paste(const char *utf8);          /* as if pasted from the terminal */

/* mouse (screen coordinates, 0-based) */
void nswtest_click(int x, int y, int button, int click_count);
void nswtest_click_component(void *c, int dx, int dy, int click_count); /* relative to c */
void nswtest_wheel(int x, int y, int rotation);                         /* -1 up, +1 down */
void nswtest_drag(int from_x, int from_y, int to_x, int to_y);          /* left button held down */
void nswtest_mouse_move(int x, int y); /* no button: hover, tooltips */

/* reading the screen */
const char *nswtest_screen_line(int y); /* UTF-8, trailing spaces removed (static buffer) */
bool nswtest_screen_contains(const char *text);
int nswtest_find_text(const char *text, int *x, int *y); /* 1 if found */
bool nswtest_cell(int x, int y, wchar_t *ch, Color *fg, Color *bg, int *font_style);
void nswtest_dump(FILE *f); /* prints the whole screen (debugging) */
JComponent *nswtest_focus_owner(void);
/* modal dialogs: "handler" is called each time one opens (nested ones too) and must close it */
typedef void (*NswTestModalHandler)(JFrame *dialog, void *user_data);
void nswtest_set_modal_handler(NswTestModalHandler handler, void *user_data);

#ifdef __cplusplus
}
#endif
#endif /* NSWING_TEST_H */
