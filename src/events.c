/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* EDT: ncurses initialization, event loop, keyboard, mouse, focus, Timers,
 * popups, modal dialogs and tooltips. */
#include "nsw_internal.h"
#include <locale.h>
#include <signal.h>
#include <time.h>
#include <wctype.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>

bool nsw_initialized = false;
static bool g_exit_requested = false;
static int g_exit_code = 0;
static bool g_need_layout = true;
static int g_cursor_x = -1;
static int g_cursor_y = -1;
static pthread_t g_edt;
static bool g_edt_set = false;
JComponent *nsw_mouse_capture = NULL;

/* ---------------- window stack ---------------- */
#define NSW_MAX_WINDOWS 64
static NswWindow *g_windows[NSW_MAX_WINDOWS];
static int g_nwindows = 0;

int nsw_window_count(void) {
    return g_nwindows;
}
NswWindow *nsw_window_at(int i) {
    if (i >= 0 && i < g_nwindows) {
        return g_windows[i];
    } else {
        return NULL;
    }
}
NswWindow *nsw_top_window(void) {
    if (g_nwindows) {
        return g_windows[g_nwindows - 1];
    } else {
        return NULL;
    }
}

void nsw_window_stack_push(NswWindow *window) {
    nsw_window_stack_remove(window);
    if (g_nwindows >= NSW_MAX_WINDOWS) {
        nsw_fatal("too many open windows");
    }
    g_windows[g_nwindows] = window;
    g_nwindows++;
    nsw_invalidate();
}

void nsw_window_stack_remove(NswWindow *w) {
    for (int i = 0; i < g_nwindows; i++) {
        if (g_windows[i] == w) {
            memmove(&g_windows[i],
                    &g_windows[i + 1],
                    sizeof(NswWindow *) * (size_t)(g_nwindows - i - 1));
            g_nwindows--;
            nsw_invalidate();
            return;
        }
    }
}

/* ---------------- mouse state ---------------- */
static JComponent *g_mouse_pressed = NULL;
static JComponent *g_hover;
static void hide_tooltip(void);
static JComponent *g_last_click = NULL;
static long g_last_click_time = 0;
static int g_click_count = 0;

void nsw_forget_component(JComponent *component) {
    nsw_windows_forget(component); /* every window, also the hidden ones */
    for (int i = 0; i < g_nwindows; i++) {
        NswWindow *window = g_windows[i];
        if (window->focus_owner == component) {
            window->focus_owner = NULL;
        }
        if ((JComponent *)window->default_button == component) {
            window->default_button = NULL;
        }
    }
    if (g_mouse_pressed == component) {
        g_mouse_pressed = NULL;
    }
    if (nsw_mouse_capture == component) {
        nsw_mouse_capture = NULL;
    }
    if (g_hover == component) {
        g_hover = NULL;
        hide_tooltip();
    }
    if (g_last_click == component) {
        g_last_click = NULL;
    }
}

/* ---------------- helpers ---------------- */
long nsw_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

void nsw_invalidate(void) {
    g_need_layout = true;
}
void nsw_request_repaint(void) { /* repainted after every event */
}
void nsw_set_cursor(int ax, int ay) {
    g_cursor_x = ax;
    g_cursor_y = ay;
}

/* ---------------- extended keys (Ctrl/Alt + arrows) ---------------- */
typedef struct {
    const char *cap;
    int vk;
    int mods;
    int code;
} ExtKey;
static ExtKey g_ext[] = {
    {"kUP5", VK_UP, InputEvent_CTRL_DOWN_MASK, 0},
    {"kDN5", VK_DOWN, InputEvent_CTRL_DOWN_MASK, 0},
    {"kLFT5", VK_LEFT, InputEvent_CTRL_DOWN_MASK, 0},
    {"kRIT5", VK_RIGHT, InputEvent_CTRL_DOWN_MASK, 0},
    {"kHOM5", VK_HOME, InputEvent_CTRL_DOWN_MASK, 0},
    {"kEND5", VK_END, InputEvent_CTRL_DOWN_MASK, 0},
    {"kDC5", VK_DELETE, InputEvent_CTRL_DOWN_MASK, 0},
    {"kUP3", VK_UP, InputEvent_ALT_DOWN_MASK, 0},
    {"kDN3", VK_DOWN, InputEvent_ALT_DOWN_MASK, 0},
    {"kLFT3", VK_LEFT, InputEvent_ALT_DOWN_MASK, 0},
    {"kRIT3", VK_RIGHT, InputEvent_ALT_DOWN_MASK, 0},
    {"kUP", VK_UP, InputEvent_SHIFT_DOWN_MASK, 0},
    {"kDN", VK_DOWN, InputEvent_SHIFT_DOWN_MASK, 0},
    {"kNXT5", VK_PAGE_DOWN, InputEvent_CTRL_DOWN_MASK, 0},
    {"kPRV5", VK_PAGE_UP, InputEvent_CTRL_DOWN_MASK, 0},
    {"kNXT3", VK_PAGE_DOWN, InputEvent_ALT_DOWN_MASK, 0},
    {"kPRV3", VK_PAGE_UP, InputEvent_ALT_DOWN_MASK, 0},
    {"kNXT2", VK_PAGE_DOWN, InputEvent_SHIFT_DOWN_MASK, 0},
    {"kPRV2", VK_PAGE_UP, InputEvent_SHIFT_DOWN_MASK, 0},
    {"kHOM2", VK_HOME, InputEvent_SHIFT_DOWN_MASK, 0},
    {"kEND2", VK_END, InputEvent_SHIFT_DOWN_MASK, 0},
    {"kHOM6", VK_HOME, InputEvent_CTRL_DOWN_MASK | InputEvent_SHIFT_DOWN_MASK, 0},
    {"kEND6", VK_END, InputEvent_CTRL_DOWN_MASK | InputEvent_SHIFT_DOWN_MASK, 0},
    {"kLFT6", VK_LEFT, InputEvent_CTRL_DOWN_MASK | InputEvent_SHIFT_DOWN_MASK, 0},
    {"kRIT6", VK_RIGHT, InputEvent_CTRL_DOWN_MASK | InputEvent_SHIFT_DOWN_MASK, 0},
    {"kUP6", VK_UP, InputEvent_CTRL_DOWN_MASK | InputEvent_SHIFT_DOWN_MASK, 0},
    {"kDN6", VK_DOWN, InputEvent_CTRL_DOWN_MASK | InputEvent_SHIFT_DOWN_MASK, 0},
    {"kIC5", VK_INSERT, InputEvent_CTRL_DOWN_MASK, 0},
    {"kIC2", VK_INSERT, InputEvent_SHIFT_DOWN_MASK, 0},
    {"kDC3", VK_DELETE, InputEvent_ALT_DOWN_MASK, 0},
};

static void init_ext_keys(void) {
    for (size_t i = 0; i < sizeof g_ext / sizeof g_ext[0]; i++) {
        char *s = tigetstr((char *)g_ext[i].cap);
        if (s && s != (char *)-1) {
            int code = key_defined(s);
            if (code > 0) {
                g_ext[i].code = code;
            }
        }
    }
}

/* ---------------- init / shutdown ---------------- */
static int g_wake_pipe[2] = {-1, -1};

static void on_signal(int sig) {
    nswing_shutdown();
    signal(sig, SIG_DFL);
    raise(sig);
}

static void common_init_after_screen(void);
static void register_exit_cleanup(void);

void nswing_init(void) {
    if (nsw_initialized) {
        return;
    }
    g_edt = pthread_self();
    g_edt_set = true;
    setlocale(LC_ALL, "");
    if (!getenv("ESCDELAY")) {
        setenv("ESCDELAY", "25", 0);
    }
    /* newterm instead of initscr: initscr exits by itself on an unknown TERM, with a message
     * that does not say how to fix it */
    const char *term = nsw_str_or(getenv("TERM"), "");
    SCREEN *screen = newterm(NULL, stdout, stdin);
    if (screen == NULL) {
        fprintf(stderr,
                "NcurSwing: unknown terminal type \"%s\" (the TERM variable).\n"
                "Try TERM=xterm-256color, or TERM=linux on the Linux text console.\n",
                term);
        exit(1);
    }
    set_term(screen);
    const char *cursor_address = tigetstr("cup");
    if (cursor_address == NULL || cursor_address == (char *)-1) {
        /* "dumb" terminals: nothing could be drawn, the program would run blind */
        endwin();
        fprintf(stderr,
                "NcurSwing: the terminal \"%s\" cannot move the cursor, so windows cannot be "
                "drawn.\nRun the program in a real terminal (or set TERM=xterm-256color).\n",
                term);
        exit(1);
    }
    nsw_initialized = true;
    common_init_after_screen();
    if (!getenv("NSWING_NO_PASTE")) {
        fputs("\033[?2004h", stdout);
        fflush(stdout);
    } /* bracketed paste */
    atexit(nswing_shutdown);
    register_exit_cleanup();
    signal(SIGTERM, on_signal);
    signal(SIGSEGV, on_signal);
    signal(SIGABRT, on_signal);
    signal(SIGHUP, on_signal);
}

