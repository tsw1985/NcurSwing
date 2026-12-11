/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* KeyStroke, Action (AbstractAction), InputMap/ActionMap, mouse motion listeners and SwingWorker.
 */
#include "nsw_internal.h"
#include <ctype.h>
#include <stdio.h>
#include <strings.h>
#include <pthread.h>

/* ======================= KeyStroke ======================= */
KeyStroke keystroke_get_key_stroke(int key_code, int modifiers) {
    KeyStroke stroke;
    stroke.key_code = key_code;
    stroke.modifiers = modifiers;
    return stroke;
}

static const struct {
    const char *name;
    int vk;
} g_keynames[] = {
    {"ENTER", VK_ENTER},
    {"ESCAPE", VK_ESCAPE},
    {"ESC", VK_ESCAPE},
    {"TAB", VK_TAB},
    {"SPACE", VK_SPACE},
    {"BACK_SPACE", VK_BACK_SPACE},
    {"BACKSPACE", VK_BACK_SPACE},
    {"DELETE", VK_DELETE},
    {"INSERT", VK_INSERT},
    {"HOME", VK_HOME},
    {"END", VK_END},
    {"PAGE_UP", VK_PAGE_UP},
    {"PAGE_DOWN", VK_PAGE_DOWN},
    {"UP", VK_UP},
    {"DOWN", VK_DOWN},
    {"LEFT", VK_LEFT},
    {"RIGHT", VK_RIGHT},
};

KeyStroke keystroke_parse(const char *s) {
    KeyStroke ks = {0, 0};
    char buf[128];
    snprintf(buf, sizeof buf, "%s", nsw_str_or(s, ""));
    for (char *tok = strtok(buf, " +"); tok; tok = strtok(NULL, " +")) {
        if (!strcasecmp(tok, "ctrl") || !strcasecmp(tok, "control")) {
            ks.modifiers |= InputEvent_CTRL_DOWN_MASK;
        } else if (!strcasecmp(tok, "alt") || !strcasecmp(tok, "meta")) {
            ks.modifiers |= InputEvent_ALT_DOWN_MASK;
        } else if (!strcasecmp(tok, "shift")) {
            ks.modifiers |= InputEvent_SHIFT_DOWN_MASK;
        } else if ((tok[0] == 'F' || tok[0] == 'f') && isdigit((unsigned char)tok[1])) {
            ks.key_code = VK_F1 + atoi(tok + 1) - 1;
        } else if (strlen(tok) == 1) {
            ks.key_code = toupper((unsigned char)tok[0]);
        } else {
            for (size_t i = 0; i < sizeof g_keynames / sizeof g_keynames[0]; i++) {
                if (!strcasecmp(tok, g_keynames[i].name)) {
                    ks.key_code = g_keynames[i].vk;
                }
            }
        }
    }
    return ks;
}

const char *keystroke_to_string(KeyStroke ks) {
    static char buf[4][48];
    static int slot = 0;
    /* 4 buffers used in turn: the result of the last 4 calls stays valid */
    char *b = buf[slot % 4];
    slot = (slot + 1) % 4;
    b[0] = 0;
    if (!ks.key_code) {
        return b;
    }
    if (ks.modifiers & InputEvent_CTRL_DOWN_MASK) {
        strcat(b, "Ctrl+");
    }
    if (ks.modifiers & InputEvent_ALT_DOWN_MASK) {
        strcat(b, "Alt+");
    }
    if (ks.modifiers & InputEvent_SHIFT_DOWN_MASK) {
        strcat(b, "Shift+");
    }
    char k[16] = "";
    if (ks.key_code >= VK_F1 && ks.key_code <= VK_F12) {
        snprintf(k, sizeof k, "F%d", ks.key_code - VK_F1 + 1);
    } else if (ks.key_code >= 33 && ks.key_code < 127 && isalnum(ks.key_code)) {
        snprintf(k, sizeof k, "%c", ks.key_code);
    } else {
        static const struct {
            int vk;
            const char *n;
        } nm[] = {{VK_ENTER, "Enter"},
                  {VK_ESCAPE, "Esc"},
                  {VK_TAB, "Tab"},
                  {VK_SPACE, "Space"},
                  {VK_DELETE, "Del"},
                  {VK_INSERT, "Ins"},
                  {VK_HOME, "Home"},
                  {VK_END, "End"},
                  {VK_PAGE_UP, "PgUp"},
                  {VK_PAGE_DOWN, "PgDn"},
                  {VK_UP, "↑"},
                  {VK_DOWN, "↓"},
                  {VK_LEFT, "←"},
                  {VK_RIGHT, "→"},
                  {VK_BACK_SPACE, "Backspace"}};
        for (size_t i = 0; i < sizeof nm / sizeof nm[0]; i++) {
            if (nm[i].vk == ks.key_code) {
                snprintf(k, sizeof k, "%s", nm[i].n);
            }
        }
    }
    strcat(b, k);
    return b;
}

