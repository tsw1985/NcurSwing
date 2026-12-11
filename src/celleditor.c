/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* CellEditor (TableCellEditor / TreeCellEditor) and the DefaultCellEditor family:
 * text field, combo box, spinners, formatted and validated fields. The editing
 * session itself (keys, focus, commit/cancel) is shared by JTable and JTree. */
#include "nsw_internal.h"
#include <stdio.h>
#include <math.h>
#include <wctype.h>

struct CellEditor {
    CellEditorFns fns;
    void *data;
    int clicks; /* clickCountToStart */
    int refs;
    bool vertical_keys; /* Up/Down belong to the editor (combo, spinner) */
    NswList listeners;  /* CellEditorListener* */
};

CellEditor *celleditor_new_custom(const CellEditorFns *fns, void *data) {
    if (!fns || !fns->get_component || !fns->get_value) {
        nsw_fatal("celleditor_new_custom: get_component and get_value are required");
    }
    CellEditor *editor = calloc(1, sizeof *editor);
    if (!editor) {
        nsw_fatal("out of memory");
    }
    editor->fns = *fns;
    editor->data = data;
    editor->clicks = 2;
    return editor;
}

void celleditor_set_click_count_to_start(CellEditor *editor, int n) {
    if (editor) {
        editor->clicks = nsw_max(1, n);
    }
}

void celleditor_add_cell_editor_listener(CellEditor *editor, const CellEditorListener *l) {
    if (!editor || !l) {
        return;
    }
    CellEditorListener *c = malloc(sizeof *c);
    if (!c) {
        nsw_fatal("out of memory");
    }
    *c = *l;
    nsw_list_add(&editor->listeners, c);
}

void celleditor_free(CellEditor *editor) {
    if (!editor) {
        return;
    }
    if (editor->refs > 0) {
        nsw_fatal("celleditor_free: the editor is still used by %d table/tree column(s)",
                  editor->refs);
    }
    if (editor->fns.free_data) {
        editor->fns.free_data(editor->data);
    }
    nsw_list_free_all(&editor->listeners);
    free(editor);
}
void nsw_celleditor_ref(CellEditor *editor) {
    if (editor) {
        editor->refs++;
    }
}
void nsw_celleditor_unref(CellEditor *editor) {
    if (!editor) {
        return;
    }
    editor->refs--;
    if (editor->refs <= 0) {
        editor->refs = 0;
        celleditor_free(editor);
    }
}
int nsw_celleditor_clicks(CellEditor *editor) {
    if (editor) {
        return editor->clicks;
    } else {
        return 2;
    }
}

/* ======================= editing session ======================= */
JComponent *nsw_celleditor_focus_target(JComponent *comp) {
    if (!comp) {
        return NULL;
    }
    if (comp->focusable && comp->enabled) {
        return comp;
    }
    for (int i = 0; i < comp->nchildren; i++) {
        JComponent *t = nsw_celleditor_focus_target(comp->children[i]);
        if (t) {
            return t;
        }
    }
    return NULL;
}

static void session_key(KeyEvent *e, void *data) {
    NswEditHost *h = data;
    CellEditor *editor = h->editor;
    int k = e->key_code;
    bool mods = e->modifiers & (InputEvent_CTRL_DOWN_MASK | InputEvent_ALT_DOWN_MASK);
    if (k == VK_ESCAPE && !mods) {
        e->consumed = true;
        h->stop(h->owner, false, false);
    } else if (k == VK_ENTER && !mods) {
        e->consumed = true;
        h->stop(h->owner, true, false);
    } else if (k == VK_TAB ||
               (!mods && !(editor && editor->vertical_keys) && (k == VK_UP || k == VK_DOWN))) {
        e->consumed = true;
        int m = e->modifiers;
        if (h->stop(h->owner, true, false) && h->navigate) {
            h->navigate(h->owner, k, m);
        }
    }
}

static void session_focus_lost(FocusEvent *e, void *data) {
    NswEditHost *h = data;
    /* the focus moved inside the editor itself (spinner arrows...) */
    if (e->opposite && e->source && nsw_is_ancestor(e->source, e->opposite)) {
        return;
    }
    h->stop(h->owner, true, true);
}

static void session_popup_chosen(void *data) {
    NswEditHost *h = data;
    h->stop(h->owner, true, false);
}