/* ---------------- memory kept for the whole program ---------------- */
static NswList g_timers; /* running timers (the Timers themselves belong to the user) */

/* Frees the library's own caches when the program ends. They are not leaks, but without this
 * valgrind would list them as "still reachable" and hide the memory of the application. */
static void free_exit_caches(void) {
    nsw_free_destroyed_components();
    nsw_list_clear(&g_timers);
    nsw_reset_color_pairs();
    nsw_clipboard_free();
}

/* called by nswing_init and nswtest_init; registers free_exit_caches only once */
static void register_exit_cleanup(void) {
    static bool registered = false;
    if (registered) {
        return;
    }
    registered = true;
    atexit(free_exit_caches);
}

static void common_init_after_screen(void) {
    raw();
    noecho();
    nonl();
    keypad(stdscr, TRUE);
    meta(stdscr, TRUE);
    if (has_colors()) {
        start_color();
        use_default_colors();
    }
    nsw_reset_color_pairs();
    mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(0);
    curs_set(0);
    init_ext_keys();
    nsw_laf_init();
    if (g_wake_pipe[0] < 0 && pipe(g_wake_pipe) == 0) {
        fcntl(g_wake_pipe[0], F_SETFL, O_NONBLOCK);
        fcntl(g_wake_pipe[1], F_SETFL, O_NONBLOCK);
    }
}

void nsw_ensure_init(void) {
    nswing_init();
}

void nswing_shutdown(void) {
    if (!nsw_initialized) {
        return;
    }
    nsw_initialized = false;
    if (nsw_test_mode) {
        return;
    }
    curs_set(1);
    endwin();
    if (!getenv("NSWING_NO_PASTE")) {
        fputs("\033[?2004l", stdout);
        fflush(stdout);
    }
}

void nswing_exit(int code) {
    g_exit_code = code;
    g_exit_requested = true;
}

bool swingutilities_is_event_dispatch_thread(void) {
    return !g_edt_set || pthread_equal(pthread_self(), g_edt);
}

/* ---------------- invokeLater (thread safe) ---------------- */
typedef struct Later {
    void (*fn)(void *);
    void *data;
    struct Later *next;
} Later;
static Later *g_later_head = NULL;
static Later *g_later_tail = NULL;
static pthread_mutex_t g_later_mx = PTHREAD_MUTEX_INITIALIZER;

static void wake_loop(void) {
    if (g_wake_pipe[1] >= 0) {
        char c = 1;
        ssize_t r = write(g_wake_pipe[1], &c, 1);
        (void)r;
    }
}

void swingutilities_invoke_later(void (*fn)(void *), void *data) {
    Later *later = malloc(sizeof *later);
    if (!later) {
        nsw_fatal("out of memory");
    }
    later->fn = fn;
    later->data = data;
    later->next = NULL;
    pthread_mutex_lock(&g_later_mx);
    if (g_later_tail) {
        g_later_tail->next = later;
    } else {
        g_later_head = later;
    }
    g_later_tail = later;
    pthread_mutex_unlock(&g_later_mx);
    if (!swingutilities_is_event_dispatch_thread()) {
        wake_loop();
    }
}

typedef struct {
    void (*fn)(void *);
    void *data;
    bool done;
    pthread_mutex_t mx;
    pthread_cond_t cv;
} WaitCall;
static void run_wait_call(void *p) {
    WaitCall *w = p;
    w->fn(w->data);
    pthread_mutex_lock(&w->mx);
    w->done = true;
    pthread_cond_signal(&w->cv);
    pthread_mutex_unlock(&w->mx);
}
void swingutilities_invoke_and_wait(void (*fn)(void *), void *data) {
    if (swingutilities_is_event_dispatch_thread()) {
        fn(data);
        return;
    }
    WaitCall w = {
        .fn = fn,
        .data = data,
    };
    pthread_mutex_init(&w.mx, NULL);
    pthread_cond_init(&w.cv, NULL);
    swingutilities_invoke_later(run_wait_call, &w);
    pthread_mutex_lock(&w.mx);
    while (!w.done) {
        pthread_cond_wait(&w.cv, &w.mx);
    }
    pthread_mutex_unlock(&w.mx);
    pthread_mutex_destroy(&w.mx);
    pthread_cond_destroy(&w.cv);
}

static bool later_pending(void) {
    pthread_mutex_lock(&g_later_mx);
    bool r = g_later_head != NULL;
    pthread_mutex_unlock(&g_later_mx);
    return r;
}

static void run_later(void) {
    pthread_mutex_lock(&g_later_mx);
    Later *later = g_later_head;
    g_later_head = NULL;
    g_later_tail = NULL;
    pthread_mutex_unlock(&g_later_mx);
    while (later) {
        Later *next = later->next;
        later->fn(later->data);
        free(later);
        later = next;
    }
}

/* ---------------- Timer ---------------- */
struct Timer {
    int delay;
    int initial_delay;
    bool repeats;
    bool running;
    long next_fire;
    ActionListener fn;
    void *data;
    char *cmd;
};

Timer *timer_new(int delay, ActionListener fn, void *data) {
    Timer *timer = calloc(1, sizeof *timer);
    if (!timer) {
        nsw_fatal("out of memory");
    }
    timer->delay = delay;
    timer->initial_delay = delay;
    timer->repeats = true;
    timer->fn = fn;
    timer->data = data;
    return timer;
}
void timer_start(Timer *timer) {
    if (timer->running) {
        return;
    }
    timer->running = true;
    timer->next_fire = nsw_now_ms() + timer->initial_delay;
    nsw_list_add(&g_timers, timer);
}
void timer_stop(Timer *timer) {
    if (!timer->running) {
        return;
    }
    timer->running = false;
    nsw_list_remove(&g_timers, timer);
}
void timer_restart(Timer *timer) {
    timer_stop(timer);
    timer_start(timer);
}
bool timer_is_running(Timer *timer) {
    return timer->running;
}
void timer_set_delay(Timer *timer, int d) {
    timer->delay = d;
}
void timer_set_initial_delay(Timer *timer, int d) {
    timer->initial_delay = d;
}
void timer_set_repeats(Timer *timer, bool r) {
    timer->repeats = r;
}
void timer_set_action_command(Timer *timer, const char *cmd) {
    nsw_set_string(&timer->cmd, cmd);
}
void timer_free(Timer *timer) {
    if (!timer) {
        return;
    }
    timer_stop(timer);
    free(timer->cmd);
    free(timer);
}

static int timers_timeout(void) {
    if (g_timers.n == 0) {
        return -1;
    }
    long now = nsw_now_ms();
    long best = -1;
    for (int i = 0; i < g_timers.n; i++) {
        long d = ((Timer *)g_timers.items[i])->next_fire - now;
        if (d < 0) {
            d = 0;
        }
        if (best < 0 || d < best) {
            best = d;
        }
    }
    return (int)best;
}

static bool timers_fire(void) {
    bool fired = false;
    long now = nsw_now_ms();
    for (int i = 0; i < g_timers.n; i++) {
        Timer *t = g_timers.items[i];
        if (t->next_fire > now) {
            continue;
        }
        fired = true;
        if (t->repeats) {
            t->next_fire = now + nsw_max(1, t->delay);
        } else {
            timer_stop(t);
            i--;
        }
        ActionEvent e = {
            .source = t,
            .action_command = t->cmd,
            .when = now,
        };
        t->fn(&e, t->data);
    }
    return fired;
}

/* ---------------- focus ---------------- */
bool nsw_can_focus(JComponent *component) {
    if (!component->focusable || !component->enabled) {
        return false;
    }
    for (JComponent *p = component; p; p = p->parent) {
        if (!p->visible) {
            return false;
        }
    }
    return true;
}

static void collect_focusables(JComponent *component, NswList *out) {
    if (!component->visible) {
        return;
    }
    if (component->focusable && component->enabled && !nsw_is_window(component)) {
        nsw_list_add(out, component);
    }
    for (int i = 0; i < component->nchildren; i++) {
        collect_focusables(component->children[i], out);
    }
}