bool nsw_keystroke_matches(KeyStroke ks, const KeyEvent *e) {
    if (!ks.key_code) {
        return false;
    }
    int mask = InputEvent_CTRL_DOWN_MASK | InputEvent_ALT_DOWN_MASK | InputEvent_SHIFT_DOWN_MASK;
    return ks.key_code == e->key_code && (ks.modifiers & mask) == (e->modifiers & mask);
}

/* ======================= Action ======================= */
Action *action_new(const char *name, ActionListener fn, void *data) {
    Action *action = calloc(1, sizeof *action);
    if (!action) {
        nsw_fatal("out of memory");
    }
    action->name = nsw_strdup(name);
    action->fn = fn;
    action->data = data;
    action->enabled = true;
    return action;
}
void action_set_enabled(Action *action, bool e) {
    action->enabled = e;
    for (int i = 0; i < action->comps.n; i++) {
        jcomponent_set_enabled(action->comps.items[i], e);
    }
}
bool action_is_enabled(Action *action) {
    return action->enabled;
}
void action_set_name(Action *action, const char *n) {
    nsw_set_string(&action->name, nsw_str_or(n, ""));
    for (int i = 0; i < action->comps.n; i++) {
        if (nsw_is_button(action->comps.items[i])) {
            abstractbutton_set_text(action->comps.items[i], action->name);
        }
    }
}
const char *action_get_name(Action *action) {
    return action->name;
}
void action_set_accelerator(Action *action, KeyStroke ks) {
    action->accel = ks;
}
void action_set_mnemonic(Action *action, wchar_t k) {
    action->mnemonic = k;
}
void action_set_short_description(Action *action, const char *t) {
    nsw_set_string(&action->tooltip, t);
}
void action_set_action_command(Action *action, const char *c) {
    nsw_set_string(&action->command, c);
}
void action_perform(Action *action, void *source) {
    if (!action->enabled || !action->fn) {
        return;
    }
    ActionEvent e = {0};
    e.source = source;
    e.action_command = nsw_str_or(action->command, action->name);
    e.when = nsw_now_ms();
    action->fn(&e, action->data);
}
void nsw_action_unlink(Action *action, void *comp) {
    if (action) {
        nsw_list_remove(&action->comps, comp);
    }
}
void action_free(Action *action) {
    if (!action) {
        return;
    }
    /* a button or key binding that still uses it would call freed memory */
    if (action->comps.n > 0 || action->bindings > 0) {
        nsw_fatal("action_free: the Action \"%s\" is still used by %d component(s) and %d key "
                  "binding(s): free it after them",
                  nsw_str_or(action->name, ""),
                  action->comps.n,
                  action->bindings);
    }
    free(action->name);
    free(action->tooltip);
    free(action->command);
    nsw_list_clear(&action->comps);
    free(action);
}

/* ======================= InputMap / ActionMap ======================= */
static KeyBinding *find_binding_key(JComponent *component, const char *key) {
    for (int i = 0; i < component->bindings.n; i++) {
        KeyBinding *binding = component->bindings.items[i];
        if (binding->key && !strcmp(binding->key, key)) {
            return binding;
        }
    }
    return NULL;
}