JComponent *
nsw_celleditor_create(CellEditor *editor, NswEditHost *host, const char *value, int row, int col) {
    host->editor = editor;
    JComponent *comp =
        editor->fns.get_component(editor->data, host->owner, nsw_str_or(value, ""), row, col);
    if (!comp) {
        return NULL;
    }
    nsw_c(comp);
    JComponent *target = nsw_celleditor_focus_target(comp);
    if (!target) {
        target = comp;
    }
    KeyListener key_listener = {
        .key_pressed = session_key,
        .user_data = host,
    };
    jcomponent_add_key_listener(target, &key_listener);

    FocusListener focus_listener = {
        .focus_lost = session_focus_lost,
        .user_data = host,
    };
    jcomponent_add_focus_listener(target, &focus_listener);
    if (strcmp(jcomponent_get_class_name(comp), "JComboBox") == 0) {
        nsw_combo_set_popup_hook((JComboBox *)comp, session_popup_chosen, host);
    }
    return comp;
}

const char *nsw_celleditor_value(CellEditor *editor, JComponent *comp) {
    const char *v = editor->fns.get_value(editor->data, comp);
    if (v) {
        return v;
    } else {
        return "";
    }
}

bool nsw_celleditor_validate(CellEditor *editor, JComponent *comp) {
    if (editor->fns.stop) {
        return editor->fns.stop(editor->data, comp);
    } else {
        return true;
    }
}

void nsw_celleditor_fire(CellEditor *editor, JComponent *source, bool stopped) {
    if (!editor) {
        return;
    }
    ChangeEvent ce = {
        .source = source,
    };
    for (int i = 0; i < editor->listeners.n; i++) {
        CellEditorListener *l = editor->listeners.items[i];
        if (stopped && l->editing_stopped) {
            l->editing_stopped(&ce, l->user_data);
        }
        if (!stopped && l->editing_canceled) {
            l->editing_canceled(&ce, l->user_data);
        }
    }
}

/* editing started by typing a character: the character replaces the value */
void nsw_celleditor_typed(CellEditor *editor, JComponent *comp, wchar_t ch) {
    (void)editor;
    JComponent *t = nsw_celleditor_focus_target(comp);
    if (!t) {
        return;
    }
    if (nsw_is_text_field(t) && jtextcomponent_is_editable(t)) {
        char buf[8] = {0};
        wchar_t w[2] = {ch, 0};
        if (wcstombs(buf, w, sizeof buf) == (size_t)-1) {
            return;
        }
        jtextcomponent_set_text(t, buf);
        jtextcomponent_set_caret_position(t, jtextcomponent_get_length(t));
    } else if (t->cls->process_key) { /* combo box: type-ahead */
        KeyEvent k;
        memset(&k, 0, sizeof k);
        k.source = t;
        k.key_char = ch;
        if (ch < 128 && iswalnum((wint_t)ch)) {
            k.key_code = (int)towupper((wint_t)ch);
        } else {
            k.key_code = VK_UNDEFINED;
        }
        t->cls->process_key(t, &k);
    }
}

/* ======================= DefaultCellEditor family ======================= */
/* ---- text field ---- */
static JComponent *text_comp(void *data, JComponent *owner, const char *v, int r, int c) {
    (void)data;
    (void)owner;
    (void)r;
    (void)c;
    return (JComponent *)jtextfield_new_text(v, 0);
}
static const char *text_value(void *data, JComponent *component) {
    (void)data;
    return jtextcomponent_get_text(component);
}
CellEditor *defaultcelleditor_new_text(void) {
    static const CellEditorFns f = {
        .get_component = text_comp,
        .get_value = text_value,
    };
    return celleditor_new_custom(&f, NULL);
}