JComponent *nsw_first_focusable(JComponent *root) {
    NswList list = {0};
    collect_focusables(root, &list);
    JComponent *component;
    if (list.n) {
        component = list.items[0];
    } else {
        component = NULL;
    }
    nsw_list_clear(&list);
    return component;
}

static void fire_focus(JComponent *c, JComponent *opposite, bool gained) {
    if (!c) {
        return;
    }
    if (c->cls->focus_changed) {
        c->cls->focus_changed(c, gained);
    }
    FocusEvent e = {
        .source = c,
        .opposite = opposite,
    };
    for (int i = 0; i < c->focus_l.n; i++) {
        NswRec *record = NSW_REC(&c->focus_l, i);
        if (gained && record->u.focus.focus_gained) {
            record->u.focus.focus_gained(&e, record->u.focus.user_data);
        }
        if (!gained && record->u.focus.focus_lost) {
            record->u.focus.focus_lost(&e, record->u.focus.user_data);
        }
    }
}

static bool set_focus_impl(NswWindow *window, JComponent *component, bool verify) {
    if (component && !nsw_can_focus(component)) {
        return false;
    }
    JComponent *old = window->focus_owner;
    if (old == component) {
        return true;
    }
    /* InputVerifier: the focus stays where it is while the input is not valid */
    if (verify && old && old->magic == NSW_MAGIC && nsw_can_focus(old) &&
        !nsw_verify_focus_change(old, component)) {
        if (!nsw_test_mode) {
            beep();
        }
        return false;
    }
    if (window->focus_owner != old) {
        return true; /* the verifier moved the focus itself */
    }
    window->focus_owner = component;
    fire_focus(old, component, false);
    if (component && component->magic == NSW_MAGIC && window->focus_owner == component) {
        fire_focus(component, old, true);
    }
    if (component && component->magic == NSW_MAGIC && window->focus_owner == component) {
        jcomponent_scroll_rect_to_visible(
            component,
            rectangle_make(0, 0, component->bounds.width, component->bounds.height));
    }
    return true;
}
bool nsw_set_focus(NswWindow *window, JComponent *component) {
    return set_focus_impl(window, component, true);
}

void nsw_focus_traverse(NswWindow *window, JComponent *from, int dir) {
    NswList list = {0};
    collect_focusables(&window->base, &list);
    if (list.n > 0) {
        int i;
        if (from) {
            i = nsw_list_index(&list, from);
        } else {
            i = -1;
        }
        int next;
        if (i < 0) {
            if (dir > 0) {
                next = 0;
            } else {
                next = list.n - 1;
            }
        } else {
            next = ((i + dir) % list.n + list.n) % list.n;
        }
        nsw_set_focus(window, list.items[next]);
    }
    nsw_list_clear(&list);
}

/* ---------------- tooltips ---------------- */
static int g_tip_delay = 750;
static bool g_tip_enabled = true;
static char *g_tip_text = NULL;
static int g_tip_x;
static int g_tip_y;
static long g_hover_since = 0;
static int g_hover_x;
static int g_hover_y;

void tooltipmanager_set_initial_delay(int ms) {
    g_tip_delay = ms;
}
void tooltipmanager_set_enabled(bool e) {
    g_tip_enabled = e;
}

void nsw_show_tooltip(const char *text, int ax, int ay) {
    free(g_tip_text);
    if (text && *text) {
        g_tip_text = nsw_strdup(text);
    } else {
        g_tip_text = NULL;
    }
    g_tip_x = ax;
    g_tip_y = ay;
}
static void hide_tooltip(void) {
    free(g_tip_text);
    g_tip_text = NULL;
}

static void paint_tooltip(void) {
    if (!g_tip_text) {
        return;
    }
    int w = nsw_string_width(g_tip_text) + 2;
    int x = g_tip_x;
    int y = g_tip_y;
    if (x + w > COLS) {
        x = COLS - w;
    }
    if (x < 0) {
        x = 0;
    }
    if (y >= LINES) {
        y = LINES - 1;
    }
    if (y < 0) {
        y = 0;
    }
    Graphics g;
    graphics_init_screen(&g);
    g.fg = nsw_laf->tooltip_fg;
    g.bg = nsw_laf->tooltip_bg;
    if (nsw_laf->tooltip_bg == Color_DEFAULT) {
        g.style = Font_REVERSE;
    } else {
        g.style = 0;
    }
    graphics_fill_rect(&g, x, y, w, 1);
    graphics_draw_string(&g, g_tip_text, x + 1, y);
}

static JComponent *tooltip_owner(JComponent *component) {
    for (; component; component = component->parent) {
        if (component->tooltip) {
            return component;
        }
    }
    return NULL;
}

static int tooltip_timeout(void) {
    if (!g_tip_enabled || !g_hover || g_tip_text || !tooltip_owner(g_hover)) {
        return -1;
    }
    long d = g_hover_since + g_tip_delay - nsw_now_ms();
    if (d < 0) {
        return 0;
    } else {
        return (int)d;
    }
}
static void tooltip_check(void) {
    if (tooltip_timeout() == 0) {
        JComponent *component = tooltip_owner(g_hover);
        nsw_show_tooltip(component->tooltip, g_hover_x + 1, g_hover_y + 1);
    }
}

/* ---------------- painting ---------------- */
static void paint_desktop(void) {
    Graphics g;
    graphics_init_screen(&g);
    g.fg = nsw_laf->desktop_fg;
    g.bg = nsw_laf->desktop_bg;
    for (int y = 0; y < LINES; y++) {
        for (int x = 0; x < COLS; x++) {
            graphics_draw_char(&g, nsw_laf->desktop_char, x, y);
        }
    }
}

static void refresh_screen(void) {
    if (g_need_layout) {
        g_need_layout = false;
        for (int i = 0; i < g_nwindows; i++) {
            nsw_window_fit(g_windows[i]);
            nsw_layout_component(&g_windows[i]->base);
        }
        if (g_need_layout) { /* one layout may have invalidated another (scroll) */
            g_need_layout = false;
            for (int i = 0; i < g_nwindows; i++) {
                nsw_layout_component(&g_windows[i]->base);
            }
        }
    }
    /* the focus must always be on a visible component */
    NswWindow *top = nsw_top_window();
    if (top && (!top->focus_owner || !nsw_can_focus(top->focus_owner) ||
                nsw_window_of(top->focus_owner) != top)) {
        set_focus_impl(top, nsw_first_focusable(&top->base), false);
    }

    g_cursor_x = -1;
    g_cursor_y = -1;
    paint_desktop();
    for (int i = 0; i < g_nwindows; i++) {
        Graphics g;
        graphics_init_screen(&g);
        if (i == g_nwindows - 1) {
            g_cursor_x = -1;
            g_cursor_y = -1; /* only the active window shows the cursor */
        }
        nsw_paint_component(&g_windows[i]->base, &g);
        if (g_windows[i]->shadow) {
            nsw_draw_shadow(g_windows[i]->base.bounds);
        }
    }
    paint_tooltip();
    if (g_cursor_x >= 0 && g_cursor_y >= 0 && g_cursor_x < COLS && g_cursor_y < LINES) {
        curs_set(1);
        move(g_cursor_y, g_cursor_x);
    } else {
        curs_set(0);
    }
    refresh();
}