/* every binding counts as a user of its Action, so action_free can refuse while in use */
static void binding_set_action(KeyBinding *binding, Action *action) {
    if (binding->action != NULL) {
        binding->action->bindings--;
    }
    binding->action = action;
    if (action != NULL) {
        action->bindings++;
    }
}

void jcomponent_input_map_put(void *p, int cond, KeyStroke ks, const char *key) {
    JComponent *component = nsw_c(p);
    KeyBinding *binding = calloc(1, sizeof *binding);
    if (!binding) {
        nsw_fatal("out of memory");
    }
    binding->condition = cond;
    binding->ks = ks;
    binding->key = nsw_strdup(key);
    KeyBinding *existing = find_binding_key(component, key);
    if (existing) {
        binding_set_action(binding, existing->action);
    }
    nsw_list_add(&component->bindings, binding);
}

void jcomponent_action_map_put(void *p, const char *key, Action *action) {
    JComponent *component = nsw_c(p);
    bool found = false;
    for (int i = 0; i < component->bindings.n; i++) {
        KeyBinding *binding = component->bindings.items[i];
        if (binding->key && !strcmp(binding->key, key)) {
            binding_set_action(binding, action);
            found = true;
        }
    }
    if (!found) { /* action without a key yet: stored for a later put */
        KeyBinding *binding = calloc(1, sizeof *binding);
        if (!binding) {
            nsw_fatal("out of memory");
        }
        binding->condition = -1;
        binding->key = nsw_strdup(key);
        binding_set_action(binding, action);
        nsw_list_add(&component->bindings, binding);
    }
}

void jcomponent_bind_key(void *p, int cond, KeyStroke ks, Action *action) {
    char key[48];
    snprintf(key, sizeof key, "__ks_%d_%d_%p", ks.key_code, ks.modifiers, (void *)action);
    jcomponent_input_map_put(p, cond, ks, key);
    jcomponent_action_map_put(p, key, action);
}

bool nsw_process_bindings(JComponent *component, int cond, KeyEvent *e) {
    for (int i = 0; i < component->bindings.n; i++) {
        KeyBinding *binding = component->bindings.items[i];
        if (binding->condition != cond || !binding->action ||
            !nsw_keystroke_matches(binding->ks, e)) {
            continue;
        }
        if (!binding->action->enabled) {
            continue;
        }
        e->consumed = true;
        action_perform(binding->action, component);
        return true;
    }
    return false;
}

void nsw_free_bindings(JComponent *component) {
    for (int i = 0; i < component->bindings.n; i++) {
        KeyBinding *binding = component->bindings.items[i];
        binding_set_action(binding, NULL);
        free(binding->key);
    }
    nsw_list_free_all(&component->bindings);
}

/* ======================= misc ======================= */
int jcomponent_add_mouse_motion_listener(void *p, const MouseMotionListener *l) {
    NswRec r = {0};
    r.u.motion = *l;
    return nsw_rec_add(&nsw_c(p)->motion_l, &r);
}
void jcomponent_remove_mouse_motion_listener(void *p, int id) {
    nsw_rec_remove_id(&nsw_c(p)->motion_l, id);
}

void jcomponent_set_component_popup_menu(void *p, JPopupMenu *popup) {
    nsw_c(p)->popup_menu = (JComponent *)popup;
}

/* ======================= clipboard ======================= */
static wchar_t *g_clip = NULL;
static int g_clip_len = 0;
static char *g_clip_utf8 = NULL; /* the text returned by clipboard_get_contents */

/* frees the clipboard at program exit (so that valgrind shows no leftovers) */
void nsw_clipboard_free(void) {
    free(g_clip);
    g_clip = NULL;
    g_clip_len = 0;
    free(g_clip_utf8);
    g_clip_utf8 = NULL;
}
void nsw_clipboard_set(const wchar_t *s, int n) {
    free(g_clip);
    g_clip = malloc(sizeof(wchar_t) * (size_t)(n + 1));
    if (!g_clip) {
        nsw_fatal("out of memory");
    }
    memcpy(g_clip, s, sizeof(wchar_t) * (size_t)n);
    g_clip[n] = 0;
    g_clip_len = n;
    nsw_osc52_copy(s, n);
}
const wchar_t *nsw_clipboard_get(int *n) {
    *n = g_clip_len;
    return g_clip;
}