/* ---- combo box ---- */
typedef struct {
    char **items;
    int n;
    bool editable;
} ComboData;
static JComponent *combo_comp(void *data, JComponent *owner, const char *v, int r, int c) {
    (void)owner;
    (void)r;
    (void)c;
    ComboData *cd = data;
    JComboBox *combo = jcombobox_new_items((const char **)cd->items, cd->n);
    if (cd->editable) {
        jcombobox_set_editable(combo, true);
    }
    jcombobox_set_selected_item(combo, v);
    return (JComponent *)combo;
}
static const char *combo_value(void *data, JComponent *component) {
    (void)data;
    const char *s = jcombobox_get_selected_item((JComboBox *)component);
    if (s) {
        return s;
    } else {
        return "";
    }
}
static void combo_free(void *data) {
    ComboData *cd = data;
    for (int i = 0; i < cd->n; i++) {
        free(cd->items[i]);
    }
    free(cd->items);
    free(cd);
}
CellEditor *defaultcelleditor_new_combo(const char *items[], int n, bool editable) {
    static const CellEditorFns f = {
        .get_component = combo_comp,
        .get_value = combo_value,
        .free_data = combo_free,
    };
    ComboData *cd = calloc(1, sizeof *cd);
    if (!cd) {
        nsw_fatal("out of memory");
    }
    cd->n = nsw_max(0, n);
    cd->items = calloc((size_t)cd->n + 1, sizeof(char *));
    if (!cd->items) {
        nsw_fatal("out of memory");
    }
    for (int i = 0; i < cd->n; i++) {
        cd->items[i] = nsw_strdup(items[i]);
    }
    cd->editable = editable;
    CellEditor *editor = celleditor_new_custom(&f, cd);
    editor->clicks = 1;
    editor->vertical_keys = true;
    return editor;
}

/* ---- number spinner ---- */
typedef struct {
    double min;
    double max;
    double step;
    int decimals;
    char buf[64];
} SpinData;
static JComponent *spin_comp(void *data, JComponent *owner, const char *v, int r, int c) {
    (void)owner;
    (void)r;
    (void)c;
    SpinData *sd = data;
    double x = strtod(v, NULL);
    if (isnan(x)) {
        x = 0;
    }
    x = fmax(sd->min, fmin(sd->max, x));
    JSpinner *spinner = jspinner_new(spinnernumbermodel_new(x, sd->min, sd->max, sd->step));
    jspinner_set_decimals(spinner, sd->decimals);
    return (JComponent *)spinner;
}
static bool spin_parse(SpinData *sd, const char *t, double *out) {
    char tmp[64];
    snprintf(tmp, sizeof tmp, "%s", nsw_str_or(t, ""));
    for (char *p = tmp; *p; p++) {
        if (*p == ',') {
            *p = '.';
        }
    }
    char *end;
    double v = strtod(tmp, &end);
    while (*end == ' ') {
        end++;
    }
    if (!*tmp || *end || isnan(v) || v < sd->min || v > sd->max) {
        return false;
    }
    *out = v;
    return true;
}
static const char *spin_value(void *data, JComponent *component) {
    SpinData *sd = data;
    double v;
    if (!spin_parse(sd, jspinner_get_text((JSpinner *)component), &v)) {
        v = jspinner_get_value((JSpinner *)component);
    }
    snprintf(sd->buf, sizeof sd->buf, "%.*f", sd->decimals, v);
    return sd->buf;
}
static bool spin_stop(void *data, JComponent *component) {
    double v;
    return spin_parse(data, jspinner_get_text((JSpinner *)component), &v);
}
CellEditor *defaultcelleditor_new_spinner(double min, double max, double step, int decimals) {
    static const CellEditorFns f = {
        .get_component = spin_comp,
        .get_value = spin_value,
        .stop = spin_stop,
        .free_data = free,
    };
    SpinData *sd = calloc(1, sizeof *sd);
    if (!sd) {
        nsw_fatal("out of memory");
    }
    sd->min = min;
    sd->max = max;
    if (step != 0) {
        sd->step = step;
    } else {
        sd->step = 1;
    }
    sd->decimals = nsw_max(0, decimals);
    CellEditor *editor = celleditor_new_custom(&f, sd);
    editor->vertical_keys = true;
    return editor;
}