/* ---------------- keyboard ---------------- */
static void make_key_event(KeyEvent *e, bool is_code, wint_t ch, int mods) {
    memset(e, 0, sizeof *e);
    e->modifiers = mods;
    e->key_char = KeyEvent_CHAR_UNDEFINED;
    e->key_code = VK_UNDEFINED;
    if (is_code) {
        switch (ch) {
            case KEY_UP:
                e->key_code = VK_UP;
                break;
            case KEY_DOWN:
                e->key_code = VK_DOWN;
                break;
            case KEY_LEFT:
                e->key_code = VK_LEFT;
                break;
            case KEY_RIGHT:
                e->key_code = VK_RIGHT;
                break;
            case KEY_SR:
                e->key_code = VK_UP;
                e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                break;
            case KEY_SF:
                e->key_code = VK_DOWN;
                e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                break;
            case KEY_SLEFT:
                e->key_code = VK_LEFT;
                e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                break;
            case KEY_SRIGHT:
                e->key_code = VK_RIGHT;
                e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                break;
            case KEY_HOME:
                e->key_code = VK_HOME;
                break;
            case KEY_END:
                e->key_code = VK_END;
                break;
            case KEY_SHOME:
                e->key_code = VK_HOME;
                e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                break;
            case KEY_SEND:
                e->key_code = VK_END;
                e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                break;
            case KEY_PPAGE:
                e->key_code = VK_PAGE_UP;
                break;
            case KEY_NPAGE:
                e->key_code = VK_PAGE_DOWN;
                break;
            case KEY_SPREVIOUS:
                e->key_code = VK_PAGE_UP;
                e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                break;
            case KEY_SNEXT:
                e->key_code = VK_PAGE_DOWN;
                e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                break;
            case KEY_IC:
                e->key_code = VK_INSERT;
                break;
            case KEY_DC:
                e->key_code = VK_DELETE;
                break;
            case KEY_SDC:
                e->key_code = VK_DELETE;
                e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                break;
            case KEY_BACKSPACE:
                e->key_code = VK_BACK_SPACE;
                e->key_char = 8;
                break;
            case KEY_ENTER:
                e->key_code = VK_ENTER;
                e->key_char = '\n';
                break;
            case KEY_BTAB:
                e->key_code = VK_TAB;
                e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                break;
            default:
                if (ch >= (wint_t)KEY_F(1) && ch <= (wint_t)KEY_F(12)) {
                    e->key_code = VK_F1 + (int)(ch - KEY_F(1));
                } else if (ch >= (wint_t)KEY_F(13) && ch <= (wint_t)KEY_F(24)) {
                    e->key_code = VK_F1 + (int)(ch - KEY_F(13));
                    e->modifiers |= InputEvent_SHIFT_DOWN_MASK;
                } else if (ch >= (wint_t)KEY_F(25) && ch <= (wint_t)KEY_F(36)) {
                    e->key_code = VK_F1 + (int)(ch - KEY_F(25));
                    e->modifiers |= InputEvent_CTRL_DOWN_MASK;
                } else {
                    for (size_t i = 0; i < sizeof g_ext / sizeof g_ext[0]; i++) {
                        if (g_ext[i].code && (wint_t)g_ext[i].code == ch) {
                            e->key_code = g_ext[i].vk;
                            e->modifiers |= g_ext[i].mods;
                        }
                    }
                }
        }
        return;
    }
    if (ch == '\r' || ch == '\n') {
        e->key_code = VK_ENTER;
        e->key_char = '\n';
    } else if (ch == '\t') {
        e->key_code = VK_TAB;
        e->key_char = '\t';
    } else if (ch == 127 || ch == 8) {
        e->key_code = VK_BACK_SPACE;
        e->key_char = 8;
    } else if (ch == 27) {
        e->key_code = VK_ESCAPE;
        e->key_char = 27;
    } else if (ch == 0) {
        e->key_code = VK_SPACE;
        e->modifiers |= InputEvent_CTRL_DOWN_MASK;
    } else if (ch < 32) {
        e->key_code = 'A' + (int)ch - 1;
        e->key_char = (wchar_t)ch;
        e->modifiers |= InputEvent_CTRL_DOWN_MASK;
    } else {
        e->key_char = (wchar_t)ch;
        if (ch == ' ') {
            e->key_code = VK_SPACE;
        } else if (ch < 128 && iswalnum(ch)) {
            e->key_code = (int)towupper(ch);
        }
    }
}

static bool mnemonic_search(JComponent *component, wchar_t ch) {
    if (!component->visible || !component->enabled) {
        return false;
    }
    if (component->mnemonic && towupper(component->mnemonic) == towupper(ch) &&
        component->cls->mnemonic_activate) {
        component->cls->mnemonic_activate(component);
        return true;
    }
    if (component->cls->mnemonic_match && component->cls->mnemonic_match(component, ch)) {
        return true;
    }
    for (int i = 0; i < component->nchildren; i++) {
        if (mnemonic_search(component->children[i], ch)) {
            return true;
        }
    }
    return false;
}

static void fire_key_listeners(JComponent *component, KeyEvent *e) {
    for (int i = 0; i < component->key_l.n && !e->consumed; i++) {
        KeyListener *kl = &NSW_REC(&component->key_l, i)->u.key;
        if (kl->key_pressed) {
            kl->key_pressed(e, kl->user_data);
        }
    }
    bool printable = e->key_char != KeyEvent_CHAR_UNDEFINED && e->key_char >= 32 &&
                     !(e->modifiers & (InputEvent_CTRL_DOWN_MASK | InputEvent_ALT_DOWN_MASK));
    for (int i = 0; i < component->key_l.n && !e->consumed && printable; i++) {
        KeyListener *kl = &NSW_REC(&component->key_l, i)->u.key;
        if (kl->key_typed) {
            kl->key_typed(e, kl->user_data);
        }
    }
    for (int i = 0; i < component->key_l.n && !e->consumed; i++) {
        KeyListener *kl = &NSW_REC(&component->key_l, i)->u.key;
        if (kl->key_released) {
            kl->key_released(e, kl->user_data);
        }
    }
}

static bool window_bindings(JComponent *component, KeyEvent *e) {
    if (!component->visible) {
        return false;
    }
    if (nsw_process_bindings(component, JComponent_WHEN_IN_FOCUSED_WINDOW, e)) {
        return true;
    }
    for (int i = 0; i < component->nchildren; i++) {
        if (window_bindings(component->children[i], e)) {
            return true;
        }
    }
    return false;
}

static void show_context_menu(JComponent *component, int ax, int ay) {
    for (; component; component = component->parent) {
        if (component->popup_menu) {
            Point o = nsw_abs_location(component);
            if (ax < 0) {
                ax = o.x + 1;
                ay = o.y + 1;
            }
            jpopupmenu_show((JPopupMenu *)component->popup_menu, component, ax - o.x, ay - o.y);
            return;
        }
    }
}

static void dispatch_key(KeyEvent *e) {
    NswWindow *window = nsw_top_window();
    if (!window) {
        return;
    }
    hide_tooltip();
    bool ctrl = e->modifiers & InputEvent_CTRL_DOWN_MASK;
    bool shift = e->modifiers & InputEvent_SHIFT_DOWN_MASK;
    if (ctrl && e->key_code == 'Q' && !nsw_is_popup(&window->base)) {
        nsw_window_closing(window);
        return;
    }

    JComponent *target;
    if (window->focus_owner) {
        target = window->focus_owner;
    } else {
        target = &window->base;
    }
    e->source = target;
    /* keys that also work on the Linux text console, handled before the component (a table
     * or a scroll pane would use PgUp/PgDn or Enter themselves):
     * Alt+PgUp/PgDn = previous/next tab, Alt+Enter = context menu (it has no Shift+F10) */
    if (nsw_tabs_switch_key(target, e)) {
        return;
    }
    if (e->key_code == VK_ENTER && (e->modifiers & InputEvent_ALT_DOWN_MASK)) {
        show_context_menu(target, -1, -1);
        return;
    }
    fire_key_listeners(target, e);
    if (!e->consumed) {
        nsw_process_bindings(target, JComponent_WHEN_FOCUSED, e);
    }
    if (!e->consumed && target->enabled && target->cls->process_key) {
        target->cls->process_key(target, e);
    }
    /* ancestors may react (key bindings WHEN_ANCESTOR_OF_FOCUSED_COMPONENT) */
    for (JComponent *component = target->parent; component && !e->consumed;
         component = component->parent) {
        if (component->key_l.n) {
            fire_key_listeners(component, e);
        }
        if (!e->consumed) {
            nsw_process_bindings(component, JComponent_WHEN_ANCESTOR_OF_FOCUSED_COMPONENT, e);
        }
        if (!e->consumed && component->enabled && component->cls->process_key) {
            component->cls->process_key(component, e);
        }
    }
    if (e->consumed || nsw_top_window() != window) {
        return;
    }
    if (window_bindings(&window->base, e)) {
        return;
    }
    if (nsw_menu_accelerator(window, e)) {
        return;
    }
    if (nsw_top_window() != window) {
        return;
    }

    if (ctrl && e->key_code == 'C') {
        nswing_exit(130);
        return;
    }
    if (e->key_code == VK_TAB) {
        if (shift) {
            nsw_focus_traverse(window, window->focus_owner, -1); /* Shift+Tab: previous component */
        } else {
            nsw_focus_traverse(window, window->focus_owner, +1); /* Tab: next component */
        }
        return;
    }
    if ((e->key_code == VK_F1 && (ctrl || !e->modifiers)) && target->tooltip) {
        Point o = nsw_abs_location(target);
        if (g_tip_text) {
            hide_tooltip();
        } else {
            nsw_show_tooltip(target->tooltip, o.x, o.y + target->bounds.height);
        }
        return;
    }
    /* the context menu without a mouse: Shift+F10 / Ctrl+F10 as in Swing, and Alt+Enter,
     * which also exists on the Linux text console (it has no Shift/Ctrl+F10) */
    if ((e->key_code == VK_F10 && shift) || (e->key_code == VK_F10 && ctrl)) {
        show_context_menu(target, -1, -1);
        return;
    }
    if (e->key_code == VK_F10 && !e->modifiers && window->menu_bar &&
        window->menu_bar->nchildren > 0) {
        nsw_menu_open(window->menu_bar->children[0], true);
        return;
    }
    if (e->modifiers & InputEvent_ALT_DOWN_MASK && e->key_char != KeyEvent_CHAR_UNDEFINED) {
        if (!mnemonic_search(&window->base, e->key_char) && nsw_is_popup(&window->base) &&
            window->popup_parent) {
            /* Alt+letter inside a menu: try the window below */
        }
        return;
    }
    if (nsw_is_popup(&window->base) && e->modifiers == 0 &&
        e->key_char != KeyEvent_CHAR_UNDEFINED && e->key_char > 32) {
        if (mnemonic_search(&window->base, e->key_char)) {
            return; /* inside menus the bare letter is enough */
        }
    }
    if (e->key_code == VK_ESCAPE) {
        if (nsw_is_popup(&window->base)) {
            jframe_set_visible(window, false); /* closes only the current menu */
            return;
        }
        if (window->kind == NSW_WIN_DIALOG) {
            nsw_window_closing(window);
            return;
        }
    }
    if (e->key_code == VK_ENTER && window->default_button) {
        AbstractButton *button = window->default_button;
        if (nsw_can_focus((JComponent *)button)) {
            abstractbutton_do_click(button);
        }
        return;
    }
    if (nsw_laf->arrow_focus_traversal && e->modifiers == 0) {
        bool popup = nsw_is_popup(&window->base);
        if (e->key_code == VK_DOWN || (!popup && e->key_code == VK_RIGHT)) {
            nsw_focus_traverse(window, window->focus_owner, +1);
        } else if (e->key_code == VK_UP || (!popup && e->key_code == VK_LEFT)) {
            nsw_focus_traverse(window, window->focus_owner, -1);
        }
    }
}