/* System clipboard through the terminal: ESC ] 52 ; c ; <base64> BEL */
static int g_osc52 = -1; /* -1 = not decided yet (NSWING_OSC52) */
void clipboard_set_system_enabled(bool b) {
    if (b) {
        g_osc52 = 1;
    } else {
        g_osc52 = 0;
    }
}
bool clipboard_is_system_enabled(void) {
    if (g_osc52 < 0) {
        const char *e = getenv("NSWING_OSC52");
        g_osc52 = !(e && strcmp(e, "0") == 0);
    }
    return g_osc52 == 1;
}
void nsw_osc52_copy(const wchar_t *s, int n) {
    if (!clipboard_is_system_enabled() || !nsw_initialized || nsw_test_mode) {
        return;
    }
    char *u = nsw_wcs_to_utf8(s, n);
    static const char tbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t len = strlen(u);
    size_t k = 0;
    char *b = malloc(4 * ((len + 2) / 3) + 1);
    if (!b) {
        nsw_fatal("out of memory");
    }
    for (size_t i = 0; i < len; i += 3) {
        unsigned v = (unsigned char)u[i] << 16;
        if (i + 1 < len) {
            v |= (unsigned char)u[i + 1] << 8;
        }
        if (i + 2 < len) {
            v |= (unsigned char)u[i + 2];
        }
        b[k] = tbl[(v >> 18) & 63];
        k++;
        b[k] = tbl[(v >> 12) & 63];
        k++;
        if (i + 1 < len) {
            b[k] = tbl[(v >> 6) & 63];
            k++;
        } else {
            b[k] = '=';
            k++;
        }
        if (i + 2 < len) {
            b[k] = tbl[v & 63];
            k++;
        } else {
            b[k] = '=';
            k++;
        }
    }
    b[k] = 0;
    /* tmux forwards it to the outer terminal with "set -g set-clipboard on" */
    printf("\033]52;c;%s\a", b);
    fflush(stdout);
    free(b);
    free(u);
}

void clipboard_set_contents(const char *utf8) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(nsw_str_or(utf8, ""), &n);
    nsw_clipboard_set(w, n);
    free(w);
}
const char *clipboard_get_contents(void) {
    free(g_clip_utf8);
    if (g_clip != NULL) {
        g_clip_utf8 = nsw_wcs_to_utf8(g_clip, g_clip_len);
    } else {
        g_clip_utf8 = nsw_wcs_to_utf8(L"", 0);
    }
    return g_clip_utf8;
}

/* ======================= SwingWorker ======================= */
struct SwingWorker {
    SwingWorkerBackground bg;
    SwingWorkerProcess process;
    SwingWorkerDone done_fn;
    SwingWorkerProgress progress_fn;
    void *data;
    void *result;
    pthread_t thread;
    /* Shared by the two threads: only read or written with "lock" taken. */
    pthread_mutex_t lock;
    bool cancelled; /* cancel() was called (written by the EDT, read by the worker) */
    bool finished;  /* the background work returned (written by the worker) */
    /* Only used by the EDT: no lock needed. */
    bool started;
    bool done;           /* done() has been delivered */
    bool free_requested; /* swingworker_free while "done" was still queued */
    int progress;
};

/* frees the worker and its lock */
static void worker_destroy(SwingWorker *worker) {
    pthread_mutex_destroy(&worker->lock);
    free(worker);
}

typedef struct {
    SwingWorker *w;
    void *chunk;
    int progress;
    int kind;
} WorkerMsg;