/* ---- list spinner ---- */
static JComponent *lspin_comp(void *data, JComponent *owner, const char *v, int r, int c) {
    (void)owner;
    (void)r;
    (void)c;
    ComboData *cd = data;
    JSpinner *spinner = jspinner_new(spinnerlistmodel_new((const char **)cd->items, cd->n));
    for (int i = 0; i < cd->n; i++) {
        if (strcmp(cd->items[i], v) == 0) {
            jspinner_set_list_index(spinner, i);
            break;
        }
    }
    return (JComponent *)spinner;
}
static const char *lspin_value(void *data, JComponent *component) {
    ComboData *cd = data;
    int i = jspinner_get_list_index((JSpinner *)component);
    const char *t = jspinner_get_text((JSpinner *)component);
    for (int k = 0; k < cd->n; k++) {
        if (strcmp(cd->items[k], t) == 0) {
            return cd->items[k];
        }
    }
    if (i >= 0 && i < cd->n) {
        return cd->items[i];
    } else {
        return "";
    }
}
CellEditor *defaultcelleditor_new_list_spinner(const char *items[], int n) {
    static const CellEditorFns f = {
        .get_component = lspin_comp,
        .get_value = lspin_value,
        .free_data = combo_free,
    };
    ComboData *cd = calloc(1, sizeof *cd);
    if (!cd) {
        nsw_fatal("out of memory");
    }
    cd->n = nsw_max(0, n);
    cd->items = calloc((size_t)cd->n + 1, sizeof(char *));
    if (!cd->items) {
        nsw_fatal("out of memory");
    }
    for (int i = 0; i < cd->n; i++) {
        cd->items[i] = nsw_strdup(items[i]);
    }
    CellEditor *editor = celleditor_new_custom(&f, cd);
    editor->vertical_keys = true;
    return editor;
}

/* ---- formatted fields ---- */
typedef struct {
    int kind;
    double min;
    double max;
    bool range;
    char *mask;
    TextValidator v;
    void *vdata;
} FmtData;
static void fmt_free(void *data) {
    FmtData *fd = data;
    free(fd->mask);
    free(fd);
}
static JComponent *fmt_comp(void *d, JComponent *owner, const char *v, int r, int c) {
    (void)owner;
    (void)r;
    (void)c;
    FmtData *fd = d;
    JFormattedTextField *f;
    if (fd->mask) {
        f = jformattedtextfield_new_mask(fd->mask);
    } else if (fd->v) {
        f = jformattedtextfield_new_validator(fd->v, fd->vdata, 0);
    } else {
        f = jformattedtextfield_new_number(fd->kind, 0);
        if (fd->range) {
            jformattedtextfield_set_range(f, fd->min, fd->max);
        }
        if (fd->kind == FormattedTextField_DECIMAL) {
            const char *dot = strpbrk(v, ".,");
            int decimals = 2;
            if (dot != NULL) {
                decimals = (int)strlen(dot + 1); /* as many as the value has */
            }
            jformattedtextfield_set_decimals(f, decimals);
        }
    }
    jtextcomponent_set_text(f, v);
    return (JComponent *)f;
}
static const char *fmt_value(void *data, JComponent *component) {
    (void)data;
    return jtextcomponent_get_text(component);
}
static bool fmt_stop(void *d, JComponent *component) {
    (void)d;
    if (!jformattedtextfield_is_edit_valid((JFormattedTextField *)component)) {
        return false;
    }
    jformattedtextfield_commit_edit((JFormattedTextField *)component);
    return true;
}
static CellEditor *fmt_editor(FmtData *fd) {
    static const CellEditorFns f = {
        .get_component = fmt_comp,
        .get_value = fmt_value,
        .stop = fmt_stop,
        .free_data = fmt_free,
    };
    return celleditor_new_custom(&f, fd);
}
static FmtData *new_fd(void) {
    FmtData *fd = calloc(1, sizeof *fd);
    if (!fd) {
        nsw_fatal("out of memory");
    }
    return fd;
}
CellEditor *defaultcelleditor_new_number(int kind, double min, double max) {
    FmtData *fd = new_fd();
    if (kind == FormattedTextField_DECIMAL) {
        fd->kind = FormattedTextField_DECIMAL;
    } else {
        fd->kind = FormattedTextField_INTEGER;
    }
    fd->min = min;
    fd->max = max;
    fd->range = min < max;
    return fmt_editor(fd);
}
CellEditor *defaultcelleditor_new_mask(const char *mask) {
    FmtData *fd = new_fd();
    fd->mask = nsw_strdup(mask);
    return fmt_editor(fd);
}
CellEditor *defaultcelleditor_new_validated(TextValidator v, void *data) {
    FmtData *fd = new_fd();
    fd->v = v;
    fd->vdata = data;
    return fmt_editor(fd);
}