/* ---------------- mouse ---------------- */
static void dispatch_mouse_to(JComponent *component, MouseEvent *e) {
    if (!component || component->magic != NSW_MAGIC || !component->enabled) {
        return;
    }
    Point o = nsw_abs_location(component);
    e->source = component;
    e->x = e->x_on_screen - o.x;
    e->y = e->y_on_screen - o.y;
    if (e->id == MouseEvent_MOUSE_DRAGGED || e->id == MouseEvent_MOUSE_MOVED) {
        for (int i = 0; i < component->motion_l.n && !e->consumed; i++) {
            MouseMotionListener *ml = &NSW_REC(&component->motion_l, i)->u.motion;
            if (e->id == MouseEvent_MOUSE_DRAGGED && ml->mouse_dragged) {
                ml->mouse_dragged(e, ml->user_data);
            }
            if (e->id == MouseEvent_MOUSE_MOVED && ml->mouse_moved) {
                ml->mouse_moved(e, ml->user_data);
            }
        }
    } else {
        for (int i = 0; i < component->mouse_l.n && !e->consumed; i++) {
            MouseListener *ml = &NSW_REC(&component->mouse_l, i)->u.mouse;
            if (e->id == MouseEvent_MOUSE_PRESSED && ml->mouse_pressed) {
                ml->mouse_pressed(e, ml->user_data);
            }
            if (e->id == MouseEvent_MOUSE_RELEASED && ml->mouse_released) {
                ml->mouse_released(e, ml->user_data);
            }
            if (e->id == MouseEvent_MOUSE_CLICKED && ml->mouse_clicked) {
                ml->mouse_clicked(e, ml->user_data);
            }
            if (e->id == MouseEvent_MOUSE_ENTERED && ml->mouse_entered) {
                ml->mouse_entered(e, ml->user_data);
            }
            if (e->id == MouseEvent_MOUSE_EXITED && ml->mouse_exited) {
                ml->mouse_exited(e, ml->user_data);
            }
        }
    }
    if (component->magic != NSW_MAGIC) {
        return;
    }
    if (!e->consumed && component->cls->process_mouse) {
        component->cls->process_mouse(component, e);
    }
    if (component->magic != NSW_MAGIC) {
        return;
    }
    if (!e->consumed && nsw_is_window(component)) {
        nsw_window_handle_mouse_decoration((NswWindow *)component, e);
    }
}

static void dispatch_wheel(JComponent *c, MouseEvent *e) {
    for (; c && !e->consumed; c = c->parent) {
        if (!c->enabled) {
            continue;
        }
        Point o = nsw_abs_location(c);
        e->source = c;
        e->x = e->x_on_screen - o.x;
        e->y = e->y_on_screen - o.y;
        for (int i = 0; i < c->wheel_l.n && !e->consumed; i++) {
            NswRec *r = NSW_REC(&c->wheel_l, i);
            ((MouseWheelListener)r->fn)(e, r->data);
            e->consumed = true;
        }
        if (!e->consumed && c->cls->process_mouse) {
            c->cls->process_mouse(c, e);
        }
    }
}

static bool listens_mouse(JComponent *component) {
    return component->mouse_l.n || component->motion_l.n || component->cls->process_mouse ||
           nsw_is_window(component);
}

static NswWindow *window_at_point(int x, int y) {
    for (int i = g_nwindows - 1; i >= 0; i--) {
        Rectangle b = g_windows[i]->base.bounds;
        if (x >= b.x && y >= b.y && x < b.x + b.width && y < b.y + b.height) {
            return g_windows[i];
        }
    }
    return NULL;
}

static void update_hover(JComponent *hit, MouseEvent *base) {
    if (hit != g_hover) {
        hide_tooltip();
        JComponent *old = g_hover;
        g_hover = hit;
        if (old && old->magic == NSW_MAGIC) {
            MouseEvent x = *base;
            x.id = MouseEvent_MOUSE_EXITED;
            x.consumed = false;
            dispatch_mouse_to(old, &x);
        }
        if (hit) {
            MouseEvent x = *base;
            x.id = MouseEvent_MOUSE_ENTERED;
            x.consumed = false;
            dispatch_mouse_to(hit, &x);
        }
    }
    g_hover_since = nsw_now_ms();
    g_hover_x = base->x_on_screen;
    g_hover_y = base->y_on_screen;
}

static void handle_mouse_event(MEVENT me);
static void handle_mouse(void) {
    MEVENT me;
    if (getmouse(&me) != OK) {
        return;
    }
    handle_mouse_event(me);
}