static void worker_msg(void *p) {
    WorkerMsg *message = p;
    SwingWorker *worker = message->w;
    if (message->kind == 0 && worker->process) {
        worker->process(worker, message->chunk, worker->data);
    } else if (message->kind == 1 && worker->progress_fn) {
        worker->progress_fn(worker, message->progress, worker->data);
    } else if (message->kind == 2) {
        pthread_join(worker->thread, NULL);
        worker->done = true;
        if (worker->done_fn) {
            worker->done_fn(worker, worker->result, worker->data);
        }
        if (worker->free_requested) {
            free(message);
            worker_destroy(worker);
            return;
        }
    }
    free(message);
}

static void post(SwingWorker *worker, int kind, void *chunk, int progress) {
    WorkerMsg *message = malloc(sizeof *message);
    if (!message) {
        return;
    }
    message->w = worker;
    message->kind = kind;
    message->chunk = chunk;
    message->progress = progress;
    swingutilities_invoke_later(worker_msg, message);
}

static void *worker_main(void *p) {
    SwingWorker *worker = p;
    worker->result = worker->bg(worker, worker->data);
    pthread_mutex_lock(&worker->lock);
    worker->finished = true;
    pthread_mutex_unlock(&worker->lock);
    post(worker, 2, NULL, 0);
    return NULL;
}

SwingWorker *swingworker_new(SwingWorkerBackground bg,
                             SwingWorkerProcess process,
                             SwingWorkerDone done,
                             void *data) {
    SwingWorker *worker = calloc(1, sizeof *worker);
    if (!worker) {
        nsw_fatal("out of memory");
    }
    worker->bg = bg;
    worker->process = process;
    worker->done_fn = done;
    worker->data = data;
    pthread_mutex_init(&worker->lock, NULL);
    return worker;
}
void swingworker_set_progress_listener(SwingWorker *worker, SwingWorkerProgress fn) {
    worker->progress_fn = fn;
}
void swingworker_execute(SwingWorker *worker) {
    if (worker->started) {
        return;
    }
    nswing_init();
    worker->started = true;
    if (pthread_create(&worker->thread, NULL, worker_main, worker) != 0) {
        nsw_fatal("could not create the SwingWorker thread");
    }
}
void swingworker_publish(SwingWorker *worker, void *chunk) {
    post(worker, 0, chunk, 0);
}
void swingworker_set_progress(SwingWorker *worker, int p) {
    if (p < 0) {
        p = 0;
    }
    if (p > 100) {
        p = 100;
    }
    if (p == worker->progress) {
        return;
    }
    worker->progress = p;
    post(worker, 1, NULL, p);
}
void swingworker_cancel(SwingWorker *worker) {
    pthread_mutex_lock(&worker->lock);
    worker->cancelled = true;
    pthread_mutex_unlock(&worker->lock);
}
bool swingworker_is_cancelled(SwingWorker *worker) {
    pthread_mutex_lock(&worker->lock);
    bool cancelled = worker->cancelled;
    pthread_mutex_unlock(&worker->lock);
    return cancelled;
}
/* As in Swing, isDone() is true as soon as the background work has returned; done()
 * then runs on the EDT. (0.3.0 waited for done(), so a program that closed its window
 * while a worker was running waited forever after nswing_main_loop.) */
bool swingworker_is_done(SwingWorker *worker) {
    if (worker->done) {
        return true;
    }
    pthread_mutex_lock(&worker->lock);
    bool finished = worker->finished;
    pthread_mutex_unlock(&worker->lock);
    return finished;
}
void swingworker_free(SwingWorker *worker) {
    if (!worker) {
        return;
    }
    if (!worker->started || worker->done) {
        worker_destroy(worker);
        return;
    }
    if (!swingworker_is_done(worker)) {
        /* still running: it frees itself when its work ends and done() has been delivered
         * (before, it was simply never freed) */
        worker->free_requested = true;
        return;
    }
    if (nsw_edt_running()) {
        worker->free_requested = true;
        return;
    } /* freed right after done() */
    nsw_run_pending_later(); /* the loop has ended: deliver done() now */
    if (worker->done) {
        worker_destroy(worker);
    } else {
        worker->free_requested = true;
    }
}