static void handle_mouse_event(MEVENT me) {
    NswWindow *top = nsw_top_window();
    if (!top) {
        return;
    }
    MouseEvent e = {0};
    e.x_on_screen = me.x;
    e.y_on_screen = me.y;
    if (me.bstate & BUTTON_SHIFT) {
        e.modifiers |= InputEvent_SHIFT_DOWN_MASK;
    }
    if (me.bstate & BUTTON_CTRL) {
        e.modifiers |= InputEvent_CTRL_DOWN_MASK;
    }
    if (me.bstate & BUTTON_ALT) {
        e.modifiers |= InputEvent_ALT_DOWN_MASK;
    }

    bool any_press =
        me.bstate & (BUTTON1_PRESSED | BUTTON2_PRESSED | BUTTON3_PRESSED | BUTTON4_PRESSED |
                     BUTTON1_CLICKED | BUTTON2_CLICKED | BUTTON3_CLICKED | BUTTON1_DOUBLE_CLICKED
#ifdef BUTTON5_PRESSED
                     | BUTTON5_PRESSED
#endif
                    );
    /* outside the active popup: popups are closed */
    NswWindow *w = window_at_point(me.x, me.y);
    if (any_press && nsw_is_popup(&top->base) && (!w || !nsw_is_popup(&w->base))) {
        nsw_close_all_popups();
        return;
    }
    if (any_press && w && w != top && !nsw_is_popup(&top->base)) {
        if (top->modal || top->kind == NSW_WIN_DIALOG) {
            if (top->modal) {
                beep();
                return;
            }
        } else if (!nsw_is_popup(&w->base)) {
            nsw_window_stack_push(w);
            top = w;
        }
    }
    if (!w) {
        w = top;
    }
    if (w != top && !nsw_is_popup(&w->base)) {
        return; /* mouse over inactive windows */
    }

    JComponent *hit = nsw_deepest_at(&w->base, me.x, me.y);
    JComponent *focus_hit = hit;
    while (hit && !listens_mouse(hit)) {
        hit = hit->parent;
    }

    if (me.bstate & BUTTON4_PRESSED) {
        hide_tooltip();
        e.id = MouseEvent_MOUSE_WHEEL;
        e.wheel_rotation = -1;
        dispatch_wheel(focus_hit, &e);
        return;
    }
#ifdef BUTTON5_PRESSED
    if (me.bstate & BUTTON5_PRESSED) {
        hide_tooltip();
        e.id = MouseEvent_MOUSE_WHEEL;
        e.wheel_rotation = 1;
        dispatch_wheel(focus_hit, &e);
        return;
    }
#endif
    int button = 0;
    bool pressed = false;
    bool released = false;
    if (me.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
        button = 1;
        pressed = true;
    } else if (me.bstate & (BUTTON2_PRESSED | BUTTON2_CLICKED)) {
        button = 2;
        pressed = true;
    } else if (me.bstate & (BUTTON3_PRESSED | BUTTON3_CLICKED)) {
        button = 3;
        pressed = true;
    }
    if (me.bstate & (BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
        button = 1;
        released = true;
    } else if (me.bstate & (BUTTON2_RELEASED | BUTTON2_CLICKED)) {
        button = 2;
        released = true;
    } else if (me.bstate & (BUTTON3_RELEASED | BUTTON3_CLICKED)) {
        button = 3;
        released = true;
    }
    e.button = button;

    if (!pressed && !released && (me.bstate & REPORT_MOUSE_POSITION)) {
        if (g_mouse_pressed) {
            e.id = MouseEvent_MOUSE_DRAGGED;
            e.button = 1;
            if (nsw_mouse_capture != NULL) {
                dispatch_mouse_to(nsw_mouse_capture, &e);
            } else {
                dispatch_mouse_to(g_mouse_pressed, &e);
            }
        } else {
            update_hover(focus_hit, &e);
            e.id = MouseEvent_MOUSE_MOVED;
            dispatch_mouse_to(hit, &e);
        }
        return;
    }
    hide_tooltip();
    g_hover_since = nsw_now_ms();

    if (pressed) {
        g_mouse_pressed = hit;
        nsw_mouse_capture = NULL;
        if (focus_hit) {
            JComponent *component = focus_hit;
            while (component && !nsw_can_focus(component)) {
                component = component->parent;
            }
            /* an InputVerifier refused to let the focus go: the click is ignored */
            if (component && !nsw_is_window(component) && !nsw_set_focus(w, component)) {
                return;
            }
        }
        e.id = MouseEvent_MOUSE_PRESSED;
        e.click_count = 1;
        dispatch_mouse_to(hit, &e);
        if (button == 3 && !e.consumed && hit && hit->magic == NSW_MAGIC) {
            show_context_menu(focus_hit, me.x, me.y);
        }
    }
    if (released) {
        JComponent *src;
        if (nsw_mouse_capture) {
            src = nsw_mouse_capture;
        } else if (g_mouse_pressed) {
            src = g_mouse_pressed;
        } else {
            src = hit;
        }
        g_mouse_pressed = NULL;
        nsw_mouse_capture = NULL;
        MouseEvent r = e;
        r.consumed = false;
        r.id = MouseEvent_MOUSE_RELEASED;
        dispatch_mouse_to(src, &r);
        if (src && src == hit) {
            long now = nsw_now_ms();
            if (g_last_click == hit && now - g_last_click_time < 400) {
                g_click_count++;
            } else {
                g_click_count = 1;
            }
            g_last_click = hit;
            g_last_click_time = now;
            MouseEvent k = e;
            k.consumed = false;
            k.id = MouseEvent_MOUSE_CLICKED;
            k.click_count = g_click_count;
            if (g_last_click == hit && hit->magic == NSW_MAGIC) {
                dispatch_mouse_to(hit, &k);
            }
        }
    }
}

/* CSI/SS3 sequences unknown to terminfo (e.g. inside tmux/screen):
 * ESC [ 1 ~ / ESC [ 4 ~ / ESC [ 1 ; 5 C ... They are translated into keys instead of
 * being inserted as text. */
static void process_one(int r, wint_t ch);
static void deliver_paste(const wchar_t *s, int n);

/* ESC [ 200 ~ ... text ... ESC [ 201 ~ : text pasted by the terminal */
/* a paste longer than this is cut (the rest is read and discarded): an endless paste must
 * not make the buffer grow until "cap * 2" overflows */
#define MAX_PASTE_CHARS (1 << 20)

static void read_bracketed_paste(void) {
    int cap = 256;
    int n = 0;
    wchar_t *buf = malloc(sizeof(wchar_t) * (size_t)cap);
    if (!buf) {
        nsw_fatal("out of memory");
    }
    static const wchar_t end_seq[] = L"\033[201~";
    bool truncated = false;
    timeout(200);
    for (;;) {
        wint_t c;
        int r = get_wch(&c);
        if (r == ERR) {
            break;
        }
        if (r == KEY_CODE_YES) {
            continue;
        }
        if (n >= MAX_PASTE_CHARS) {
            /* too long: keep only the last 6 characters, to find the end sequence */
            wmemmove(buf, buf + n - 5, 5);
            n = 5;
            truncated = true;
        }
        if (n + 1 >= cap) {
            cap *= 2;
            buf = nsw_realloc(buf, sizeof(wchar_t) * (size_t)cap);
        }
        buf[n] = (wchar_t)c;
        n++;
        if (n >= 6 && wmemcmp(buf + n - 6, end_seq, 6) == 0) {
            n -= 6;
            break;
        }
    }
    nodelay(stdscr, TRUE);
    if (truncated) {
        n = 0; /* a cut paste would be wrong text: nothing is pasted */
        beep();
    }
    deliver_paste(buf, n);
    free(buf);
}

/* the first two numbers of "12;5~": without sscanf, whose %d is undefined behaviour when the
 * terminal sends a number that does not fit in an int. Numbers stop growing at 99999. */
static void csi_parameters(const char *text, int *first, int *second) {
    int values[2] = {0, 1};
    int index = 0;
    bool has_digits = false;
    int value = 0;
    for (const char *p = text; *p != '\0' && index < 2; p++) {
        if (*p >= '0' && *p <= '9') {
            if (value < 99999) {
                value = value * 10 + (*p - '0');
            }
            has_digits = true;
        } else {
            if (has_digits) {
                values[index] = value;
            }
            index++;
            value = 0;
            has_digits = false;
            if (*p != ';') {
                break;
            }
        }
    }
    if (index < 2 && has_digits) {
        values[index] = value;
    }
    *first = values[0];
    *second = values[1];
}

static bool parse_csi(char intro) {
    char buf[16];
    int n = 0;
    wint_t c;
    int r;
    timeout(30);
    for (;;) {
        r = get_wch(&c);
        if (r != OK) {
            nodelay(stdscr, TRUE);
            if (n == 0) {
                return false;
            }
            break;
        }
        if (n < (int)sizeof buf - 1) {
            buf[n] = (char)c;
            n++;
        }
        if (c >= 0x40 && c <= 0x7E) {
            break;
        }
        if (!((c >= '0' && c <= '9') || c == ';')) {
            break;
        }
    }
    nodelay(stdscr, TRUE);
    buf[n] = 0;
    if (n == 0) {
        return false;
    }
    char fin = buf[n - 1];
    int p1 = 0;
    int p2 = 1;
    csi_parameters(buf, &p1, &p2);
    int mods = 0;
    if (p2 > 1) {
        int m = p2 - 1;
        if (m & 1) {
            mods |= InputEvent_SHIFT_DOWN_MASK;
        }
        if (m & 2) {
            mods |= InputEvent_ALT_DOWN_MASK;
        }
        if (m & 4) {
            mods |= InputEvent_CTRL_DOWN_MASK;
        }
    }
    int vk = 0;
    switch (fin) {
        case 'A':
            vk = VK_UP;
            break;
        case 'B':
            vk = VK_DOWN;
            break;
        case 'C':
            vk = VK_RIGHT;
            break;
        case 'D':
            vk = VK_LEFT;
            break;
        case 'H':
            vk = VK_HOME;
            break;
        case 'F':
            vk = VK_END;
            break;
        case 'Z':
            vk = VK_TAB;
            mods |= InputEvent_SHIFT_DOWN_MASK;
            break;
        case 'P':
            vk = VK_F1;
            break;
        case 'Q':
            vk = VK_F2;
            break;
        case 'R':
            vk = VK_F3;
            break;
        case 'S':
            vk = VK_F4;
            break;
        case '~':
            if (p1 == 200) {
                read_bracketed_paste();
                return true;
            }
            switch (p1) {
                case 1:
                case 7:
                    vk = VK_HOME;
                    break;
                case 4:
                case 8:
                    vk = VK_END;
                    break;
                case 2:
                    vk = VK_INSERT;
                    break;
                case 3:
                    vk = VK_DELETE;
                    break;
                case 5:
                    vk = VK_PAGE_UP;
                    break;
                case 6:
                    vk = VK_PAGE_DOWN;
                    break;
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                    vk = VK_F1 + (p1 - 11); /* 11 = F1 ... 15 = F5 */
                    break;
                case 17:
                case 18:
                case 19:
                case 20:
                case 21:
                    vk = VK_F6 + p1 - 17;
                    break;
                case 23:
                case 24:
                    vk = VK_F11 + p1 - 23;
                    break;
                default:
                    break;
            }
            break;
        default:
            break;
    }
    (void)intro;
    if (!vk) {
        return true; /* unknown sequence: discarded */
    }
    KeyEvent e;
    memset(&e, 0, sizeof e);
    e.key_code = vk;
    e.key_char = KeyEvent_CHAR_UNDEFINED;
    if (vk == VK_TAB) {
        e.key_char = '\t';
    }
    e.modifiers = mods;
    dispatch_key(&e);
    return true;
}

/* ---------------- loop ---------------- */
static void process_one(int r, wint_t ch) {
    if (r == KEY_CODE_YES && ch == KEY_RESIZE) {
        nsw_invalidate();
        return;
    }
    if (r == KEY_CODE_YES && ch == KEY_MOUSE) {
        handle_mouse();
        return;
    }
    int mods = 0;
    bool is_code = (r == KEY_CODE_YES);
    if (!is_code && ch == 27) { /* ESC or Alt+key */
        timeout(30);
        wint_t ch2;
        int r2 = get_wch(&ch2);
        nodelay(stdscr, TRUE);
        if (r2 == OK && (ch2 == '[' || ch2 == 'O') && parse_csi((char)ch2)) {
            return;
        }
        if (r2 != ERR && !(r2 == OK && ch2 == 27)) {
            mods |= InputEvent_ALT_DOWN_MASK;
            ch = ch2;
            is_code = (r2 == KEY_CODE_YES);
            if (is_code && ch == KEY_MOUSE) {
                handle_mouse();
                return;
            }
        }
    }
    KeyEvent e;
    make_key_event(&e, is_code, ch, mods);
    dispatch_key(&e);
}

/* how many event loops are running: 1 = the main loop, more = modal dialogs inside it */
static int g_loop_depth = 0;

static void step(void) {
    run_later();
    if (g_exit_requested || g_nwindows == 0) {
        return;
    }
    refresh_screen();
    int to = timers_timeout();
    int tt = tooltip_timeout();
    if (tt >= 0 && (to < 0 || tt < to)) {
        to = tt;
    }
    if (later_pending()) {
        to = 0;
    }
    struct pollfd fds[2] = {{.fd = 0, .events = POLLIN}, {.fd = g_wake_pipe[0], .events = POLLIN}};
    int nf;
    if (g_wake_pipe[0] >= 0) {
        nf = 2;
    } else {
        nf = 1;
    }
    int pr = poll(fds, (nfds_t)nf, to);
    if (pr > 0 && nf == 2 && (fds[1].revents & POLLIN)) {
        char buf[64];
        while (read(g_wake_pipe[0], buf, sizeof buf) > 0) {
        }
    }
    /* process all pending input (includes KEY_RESIZE after SIGWINCH) */
    nodelay(stdscr, TRUE);
    int guard = 0;
    for (;;) {
        wint_t ch;
        int r = get_wch(&ch);
        if (r == ERR) {
            break;
        }
        process_one(r, ch);
        guard++;
        if (g_exit_requested || guard > 256) {
            break;
        }
    }
    tooltip_check();
    timers_fire();
    if (g_loop_depth <= 1) {
        /* the event is over and no modal dialog is open inside a listener: components
         * destroyed during it can really be freed now */
        nsw_free_destroyed_components();
    }
}

bool nsw_edt_running(void) {
    return g_loop_depth > 0;
}
void nsw_run_pending_later(void) {
    run_later();
}

static void run_test_modal(NswWindow *w);

void nsw_run_modal(NswWindow *window) {
    nswing_init();
    g_loop_depth++;
    if (nsw_test_mode) {
        run_test_modal(window); /* no terminal: the test answers the dialog */
    } else {
        while (!g_exit_requested && window->showing) {
            step();
        }
    }
    g_loop_depth--;
}

int nswing_main_loop(void) {
    nswing_init();
    g_loop_depth++;
    run_later();
    while (!g_exit_requested && g_nwindows > 0) {
        step();
    }
    run_later();
    g_loop_depth--;
    nswing_shutdown();
    return g_exit_code;
}

/* ---------------- pasted text ---------------- */
static void deliver_paste(const wchar_t *s, int n) {
    NswWindow *window = nsw_top_window();
    if (!window || n <= 0) {
        return;
    }
    hide_tooltip();
    /* \r\n and \r are line breaks */
    wchar_t *t = malloc(sizeof(wchar_t) * (size_t)(n + 1));
    if (!t) {
        nsw_fatal("out of memory");
    }
    int k = 0;
    for (int i = 0; i < n; i++) {
        if (s[i] == L'\r') {
            t[k] = L'\n';
            k++;
            if (i + 1 < n && s[i + 1] == L'\n') {
                i++;
            }
        } else {
            t[k] = s[i];
            k++;
        }
    }
    JComponent *target = window->focus_owner;
    if (target && nsw_is_text_component(target)) {
        char *u = nsw_wcs_to_utf8(t, k);
        if (jtextcomponent_is_editable(target)) {
            jtextcomponent_replace_selection(target, u);
        }
        free(u);
    } else if (target) {
        /* not a text component: the printable characters are typed (never Enter) */
        for (int i = 0; i < k && nsw_top_window() == window; i++) {
            if (t[i] < 32) {
                continue;
            }
            KeyEvent e;
            make_key_event(&e, false, (wint_t)t[i], 0);
            dispatch_key(&e);
        }
    }
    free(t);
}

/* ======================= headless test mode (nswing_test.h) ======================= */
#include "../include/nswing_test.h"
bool nsw_test_mode = false;
static SCREEN *g_test_screen;
static FILE *g_test_out;
static FILE *g_test_in;

static void common_init_after_screen(void);

void nswtest_init(int cols, int rows) {
    if (nsw_initialized) {
        return;
    }
    nsw_test_mode = true;
    g_edt = pthread_self();
    g_edt_set = true;
    setlocale(LC_ALL, "");
    if (!strstr(setlocale(LC_CTYPE, NULL), "UTF-8") && !strstr(setlocale(LC_CTYPE, NULL), "utf8")) {
        setlocale(LC_CTYPE, "C.UTF-8");
    }
    register_exit_cleanup();
    g_test_out = fopen("/dev/null", "w");
    g_test_in = fopen("/dev/null", "r");
    const char *terms[] = {"xterm-256color", "xterm", "vt100", "dumb"};
    for (size_t i = 0; i < sizeof terms / sizeof terms[0] && !g_test_screen; i++) {
        g_test_screen = newterm((char *)terms[i], g_test_out, g_test_in);
    }
    if (!g_test_screen) {
        fprintf(stderr, "nswtest_init: no terminfo entry available\n");
        exit(2);
    }
    set_term(g_test_screen);
    resizeterm(rows, cols);
    nsw_initialized = true;
    common_init_after_screen();
}

/* ---------------- modal dialogs in test mode ---------------- */
static NswTestModalHandler g_modal_handler = NULL;
static void *g_modal_handler_data = NULL;

void nswtest_set_modal_handler(NswTestModalHandler handler, void *user_data) {
    g_modal_handler = handler;
    g_modal_handler_data = user_data;
}

/* A modal dialog was opened in a test: paint it, let the test's handler answer it (with
 * nswtest_press, nswtest_click...), and check that the handler really closed it. */
static void run_test_modal(NswWindow *window) {
    if (g_modal_handler == NULL) {
        nsw_fatal("a modal dialog was opened in test mode: call nswtest_set_modal_handler first");
    }
    nswtest_flush();
    g_modal_handler((JFrame *)window, g_modal_handler_data);
    nswtest_flush();
    if (window->showing && !g_exit_requested) {
        nsw_fatal("the modal handler returned but the dialog is still open");
    }
}

void nswtest_shutdown(void) {
    g_modal_handler = NULL;
    g_modal_handler_data = NULL;
    /* closes every window, then the virtual screen */
    while (g_nwindows > 0) {
        NswWindow *window = g_windows[g_nwindows - 1];
        if (window->disposed) {
            nsw_window_stack_remove(window);
        } else if (nsw_is_popup(&window->base)) {
            /* an open menu: it belongs to its JMenu (or to the application, a JPopupMenu),
             * which destroys it; destroying it here too destroyed it twice */
            jframe_set_visible(window, false);
        } else {
            jframe_dispose(window);
        }
    }
    for (int i = 0; i < 4; i++) {
        run_later();
    }
    nsw_free_destroyed_components();
    if (nsw_initialized) {
        endwin();
        nsw_initialized = false;
    }
    if (g_test_screen) {
        delscreen(g_test_screen);
        g_test_screen = NULL;
    }
    if (g_test_out) {
        fclose(g_test_out);
        g_test_out = NULL;
    }
    if (g_test_in) {
        fclose(g_test_in);
        g_test_in = NULL;
    }
}

void nswtest_flush(void) {
    for (int i = 0; i < 8; i++) {
        run_later();
        if (g_nwindows) {
            refresh_screen();
        }
        if (!later_pending()) {
            break;
        }
    }
    if (g_loop_depth == 0) {
        /* not inside a modal handler: like the end of an event in the real loop */
        nsw_free_destroyed_components();
    }
}

void nswtest_run_timers(void) {
    for (int i = 0; i < g_timers.n; i++) {
        ((Timer *)g_timers.items[i])->next_fire = 0;
    }
    timers_fire();
    nswtest_flush();
}

void nswtest_key(int key_code, int modifiers) {
    KeyEvent e;
    memset(&e, 0, sizeof e);
    e.key_code = key_code;
    e.modifiers = modifiers;
    e.key_char = KeyEvent_CHAR_UNDEFINED;
    bool ctrl = modifiers & InputEvent_CTRL_DOWN_MASK;
    bool alt = modifiers & InputEvent_ALT_DOWN_MASK;
    switch (key_code) {
        case VK_ENTER:
            e.key_char = '\n';
            break;
        case VK_TAB:
            e.key_char = '\t';
            break;
        case VK_BACK_SPACE:
            e.key_char = 8;
            break;
        case VK_ESCAPE:
            e.key_char = 27;
            break;
        case VK_SPACE:
            if (!ctrl) {
                e.key_char = ' ';
            }
            break;
        default:
            if ((key_code >= 'A' && key_code <= 'Z') || (key_code >= '0' && key_code <= '9')) {
                if (ctrl && key_code >= 'A') {
                    e.key_char = (wchar_t)(key_code - 'A' + 1);
                } else if (alt || !(modifiers & InputEvent_SHIFT_DOWN_MASK)) {
                    e.key_char = (wchar_t)towlower((wint_t)key_code);
                } else {
                    e.key_char = (wchar_t)key_code;
                }
            }
    }
    dispatch_key(&e);
    nswtest_flush();
}

void nswtest_press(const char *keystroke) {
    KeyStroke ks = keystroke_parse(keystroke);
    nswtest_key(ks.key_code, ks.modifiers);
}

void nswtest_type(const char *utf8) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(utf8, &n);
    for (int i = 0; i < n; i++) {
        KeyEvent e;
        make_key_event(&e, false, (wint_t)w[i], 0);
        dispatch_key(&e);
    }
    free(w);
    nswtest_flush();
}

void nswtest_paste(const char *utf8) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(utf8, &n);
    deliver_paste(w, n);
    free(w);
    nswtest_flush();
}

static void test_mouse(int x, int y, mmask_t state) {
    MEVENT me;
    memset(&me, 0, sizeof me);
    me.x = x;
    me.y = y;
    me.bstate = state;
    handle_mouse_event(me);
}

void nswtest_click(int x, int y, int button, int count) {
    mmask_t press;
    if (button == 3) {
        press = BUTTON3_PRESSED;
    } else if (button == 2) {
        press = BUTTON2_PRESSED;
    } else {
        press = BUTTON1_PRESSED;
    }
    mmask_t release;
    if (button == 3) {
        release = BUTTON3_RELEASED;
    } else if (button == 2) {
        release = BUTTON2_RELEASED;
    } else {
        release = BUTTON1_RELEASED;
    }
    for (int i = 0; i < count; i++) {
        test_mouse(x, y, press);
        nswtest_flush();
        test_mouse(x, y, release);
        nswtest_flush();
    }
    g_last_click = NULL; /* the next nswtest_click starts a new click count */
}

void nswtest_drag(int from_x, int from_y, int to_x, int to_y) {
    test_mouse(from_x, from_y, BUTTON1_PRESSED);
    nswtest_flush();
    test_mouse(to_x, to_y, REPORT_MOUSE_POSITION); /* moved with the button held */
    nswtest_flush();
    test_mouse(to_x, to_y, BUTTON1_RELEASED);
    nswtest_flush();
    g_last_click = NULL;
}

void nswtest_mouse_move(int x, int y) {
    test_mouse(x, y, REPORT_MOUSE_POSITION);
    nswtest_flush();
}

void nswtest_click_component(void *c, int dx, int dy, int count) {
    Point o = nsw_abs_location(nsw_c(c));
    nswtest_click(o.x + dx, o.y + dy, 1, count);
}

void nswtest_wheel(int x, int y, int rotation) {
    mmask_t button = BUTTON4_PRESSED; /* wheel up */
#ifdef BUTTON5_PRESSED
    if (rotation >= 0) {
        button = BUTTON5_PRESSED; /* wheel down */
    }
#endif
    test_mouse(x, y, button);
    nswtest_flush();
}

const char *nswtest_screen_line(int y) {
    static char line[4096];
    line[0] = 0;
    if (y < 0 || y >= LINES) {
        return line;
    }
    size_t k = 0;
    for (int x = 0; x < COLS; x++) {
        cchar_t cc;
        if (mvwin_wch(stdscr, y, x, &cc) == ERR) {
            break;
        }
        wchar_t wc[CCHARW_MAX + 1];
        attr_t a;
        short p;
        if (getcchar(&cc, wc, &a, &p, NULL) == ERR) {
            continue;
        }
        if (wc[0] == 0) {
            continue; /* second cell of a wide character */
        }
        char mb[16];
        int m = (int)wcrtomb(mb, wc[0], &(mbstate_t){0});
        if (m <= 0) {
            mb[0] = '?';
            m = 1;
        }
        if (k + (size_t)m >= sizeof line - 1) {
            break;
        }
        memcpy(line + k, mb, (size_t)m);
        k += (size_t)m;
        if (nsw_wc_width(wc[0]) == 2) {
            x++;
        }
    }
    line[k] = 0;
    /* trailing spaces are removed */
    while (k > 0 && line[k - 1] == ' ') {
        k--;
        line[k] = 0;
    }
    return line;
}

bool nswtest_screen_contains(const char *text) {
    for (int y = 0; y < LINES; y++) {
        if (strstr(nswtest_screen_line(y), text)) {
            return true;
        }
    }
    return false;
}

int nswtest_find_text(const char *text, int *out_x, int *out_y) {
    for (int y = 0; y < LINES; y++) {
        const char *l = nswtest_screen_line(y);
        const char *p = strstr(l, text);
        if (p) {
            if (out_y) {
                *out_y = y;
            }
            if (out_x) {
                char *pre = strndup(l, (size_t)(p - l));
                *out_x = nsw_string_width(pre);
                free(pre);
            }
            return 1;
        }
    }
    return 0;
}

bool nswtest_cell(int x, int y, wchar_t *ch, Color *fg, Color *bg, int *attrs) {
    cchar_t cc;
    if (x < 0 || y < 0 || x >= COLS || y >= LINES || mvwin_wch(stdscr, y, x, &cc) == ERR) {
        return false;
    }
    wchar_t wc[CCHARW_MAX + 1];
    attr_t a;
    short p;
    if (getcchar(&cc, wc, &a, &p, NULL) == ERR) {
        return false;
    }
    if (ch) {
        *ch = wc[0];
    }
    short f = -1;
    short b = -1;
    if (p > 0) {
        pair_content(p, &f, &b);
    }
    if (fg) {
        *fg = f;
    }
    if (bg) {
        *bg = b;
    }
    if (attrs) {
        int st = 0;
        if (a & A_BOLD) {
            st |= Font_BOLD;
        }
        if (a & A_UNDERLINE) {
            st |= Font_UNDERLINE;
        }
        if (a & A_REVERSE) {
            st |= Font_REVERSE;
        }
        if (a & A_DIM) {
            st |= Font_DIM;
        }
        *attrs = st;
    }
    return true;
}

void nswtest_dump(FILE *f) {
    for (int y = 0; y < LINES; y++) {
        fprintf(f, "%3d|%s\n", y, nswtest_screen_line(y));
    }
}

JComponent *nswtest_focus_owner(void) {
    NswWindow *window = nsw_top_window();
    if (window) {
        return window->focus_owner;
    } else {
        return NULL;
    }
}
