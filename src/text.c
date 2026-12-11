/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* JTextComponent: JTextField, JPasswordField, JTextArea and JFormattedTextField.
 * Selection, clipboard, undo/redo, UTF-8, line wrapping and formats. */
#include "nsw_internal.h"
#include <wctype.h>
#include <stdio.h>
#include <math.h>
#include <stdint.h>

enum {
    TK_FIELD,
    TK_PASSWORD,
    TK_AREA,
    TK_FORMATTED
};
enum {
    FMT_NONE,
    FMT_INT,
    FMT_DEC,
    FMT_MASK,
    FMT_VALID
};

typedef struct UndoEdit {
    bool insert;
    int pos;
    wchar_t *text;
    int n;
} UndoEdit;
typedef struct {
    int start;
    int end;
} VLine; /* visual line [start, end) */

struct JTextField {
    JComponent base;
    int kind;
    wchar_t *buf;
    int len;
    int cap;
    int caret;
    int mark;
    int scroll_x;
    int scroll_y;
    int columns;
    int rows;
    bool editable;
    bool line_wrap;
    bool word_wrap;
    bool tab_inserts;
    int tab_size;
    wchar_t echo;
    char *cache;
    char *sel_cache;
    char *action_command;
    NswList action_l;
    NswList doc_l;
    NswList caret_l;
    int pref_col;
    NswList undo;
    NswList redo;
    bool in_undo;
    /* visual lines (JTextArea) */
    VLine *vl;
    int nvl;
    int vl_width;
    int vl_version;
    int version;
    /* format */
    int fmt;
    wchar_t *mask;
    int mask_len;
    TextValidator validator;
    void *vdata;
    double minv;
    double maxv;
    double value;
    bool has_range;
    int decimals;
    char *last_valid;
    /* DocumentFilter (0.4.0) */
    DocumentFilter filter;
    bool has_filter;
    bool in_filter;
    int fb_caret;
};

struct FilterBypass {
    JTextField *t;
};

static const ComponentClass jtextfield_class;
static const ComponentClass jpasswordfield_class;
static const ComponentClass jtextarea_class;
static const ComponentClass jformatted_class;
static JTextField *as_tc(void *p) {
    return nsw_cast(p, &jtextfield_class);
}

/* ======================= helpers ======================= */
static void changed(JTextField *field) {
    free(field->cache);
    field->cache = NULL;
    field->version++;
    nsw_invalidate();
}

static int sel_start(JTextField *field) {
    return nsw_min(field->caret, field->mark);
}
static int sel_end(JTextField *field) {
    return nsw_max(field->caret, field->mark);
}
static bool has_sel(JTextField *field) {
    return field->caret != field->mark;
}

static void fire_caret(JTextField *t) {
    CaretEvent e = {
        .source = t,
        .dot = t->caret,
        .mark = t->mark,
    };
    for (int i = 0; i < t->caret_l.n; i++) {
        NswRec *r = NSW_REC(&t->caret_l, i);
        ((CaretListener)r->fn)(&e, r->data);
    }
}

static void set_caret(JTextField *field, int pos, bool extend) {
    pos = nsw_max(0, nsw_min(pos, field->len));
    field->caret = pos;
    if (!extend) {
        field->mark = pos;
    }
    fire_caret(field);
    nsw_invalidate();
}

static void fire_doc(JTextField *t, bool insert, int off, int len) {
    DocumentEvent e = {
        .source = t,
        .offset = off,
        .length = len,
    };
    for (int i = 0; i < t->doc_l.n; i++) {
        DocumentListener *l = &NSW_REC(&t->doc_l, i)->u.doc;
        if (insert && l->insert_update) {
            l->insert_update(&e, l->user_data);
        }
        if (!insert && l->remove_update) {
            l->remove_update(&e, l->user_data);
        }
    }
}

static void free_edits(NswList *list) {
    for (int i = 0; i < list->n; i++) {
        free(((UndoEdit *)list->items[i])->text);
    }
    nsw_list_free_all(list);
}

static void record(JTextField *t, bool insert, int pos, const wchar_t *s, int n) {
    if (t->in_undo || t->kind == TK_PASSWORD) {
        return;
    }
    free_edits(&t->redo);
    if (insert && n == 1 && t->undo.n > 0) { /* group consecutive typing */
        UndoEdit *last = t->undo.items[t->undo.n - 1];
        if (last->insert && last->pos + last->n == pos && s[0] != L' ' && s[0] != L'\n' &&
            last->n < 64) {
            last->text = nsw_realloc(last->text, sizeof(wchar_t) * (size_t)(last->n + 1));
            last->text[last->n] = s[0];
            last->n++;
            return;
        }
    }
    UndoEdit *edit = malloc(sizeof *edit);
    if (!edit) {
        nsw_fatal("out of memory");
    }
    edit->insert = insert;
    edit->pos = pos;
    edit->n = n;
    edit->text = malloc(sizeof(wchar_t) * (size_t)(n + 1));
    if (!edit->text) {
        nsw_fatal("out of memory");
    }
    memcpy(edit->text, s, sizeof(wchar_t) * (size_t)n);
    nsw_list_add(&t->undo, edit);
    if (t->undo.n > 300) {
        UndoEdit *o = t->undo.items[0];
        nsw_list_remove(&t->undo, o);
        free(o->text);
        free(o);
    }
}

static void doc_insert(JTextField *field, int pos, const wchar_t *s, int n) {
    if (n <= 0 || pos < 0 || pos > field->len) {
        return; /* like doc_remove: a wrong position never writes outside the buffer */
    }
    if (field->len + n + 1 > field->cap) {
        field->cap = nsw_max(field->cap * 2, field->len + n + 16);
        field->buf = realloc(field->buf, sizeof(wchar_t) * (size_t)field->cap);
        if (!field->buf) {
            nsw_fatal("out of memory");
        }
    }
    memmove(&field->buf[pos + n], &field->buf[pos], sizeof(wchar_t) * (size_t)(field->len - pos));
    memcpy(&field->buf[pos], s, sizeof(wchar_t) * (size_t)n);
    field->len += n;
    field->buf[field->len] = 0;
    record(field, true, pos, s, n);
    changed(field);
    fire_doc(field, true, pos, n);
}

static void doc_remove(JTextField *field, int pos, int n) {
    if (n <= 0 || pos < 0 || pos + n > field->len) {
        return;
    }
    record(field, false, pos, field->buf + pos, n);
    memmove(&field->buf[pos],
            &field->buf[pos + n],
            sizeof(wchar_t) * (size_t)(field->len - pos - n));
    field->len -= n;
    field->buf[field->len] = 0;
    changed(field);
    fire_doc(field, false, pos, n);
}

/* ---------------- DocumentFilter layer ----------------
 * Every change requested by the user or by the API goes through ed_replace(): with
 * a filter installed, the filter decides (through the FilterBypass) what is done. */
static void raw_replace(JTextField *field, int off, int len, const wchar_t *s, int n) {
    off = nsw_max(0, nsw_min(off, field->len));
    len = nsw_max(0, nsw_min(len, field->len - off));
    if (len > 0) {
        doc_remove(field, off, len);
    }
    if (n > 0) {
        doc_insert(field, off, s, n);
    }
    field->fb_caret = off + n;
}

static void set_caret(JTextField *t, int pos, bool extend);

static void
ed_replace(JTextField *field, int off, int len, const wchar_t *s, int n, bool move_caret) {
    if (len <= 0 && n <= 0) {
        return;
    }
    field->fb_caret = off;
    if (!field->has_filter || field->in_filter) {
        raw_replace(field, off, len, s, n);
    } else {
        FilterBypass fb = {field};
        char *u;
        if (n > 0) {
            u = nsw_wcs_to_utf8(s, n);
        } else {
            u = NULL;
        }
        field->in_filter = true;
        void *user_data = field->filter.user_data;
        if (n > 0 && len <= 0) {
            if (field->filter.insert_string) {
                field->filter.insert_string(&fb, off, u, user_data);
            } else if (field->filter.replace) {
                field->filter.replace(&fb, off, 0, u, user_data);
            } else {
                raw_replace(field, off, 0, s, n);
            }
        } else if (n <= 0) {
            if (field->filter.remove) {
                field->filter.remove(&fb, off, len, user_data);
            } else {
                raw_replace(field, off, len, NULL, 0);
            }
        } else {
            if (field->filter.replace) {
                field->filter.replace(&fb, off, len, u, user_data);
            } else {
                raw_replace(field, off, len, s, n);
            }
        }
        field->in_filter = false;
        free(u);
        if (field->base.magic != NSW_MAGIC) {
            return;
        }
    }
    if (move_caret) {
        set_caret(field, field->fb_caret, false);
    } else {
        field->caret = nsw_min(field->caret, field->len);
        field->mark = nsw_min(field->mark, field->len);
    }
}

static JTextField *fb_t(FilterBypass *fb) {
    if (!fb || !fb->t) {
        nsw_fatal("invalid FilterBypass");
    }
    return fb->t;
}
void filterbypass_replace(FilterBypass *fb, int off, int len, const char *text) {
    JTextField *field = fb_t(fb);
    int n = 0;
    wchar_t *w;
    if (text) {
        w = nsw_utf8_to_wcs(text, &n);
    } else {
        w = NULL;
    }
    raw_replace(field, off, len, w, n);
    free(w);
}
void filterbypass_insert_string(FilterBypass *fb, int off, const char *text) {
    filterbypass_replace(fb, off, 0, text);
}
void filterbypass_remove(FilterBypass *fb, int off, int len) {
    filterbypass_replace(fb, off, len, NULL);
}
void *filterbypass_get_component(FilterBypass *fb) {
    return fb_t(fb);
}
int filterbypass_get_length(FilterBypass *fb) {
    return fb_t(fb)->len;
}

/* ---- ready-made filters ---- */
static int u8_len(const char *s) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(nsw_str_or(s, ""), &n);
    free(w);
    return n;
}
static char *u8_prefix(const char *s, int chars) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(nsw_str_or(s, ""), &n);
    char *r = nsw_wcs_to_utf8(w, nsw_max(0, nsw_min(chars, n)));
    free(w);
    return r;
}
static void maxlen_replace(FilterBypass *fb, int off, int len, const char *text, void *user_data) {
    int max = (int)(intptr_t)user_data;
    int room = max - (filterbypass_get_length(fb) - len);
    char *p = u8_prefix(text, room);
    if (u8_len(text) > room) {
        beep();
    }
    filterbypass_replace(fb, off, len, p);
    free(p);
}
static void maxlen_insert(FilterBypass *fb, int off, const char *text, void *user_data) {
    maxlen_replace(fb, off, 0, text, user_data);
}
DocumentFilter documentfilter_max_length(int max) {
    DocumentFilter filter = {
        .insert_string = maxlen_insert,
        .replace = maxlen_replace,
        .user_data = (void *)(intptr_t)max,
    };
    return filter;
}
static char *map_chars(const char *text, bool upper, bool digits) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(nsw_str_or(text, ""), &n);
    int k = 0;
    for (int i = 0; i < n; i++) {
        if (digits && !iswdigit(w[i])) {
            continue;
        }
        if (upper) {
            w[k] = (wchar_t)towupper(w[i]);
            k++;
        } else {
            w[k] = w[i];
            k++;
        }
    }
    char *r = nsw_wcs_to_utf8(w, k);
    free(w);
    return r;
}
static void upper_replace(FilterBypass *fb, int off, int len, const char *text, void *user_data) {
    (void)user_data;
    char *m = map_chars(text, true, false);
    filterbypass_replace(fb, off, len, m);
    free(m);
}
static void upper_insert(FilterBypass *fb, int off, const char *text, void *user_data) {
    upper_replace(fb, off, 0, text, user_data);
}
DocumentFilter documentfilter_upper_case(void) {
    DocumentFilter filter = {
        .insert_string = upper_insert,
        .replace = upper_replace,
    };
    return filter;
}
static void digits_replace(FilterBypass *fb, int off, int len, const char *text, void *user_data) {
    (void)user_data;
    char *m = map_chars(text, false, true);
    if (strlen(m) != strlen(nsw_str_or(text, ""))) {
        beep();
    }
    filterbypass_replace(fb, off, len, m);
    free(m);
}
static void digits_insert(FilterBypass *fb, int off, const char *text, void *user_data) {
    digits_replace(fb, off, 0, text, user_data);
}
DocumentFilter documentfilter_digits_only(void) {
    DocumentFilter filter = {
        .insert_string = digits_insert,
        .replace = digits_replace,
    };
    return filter;
}

/* removes disallowed characters (newline in single-line fields) */
static wchar_t *filter_input(JTextField *field, const wchar_t *s, int n, int *out_n) {
    wchar_t *r = malloc(sizeof(wchar_t) * (size_t)(n + 1));
    if (!r) {
        nsw_fatal("out of memory");
    }
    int k = 0;
    for (int i = 0; i < n; i++) {
        wchar_t c = s[i];
        if (field->kind != TK_AREA && (c == L'\n' || c == L'\r')) {
            c = L' ';
        }
        if (field->kind == TK_AREA && c == L'\r') {
            continue;
        }
        if (c < 32 && c != L'\n' && c != L'\t') {
            continue;
        }
        if (field->fmt == FMT_INT && !(iswdigit(c) || (c == L'-'))) {
            continue;
        }
        if (field->fmt == FMT_DEC && !(iswdigit(c) || c == L'-' || c == L'.' || c == L',')) {
            continue;
        }
        r[k] = c;
        k++;
    }
    *out_n = k;
    return r;
}

/* ---------------- masks (MaskFormatter) ---------------- */
static bool mask_slot(wchar_t m) {
    return wcschr(L"#ULA?*H", m) != NULL;
}
static bool mask_accepts(wchar_t m, wchar_t c) {
    switch (m) {
        case L'#':
            return iswdigit(c);
        case L'U':
        case L'L':
        case L'?':
            return iswalpha(c);
        case L'A':
            return iswalnum(c);
        case L'H':
            return iswxdigit(c);
        case L'*':
            return c >= 32;
        default:
            return false;
    }
}
static wchar_t mask_convert(wchar_t m, wchar_t c) {
    if (m == L'U') {
        return towupper(c);
    }
    if (m == L'L') {
        return towlower(c);
    }
    return c;
}
static void mask_type(JTextField *field, wchar_t c) {
    int p = field->caret;
    while (p < field->mask_len && !mask_slot(field->mask[p])) {
        p++;
    }
    if (p >= field->mask_len || !mask_accepts(field->mask[p], c)) {
        beep();
        return;
    }
    wchar_t ch = mask_convert(field->mask[p], c);
    doc_remove(field, p, 1);
    doc_insert(field, p, &ch, 1);
    p++;
    while (p < field->mask_len && !mask_slot(field->mask[p])) {
        p++;
    }
    set_caret(field, p, false);
}
static void mask_clear_at(JTextField *field, int p) {
    if (p < 0 || p >= field->mask_len || !mask_slot(field->mask[p])) {
        return;
    }
    wchar_t blank = L'_';
    doc_remove(field, p, 1);
    doc_insert(field, p, &blank, 1);
}

/* ---------------- high-level editing ---------------- */
static void delete_selection(JTextField *field) {
    if (!has_sel(field)) {
        return;
    }
    int a = sel_start(field);
    int b = sel_end(field);
    if (field->fmt == FMT_MASK) {
        for (int i = a; i < b; i++) {
            mask_clear_at(field, i);
        }
        set_caret(field, a, false);
        return;
    }
    ed_replace(field, a, b - a, NULL, 0, true);
}

static void insert_text(JTextField *field, const wchar_t *s, int n) {
    if (!field->editable) {
        return;
    }
    if (field->fmt == FMT_MASK) {
        if (has_sel(field)) {
            delete_selection(field);
        }
        for (int i = 0; i < n; i++) {
            mask_type(field, s[i]);
        }
        return;
    }
    int fn;
    wchar_t *f = filter_input(field, s, n, &fn);
    int a = sel_start(field);
    int b = sel_end(field);
    if (fn > 0 || b > a) {
        ed_replace(field, a, b - a, f, fn, true);
    }
    free(f);
}

static bool is_word(wchar_t c) {
    return iswalnum(c) || c == L'_';
}
static int word_left(JTextField *field, int p) {
    while (p > 0 && !is_word(field->buf[p - 1])) {
        p--;
    }
    while (p > 0 && is_word(field->buf[p - 1])) {
        p--;
    }
    return p;
}
static int word_right(JTextField *field, int p) {
    while (p < field->len && is_word(field->buf[p])) {
        p++;
    }
    while (p < field->len && !is_word(field->buf[p])) {
        p++;
    }
    return p;
}

/* ======================= visual lines (JTextArea) ======================= */
static int char_cols(JTextField *field, wchar_t c, int col) {
    if (c == L'\t') {
        return field->tab_size - (col % field->tab_size);
    }
    return nsw_wc_width(c);
}

static void build_vlines(JTextField *field, int width) {
    if (field->vl && field->vl_version == field->version && field->vl_width == width) {
        return;
    }
    free(field->vl);
    int cap = 64;
    int n = 0;
    VLine *v = malloc(sizeof(VLine) * (size_t)cap);
    if (!v) {
        nsw_fatal("out of memory");
    }
    int start = 0;
    bool wrap = field->line_wrap && width > 0;
    while (1) {
        int i = start;
        int col = 0;
        int last_space = -1;
        int end;
        for (;;) {
            if (i >= field->len || field->buf[i] == L'\n') {
                end = i;
                break;
            }
            int cw = char_cols(field, field->buf[i], col);
            if (wrap && col + cw > width && i > start) {
                if (field->word_wrap && last_space >= start) {
                    end = last_space + 1;
                } else {
                    end = i;
                }
                break;
            }
            if (field->buf[i] == L' ' || field->buf[i] == L'\t') {
                last_space = i;
            }
            col += cw;
            i++;
        }
        if (n == cap) {
            cap *= 2;
            v = realloc(v, sizeof(VLine) * (size_t)cap);
            if (!v) {
                nsw_fatal("out of memory");
            }
        }
        v[n].start = start;
        v[n].end = end;
        n++;
        if (end >= field->len) {
            break;
        }
        if (field->buf[end] == L'\n') {
            start = end + 1;
        } else {
            start = end;
        }
        if (start > field->len) {
            break;
        }
        if (start == field->len && field->buf[end] != L'\n') {
            break;
        }
    }
    field->vl = v;
    field->nvl = n;
    field->vl_width = width;
    field->vl_version = field->version;
}

static int area_wrap_width(JTextField *field) {
    Insets insets = jcontainer_get_insets(field);
    if (field->line_wrap) {
        return nsw_max(1, field->base.bounds.width - insets.left - insets.right);
    } else {
        return 0;
    }
}

static int vline_of(JTextField *field, int pos) {
    for (int i = 0; i < field->nvl; i++) {
        if (pos < field->vl[i].end) {
            return i;
        }
        if (pos == field->vl[i].end) {
            /* end of line: belongs to this one unless the next starts here (wrapping) */
            if (i + 1 < field->nvl && field->vl[i + 1].start == pos &&
                (pos >= field->len || field->buf[pos] != L'\n')) {
                return i + 1;
            }
            return i;
        }
    }
    return field->nvl - 1;
}

static int col_of(JTextField *field, VLine l, int pos) {
    int col = 0;
    for (int i = l.start; i < pos && i < l.end; i++) {
        col += char_cols(field, field->buf[i], col);
    }
    return col;
}

static int pos_at_col(JTextField *field, VLine l, int target) {
    int col = 0;
    int i = l.start;
    while (i < l.end) {
        int cw = char_cols(field, field->buf[i], col);
        if (col + cw > target) {
            break;
        }
        col += cw;
        i++;
    }
    return i;
}

static int max_line_cols(JTextField *field) {
    int m = 0;
    for (int i = 0; i < field->nvl; i++) {
        m = nsw_max(m, col_of(field, field->vl[i], field->vl[i].end));
    }
    return m;
}

/* ======================= sizes ======================= */
static int field_disp_width(JTextField *field, int from, int to) {
    if (field->echo) {
        return to - from;
    }
    return nsw_wcs_width(field->buf + from, to - from);
}

static Dimension tc_pref(JComponent *component) {
    JTextField *t = (JTextField *)component;
    if (t->kind == TK_AREA) {
        build_vlines(t, area_wrap_width(t));
        int w;
        if (t->line_wrap) {
            w = nsw_max(t->columns, 1);
        } else {
            w = nsw_max(t->columns, max_line_cols(t) + 1);
        }
        return dimension_make(w, nsw_max(t->rows, t->nvl));
    }
    int w;
    if (t->columns > 0) {
        w = t->columns;
    } else {
        w = field_disp_width(t, 0, t->len) + 1;
    }
    return dimension_make(nsw_max(w, 1), 1);
}
static Dimension tc_max(JComponent *component) {
    JTextField *t = (JTextField *)component;
    if (t->kind == TK_AREA) {
        return dimension_make(NSW_INFINITE, NSW_INFINITE);
    }
    return dimension_make(NSW_INFINITE, jcomponent_get_preferred_size(component).height);
}
static Dimension tc_viewport_size(JComponent *component) {
    JTextField *t = (JTextField *)component;
    Dimension d = tc_pref(component);
    if (t->columns > 0) {
        d.width = t->columns;
    }
    if (t->rows > 0) {
        d.height = t->rows;
    }
    return d;
}
static bool tc_tracks_width(JComponent *component) {
    return ((JTextField *)component)->line_wrap;
}

/* after each change: keep the caret visible inside the JViewport */
static void tc_do_layout(JComponent *component) {
    JTextField *t = (JTextField *)component;
    if (t->kind != TK_AREA || !jcomponent_has_focus(component)) {
        return;
    }
    build_vlines(t, area_wrap_width(t));
    int line = vline_of(t, t->caret);
    int col = col_of(t, t->vl[line], t->caret);
    Insets insets = jcontainer_get_insets(component);
    jcomponent_scroll_rect_to_visible(component,
                                      rectangle_make(insets.left + col, insets.top + line, 1, 1));
}

/* ======================= painting ======================= */
static void apply_colors(JTextField *t, Graphics *g, bool focus) {
    JComponent *component = &t->base;
    if (t->kind == TK_AREA) {
        if (component->bg != Color_INHERIT) {
            g->bg = component->bg;
        } else {
            g->bg = nsw_laf->field_bg;
        }
        if (component->fg != Color_INHERIT) {
            g->fg = component->fg;
        } else {
            g->fg = nsw_laf->field_fg;
        }
        g->style = 0;
        if (nsw_laf->field_bg == Color_DEFAULT) {
            g->style = 0;
        }
    } else if (focus) {
        g->bg = nsw_laf->field_focus_bg;
        g->fg = nsw_laf->field_focus_fg;
        g->style = nsw_laf->field_focus_style;
    } else {
        g->bg = nsw_laf->field_bg;
        g->fg = nsw_laf->field_fg;
        g->style = nsw_laf->field_style;
    }
    if (t->kind != TK_AREA) {
        if (component->bg != Color_INHERIT) {
            g->bg = component->bg;
        }
        if (component->fg != Color_INHERIT) {
            g->fg = component->fg;
        }
    }
    if (!component->enabled) {
        g->fg = nsw_disabled_foreground(g->bg);
    }
    if (!t->editable && t->kind != TK_AREA && component->bg == Color_INHERIT) {
        g->style |= Font_DIM;
    }
}

static void draw_char_sel(Graphics *g, wchar_t ch, int x, int y, bool sel) {
    if (sel) {
        Graphics g2 = *g;
        g2.bg = nsw_laf->selection_bg;
        g2.fg = nsw_laf->selection_fg;
        g2.style = (g->style & ~Font_UNDERLINE) | nsw_laf->selection_style;
        graphics_draw_char(&g2, ch, x, y);
    } else {
        graphics_draw_char(g, ch, x, y);
    }
}

static bool fmt_parse(JTextField *t, double *out);

static void paint_field(JTextField *t, Graphics *g) {
    JComponent *component = &t->base;
    Insets insets = jcontainer_get_insets(component);
    int w = component->bounds.width - insets.left - insets.right;
    int h = component->bounds.height - insets.top - insets.bottom;
    bool focus = jcomponent_has_focus(component);
    apply_colors(t, g, focus);
    if (t->fmt != FMT_NONE && component->enabled &&
        component->fg == Color_INHERIT) { /* invalid edit: shown in red */
        double v;
        if (!fmt_parse(t, &v) &&
            (!t->last_valid || strcmp(jtextfield_get_text(t), t->last_valid) != 0)) {
            g->fg = Color_BRIGHT_RED;
        }
    }
    graphics_fill_rect(g, insets.left, insets.top, w, h);
    int y = insets.top + (h - 1) / 2;
    if (t->caret < t->scroll_x) {
        t->scroll_x = t->caret;
    }
    while (t->scroll_x < t->caret && field_disp_width(t, t->scroll_x, t->caret) >= w) {
        t->scroll_x++;
    }
    int x = insets.left;
    int a = sel_start(t);
    int b = sel_end(t);
    for (int i = t->scroll_x; i < t->len; i++) {
        wchar_t ch;
        if (t->echo) {
            ch = t->echo;
        } else {
            ch = t->buf[i];
        }
        if (ch < 32) {
            ch = L' ';
        }
        int cw;
        if (t->echo) {
            cw = 1;
        } else {
            cw = nsw_wc_width(ch);
        }
        if (x + cw > insets.left + w) {
            break;
        }
        draw_char_sel(g, ch, x, y, focus && i >= a && i < b);
        x += cw;
    }
    if (focus && t->editable) {
        Point o = nsw_abs_location(component);
        nsw_set_cursor(o.x + insets.left + field_disp_width(t, t->scroll_x, t->caret), o.y + y);
    }
}

static void paint_area(JTextField *t, Graphics *g) {
    JComponent *component = &t->base;
    Insets insets = jcontainer_get_insets(component);
    bool focus = jcomponent_has_focus(component);
    apply_colors(t, g, focus);
    int w = component->bounds.width - insets.left - insets.right;
    int h = component->bounds.height - insets.top - insets.bottom;
    graphics_fill_rect(g, insets.left, insets.top, w, h);
    build_vlines(t, area_wrap_width(t));
    int caret_line = vline_of(t, t->caret);
    /* without a JScrollPane: own scrolling */
    bool in_vp = component->parent && nsw_is_viewport(component->parent);
    if (!in_vp) {
        if (caret_line < t->scroll_y) {
            t->scroll_y = caret_line;
        }
        if (caret_line >= t->scroll_y + h) {
            t->scroll_y = caret_line - h + 1;
        }
    } else {
        t->scroll_y = 0;
    }
    int first = nsw_max(t->scroll_y, g->clip.y - g->oy - insets.top + t->scroll_y);
    int last = nsw_min(t->nvl, t->scroll_y + (g->clip.y + g->clip.height - g->oy - insets.top) + 1);
    int a = sel_start(t);
    int b = sel_end(t);
    for (int li = first; li < last; li++) {
        VLine l = t->vl[li];
        int y = insets.top + li - t->scroll_y;
        int col = 0;
        for (int i = l.start; i < l.end; i++) {
            wchar_t ch = t->buf[i];
            int cw = char_cols(t, ch, col);
            bool sel = i >= a && i < b;
            if (ch == L'\t') {
                for (int k = 0; k < cw; k++) {
                    draw_char_sel(g, L' ', insets.left + col + k, y, sel);
                }
            } else {
                if (ch < 32) {
                    ch = L' '; /* control characters are shown as spaces */
                }
                draw_char_sel(g, ch, insets.left + col, y, sel);
            }
            col += cw;
        }
        /* selection that includes the newline */
        if (l.end < t->len && t->buf[l.end] == L'\n' && l.end >= a && l.end < b) {
            draw_char_sel(g, L' ', insets.left + col, y, true);
        }
    }
    if (focus) {
        Point o = nsw_abs_location(component);
        int col = col_of(t, t->vl[caret_line], t->caret);
        int cx = o.x + insets.left + col;
        int cy = o.y + insets.top + caret_line - t->scroll_y;
        if (cx >= g->clip.x && cx < g->clip.x + g->clip.width && cy >= g->clip.y &&
            cy < g->clip.y + g->clip.height) {
            nsw_set_cursor(cx, cy);
        }
    }
}

static void tc_paint(JComponent *component, Graphics *g) {
    JTextField *t = (JTextField *)component;
    if (t->kind == TK_AREA) {
        paint_area(t, g);
    } else {
        paint_field(t, g);
    }
}

/* ======================= formats ======================= */
static void fmt_display(JTextField *field, double v, wchar_t *out, size_t n) {
    char tmp[64];
    if (field->fmt == FMT_INT) {
        snprintf(tmp, sizeof tmp, "%.0f", v);
    } else {
        snprintf(tmp, sizeof tmp, "%.*f", field->decimals, v);
    }
    mbstowcs(out, tmp, n);
}

static bool fmt_parse(JTextField *field, double *out) {
    *out = field->value; /* masks and validated fields have no number: keep the current one */
    const char *s = jtextfield_get_text(field);
    if (field->fmt == FMT_MASK) {
        return wcschr(field->buf, L'_') == NULL;
    }
    if (field->fmt == FMT_VALID) {
        if (field->validator) {
            return field->validator(s, field->vdata);
        } else {
            return true;
        }
    }
    if (field->fmt != FMT_INT && field->fmt != FMT_DEC) {
        return true;
    }
    char tmp[128];
    snprintf(tmp, sizeof tmp, "%s", s);
    for (char *p = tmp; *p; p++) {
        if (*p == ',') {
            *p = '.';
        }
    }
    if (!*tmp) {
        return false;
    }
    char *end;
    double v = strtod(tmp, &end);
    if (*end || isnan(v)) {
        return false;
    }
    if (field->has_range && (v < field->minv || v > field->maxv)) {
        return false;
    }
    *out = v;
    return true;
}

static void set_text_raw(JTextField *field, const wchar_t *w, int n) {
    bool prev = field->in_undo;
    field->in_undo = true;
    if (field->len > 0) {
        doc_remove(field, 0, field->len);
    }
    doc_insert(field, 0, w, n);
    field->in_undo = prev;
    if (field->fmt == FMT_MASK) {
        field->mark = 0;
    } else {
        field->mark = field->len;
    }
    field->caret = field->mark;
    field->scroll_x = 0;
}

static void fmt_commit(JTextField *t);
void jformattedtextfield_commit_edit(JFormattedTextField *f) {
    JTextField *field = as_tc(f);
    if (field->fmt == FMT_NONE) {
        return;
    }
    char *old;
    if (field->last_valid) {
        old = nsw_strdup(field->last_valid);
    } else {
        old = NULL;
    }
    fmt_commit(field);
    if (field->base.magic == NSW_MAGIC) {
        nsw_fire_property_change(&field->base, "value", old, field->last_valid, NULL, NULL);
    }
    free(old);
}
static void fmt_commit(JTextField *field) {
    double v = field->value;
    if (fmt_parse(field, &v)) {
        field->value = v;
        if (field->fmt == FMT_INT || field->fmt == FMT_DEC) {
            wchar_t buf[64];
            fmt_display(field, v, buf, 64);
            set_text_raw(field, buf, (int)wcslen(buf));
        }
        free(field->last_valid);
        field->last_valid = nsw_strdup(jtextfield_get_text(field));
    } else if (field->last_valid) { /* COMMIT_OR_REVERT */
        int n;
        wchar_t *w = nsw_utf8_to_wcs(field->last_valid, &n);
        set_text_raw(field, w, n);
        free(w);
    }
}

/* ======================= input ======================= */
static void fire_action(JTextField *t) {
    ActionEvent e = {
        .source = t,
        .action_command = nsw_str_or(t->action_command, jtextfield_get_text(t)),
        .when = nsw_now_ms(),
    };
    for (int i = 0; i < t->action_l.n; i++) {
        NswRec *r = NSW_REC(&t->action_l, i);
        ((ActionListener)r->fn)(&e, r->data);
        if (t->base.magic != NSW_MAGIC) {
            return;
        }
    }
}

static int page_rows(JTextField *t) {
    JComponent *component = t->base.parent;
    if (component && nsw_is_viewport(component)) {
        return nsw_max(1, component->bounds.height - 1);
    }
    return nsw_max(1, t->base.bounds.height - 1);
}

static void vertical_move(JTextField *field, int dl, bool extend) {
    build_vlines(field, area_wrap_width(field));
    int line = vline_of(field, field->caret);
    if (field->pref_col < 0) {
        field->pref_col = col_of(field, field->vl[line], field->caret);
    }
    int nl = nsw_max(0, nsw_min(field->nvl - 1, line + dl));
    int pc = field->pref_col;
    set_caret(field, pos_at_col(field, field->vl[nl], pc), extend);
    field->pref_col = pc;
}

static void tc_key(JComponent *component, KeyEvent *e) {
    JTextField *t = (JTextField *)component;
    bool ctrl = e->modifiers & InputEvent_CTRL_DOWN_MASK;
    bool alt = e->modifiers & InputEvent_ALT_DOWN_MASK;
    bool shift = e->modifiers & InputEvent_SHIFT_DOWN_MASK;
    bool area = t->kind == TK_AREA;
    int keep_col = t->pref_col;
    t->pref_col = -1;
    if (alt) {
        return;
    }
    switch (e->key_code) {
        case VK_LEFT:
            if (!shift && has_sel(t)) {
                set_caret(t, sel_start(t), false);
            } else {
                if (ctrl) {
                    set_caret(t, word_left(t, t->caret), shift);
                } else {
                    set_caret(t, t->caret - 1, shift);
                }
            }
            e->consumed = true;
            return;
        case VK_RIGHT:
            if (!shift && has_sel(t)) {
                set_caret(t, sel_end(t), false);
            } else {
                if (ctrl) {
                    set_caret(t, word_right(t, t->caret), shift);
                } else {
                    set_caret(t, t->caret + 1, shift);
                }
            }
            e->consumed = true;
            return;
        case VK_UP:
        case VK_DOWN:
            if (!area) {
                return;
            }
            t->pref_col = keep_col;
            if (e->key_code == VK_UP) {
                vertical_move(t, -1, shift);
            } else {
                vertical_move(t, 1, shift);
            }
            e->consumed = true;
            return;
        case VK_PAGE_UP:
        case VK_PAGE_DOWN:
            if (!area) {
                return;
            }
            t->pref_col = keep_col;
            if (e->key_code == VK_PAGE_UP) {
                vertical_move(t, -page_rows(t), shift);
            } else {
                vertical_move(t, page_rows(t), shift);
            }
            e->consumed = true;
            return;
        case VK_HOME:
            if (area && !ctrl) {
                build_vlines(t, area_wrap_width(t));
                set_caret(t, t->vl[vline_of(t, t->caret)].start, shift);
            } else {
                set_caret(t, 0, shift);
            }
            e->consumed = true;
            return;
        case VK_END:
            if (area && !ctrl) {
                build_vlines(t, area_wrap_width(t));
                set_caret(t, t->vl[vline_of(t, t->caret)].end, shift);
            } else {
                set_caret(t, t->len, shift);
            }
            e->consumed = true;
            return;
        case VK_BACK_SPACE:
            e->consumed = true;
            if (!t->editable) {
                return;
            }
            if (has_sel(t)) {
                delete_selection(t);
                return;
            }
            if (t->fmt == FMT_MASK) {
                int p = t->caret - 1;
                while (p >= 0 && !mask_slot(t->mask[p])) {
                    p--;
                }
                if (p >= 0) {
                    mask_clear_at(t, p);
                    set_caret(t, p, false);
                }
                return;
            }
            if (t->caret > 0) {
                int from;
                if (ctrl) {
                    from = word_left(t, t->caret);
                } else {
                    from = t->caret - 1;
                }
                ed_replace(t, from, t->caret - from, NULL, 0, true);
            }
            return;
        case VK_DELETE:
            e->consumed = true;
            if (!t->editable) {
                return;
            }
            if (shift) {
                jtextcomponent_cut(t);
                return;
            }
            if (has_sel(t)) {
                delete_selection(t);
                return;
            }
            if (t->fmt == FMT_MASK) {
                mask_clear_at(t, t->caret);
                return;
            }
            if (t->caret < t->len) {
                int length = 1; /* Delete: one character */
                if (ctrl) {
                    length = word_right(t, t->caret) - t->caret; /* Ctrl+Delete: one word */
                }
                ed_replace(t, t->caret, length, NULL, 0, true);
            }
            return;
        case VK_INSERT:
            if (shift) {
                jtextcomponent_paste(t);
                e->consumed = true;
            } else if (ctrl) {
                jtextcomponent_copy(t);
                e->consumed = true;
            }
            return;
        case VK_ENTER:
            if (area && t->editable) {
                wchar_t nl = L'\n';
                insert_text(t, &nl, 1);
                e->consumed = true;
                return;
            }
            if (t->fmt != FMT_NONE) {
                jformattedtextfield_commit_edit(t);
            }
            if (t->action_l.n > 0) {
                e->consumed = true;
                fire_action(t);
            }
            return;
        case VK_TAB:
            if (area && t->tab_inserts && !shift && t->editable) {
                wchar_t tb = L'\t';
                insert_text(t, &tb, 1);
                e->consumed = true;
            }
            return;
        case VK_ESCAPE:
            if (t->fmt != FMT_NONE && t->last_valid) {
                int n;
                wchar_t *w = nsw_utf8_to_wcs(t->last_valid, &n);
                set_text_raw(t, w, n);
                free(w);
                e->consumed = true;
            }
            return;
        default:
            break;
    }
    if (ctrl) {
        switch (e->key_code) {
            case 'A':
                jtextcomponent_select_all(t);
                e->consumed = true;
                return;
            case 'C':
                if (t->kind != TK_PASSWORD) {
                    jtextcomponent_copy(t);
                }
                e->consumed = true;
                return;
            case 'X':
                if (t->kind != TK_PASSWORD) {
                    jtextcomponent_cut(t);
                }
                e->consumed = true;
                return;
            case 'V':
                jtextcomponent_paste(t);
                e->consumed = true;
                return;
            case 'Z':
                jtextcomponent_undo(t);
                e->consumed = true;
                return;
            case 'Y':
                jtextcomponent_redo(t);
                e->consumed = true;
                return;
            case 'U':
                if (t->editable && t->fmt != FMT_MASK) {
                    ed_replace(t, 0, t->caret, NULL, 0, true);
                }
                e->consumed = true;
                return;
            case 'K':
                if (t->editable && t->fmt != FMT_MASK) {
                    int c0 = t->caret;
                    ed_replace(t, c0, t->len - c0, NULL, 0, true);
                }
                e->consumed = true;
                return;
            default:
                return;
        }
    }
    if (e->key_char != KeyEvent_CHAR_UNDEFINED && e->key_char >= 32 && e->key_char != 127) {
        wchar_t ch = e->key_char;
        if (t->editable) {
            insert_text(t, &ch, 1);
        }
        e->consumed = true;
    }
}

static int pos_from_point(JTextField *field, int x, int y) {
    Insets insets = jcontainer_get_insets(field);
    if (field->kind == TK_AREA) {
        build_vlines(field, area_wrap_width(field));
        int line = nsw_max(0, nsw_min(field->nvl - 1, y - insets.top + field->scroll_y));
        return pos_at_col(field, field->vl[line], x - insets.left);
    }
    int target = x - insets.left;
    int cx = 0;
    int i = field->scroll_x;
    while (i < field->len) {
        int cw;
        if (field->echo) {
            cw = 1;
        } else {
            cw = nsw_wc_width(field->buf[i]);
        }
        if (cx + cw > target) {
            break;
        }
        cx += cw;
        i++;
    }
    return i;
}

static void tc_mouse(JComponent *component, MouseEvent *e) {
    JTextField *t = (JTextField *)component;
    if (e->button != MouseEvent_BUTTON1 && e->id != MouseEvent_MOUSE_DRAGGED) {
        return;
    }
    if (e->id == MouseEvent_MOUSE_PRESSED) {
        set_caret(t, pos_from_point(t, e->x, e->y), e->modifiers & InputEvent_SHIFT_DOWN_MASK);
        nsw_mouse_capture = component;
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_DRAGGED) {
        set_caret(t, pos_from_point(t, e->x, e->y), true);
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_CLICKED && e->click_count == 2) {
        int a = t->caret;
        int b = t->caret;
        while (a > 0 && is_word(t->buf[a - 1])) {
            a--;
        }
        while (b < t->len && is_word(t->buf[b])) {
            b++;
        }
        t->mark = a;
        set_caret(t, b, true);
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_CLICKED && e->click_count >= 3) {
        jtextcomponent_select_all(t);
    }
}

static void tc_focus(JComponent *component, bool gained) {
    JTextField *t = (JTextField *)component;
    if (!gained && t->fmt != FMT_NONE) {
        jformattedtextfield_commit_edit(t);
    }
    if (!gained && t->kind != TK_AREA) {
        t->mark = t->caret;
    }
}

static void tc_destroy(JComponent *component) {
    JTextField *t = (JTextField *)component;
    free(t->buf);
    free(t->cache);
    free(t->sel_cache);
    free(t->action_command);
    free(t->vl);
    free(t->mask);
    free(t->last_valid);
    free_edits(&t->undo);
    free_edits(&t->redo);
    nsw_list_free_all(&t->action_l);
    nsw_list_free_all(&t->doc_l);
    nsw_list_free_all(&t->caret_l);
}

#define TEXT_CLASS(var, nm, sup)           \
    static const ComponentClass var = {    \
        .name = nm,                        \
        .super = sup,                      \
        .paint = tc_paint,                 \
        .preferred_size = tc_pref,         \
        .maximum_size = tc_max,            \
        .process_key = tc_key,             \
        .process_mouse = tc_mouse,         \
        .focus_changed = tc_focus,         \
        .destroy = tc_destroy,             \
        .viewport_size = tc_viewport_size, \
        .tracks_width = tc_tracks_width,   \
        .do_layout = tc_do_layout,         \
    }
TEXT_CLASS(jtextfield_class, "JTextField", &nsw_jcomponent_class);
TEXT_CLASS(jpasswordfield_class, "JPasswordField", &jtextfield_class);
TEXT_CLASS(jtextarea_class, "JTextArea", &jtextfield_class);
TEXT_CLASS(jformatted_class, "JFormattedTextField", &jtextfield_class);

static JTextField *new_tc(const ComponentClass *cls, int kind, const char *text, int columns) {
    JTextField *field = nsw_new_component(sizeof(JTextField), cls);
    field->kind = kind;
    field->base.focusable = true;
    field->editable = true;
    field->columns = columns;
    field->tab_size = 8;
    field->pref_col = -1;
    field->cap = 16;
    field->decimals = 2;
    field->buf = calloc((size_t)field->cap, sizeof(wchar_t));
    if (!field->buf) {
        nsw_fatal("out of memory");
    }
    if (kind == TK_AREA) {
        field->base.opaque = true;
    }
    if (text) {
        jtextcomponent_set_text(field, text);
    }
    free_edits(&field->undo);
    return field;
}

/* ======================= API JTextComponent ======================= */
void jtextcomponent_set_text(void *p, const char *text) {
    JTextField *field = as_tc(p);
    int n;
    wchar_t *w = nsw_utf8_to_wcs(text, &n);
    if (field->fmt == FMT_MASK) { /* respect the mask */
        wchar_t *m = malloc(sizeof(wchar_t) * (size_t)(field->mask_len + 1));
        if (!m) {
            nsw_fatal("out of memory");
        }
        for (int i = 0, k = 0; i < field->mask_len; i++) {
            if (mask_slot(field->mask[i])) {
                while (k < n && !mask_accepts(field->mask[i], w[k])) {
                    k++;
                }
                if (k < n) {
                    m[i] = mask_convert(field->mask[i], w[k]);
                    k++;
                } else {
                    m[i] = L'_';
                }
            } else {
                m[i] = field->mask[i];
            }
        }
        set_text_raw(field, m, field->mask_len);
        free(m);
    } else {
        int fn;
        wchar_t *f = filter_input(field, w, n, &fn);
        if (field->fmt == FMT_INT || field->fmt == FMT_DEC) {
            free(f);
            f = nsw_utf8_to_wcs(text, &fn);
        }
        ed_replace(field, 0, field->len, f, fn, false);
        free(f);
        if (field->base.magic != NSW_MAGIC) {
            free(w);
            return;
        }
        if (field->kind == TK_AREA) {
            field->mark = 0;
        } else {
            field->mark = field->len;
        }
        field->caret = field->mark;
        field->scroll_x = 0;
    }
    free(w);
    if (field->fmt != FMT_NONE) {
        double v;
        if (fmt_parse(field, &v)) {
            field->value = v;
        }
        free(field->last_valid);
        field->last_valid = nsw_strdup(jtextfield_get_text(field));
    }
}

const char *jtextcomponent_get_text(void *p) {
    JTextField *field = as_tc(p);
    if (!field->cache) {
        field->cache = nsw_wcs_to_utf8(field->buf, field->len);
    }
    return field->cache;
}
void jtextcomponent_select(void *p, int a, int b) {
    JTextField *field = as_tc(p);
    a = nsw_max(0, nsw_min(a, field->len));
    b = nsw_max(0, nsw_min(b, field->len));
    field->mark = a;
    set_caret(field, b, true);
}
void jtextcomponent_select_all(void *p) {
    JTextField *field = as_tc(p);
    field->mark = 0;
    set_caret(field, field->len, true);
}
int jtextcomponent_get_selection_start(void *p) {
    return sel_start(as_tc(p));
}
int jtextcomponent_get_selection_end(void *p) {
    return sel_end(as_tc(p));
}
const char *jtextcomponent_get_selected_text(void *p) {
    JTextField *field = as_tc(p);
    free(field->sel_cache);
    field->sel_cache =
        nsw_wcs_to_utf8(field->buf + sel_start(field), sel_end(field) - sel_start(field));
    return field->sel_cache;
}
void jtextcomponent_replace_selection(void *p, const char *text) {
    JTextField *field = as_tc(p);
    int n;
    wchar_t *w = nsw_utf8_to_wcs(text, &n);
    insert_text(field, w, n);
    free(w);
}
void jtextcomponent_copy(void *p) {
    JTextField *field = as_tc(p);
    if (has_sel(field)) {
        nsw_clipboard_set(field->buf + sel_start(field), sel_end(field) - sel_start(field));
    }
}
void jtextcomponent_cut(void *p) {
    JTextField *field = as_tc(p);
    if (!has_sel(field)) {
        return;
    }
    jtextcomponent_copy(field);
    if (field->editable) {
        delete_selection(field);
    }
}
void jtextcomponent_paste(void *p) {
    JTextField *field = as_tc(p);
    int n;
    const wchar_t *s = nsw_clipboard_get(&n);
    if (s && n) {
        insert_text(field, s, n);
    }
}
bool jtextcomponent_can_undo(void *p) {
    return as_tc(p)->undo.n > 0;
}
static void apply_edit(JTextField *t, UndoEdit *edit, bool reverse) {
    t->in_undo = true;
    bool ins;
    if (reverse) {
        ins = !edit->insert;
    } else {
        ins = edit->insert;
    }
    if (ins) {
        doc_insert(t, edit->pos, edit->text, edit->n);
        set_caret(t, edit->pos + edit->n, false);
    } else {
        doc_remove(t, edit->pos, edit->n);
        set_caret(t, edit->pos, false);
    }
    t->in_undo = false;
}
void jtextcomponent_undo(void *p) {
    JTextField *t = as_tc(p);
    if (!t->undo.n || !t->editable) {
        return;
    }
    UndoEdit *edit = t->undo.items[t->undo.n - 1];
    nsw_list_remove(&t->undo, edit);
    apply_edit(t, edit, true);
    nsw_list_add(&t->redo, edit);
}
void jtextcomponent_redo(void *p) {
    JTextField *t = as_tc(p);
    if (!t->redo.n || !t->editable) {
        return;
    }
    UndoEdit *edit = t->redo.items[t->redo.n - 1];
    nsw_list_remove(&t->redo, edit);
    apply_edit(t, edit, false);
    nsw_list_add(&t->undo, edit);
}
void jtextcomponent_set_editable(void *p, bool e) {
    JTextField *field = as_tc(p);
    bool old = field->editable;
    field->editable = e;
    nsw_request_repaint();
    nsw_fire_property_bool(&field->base, "editable", old, e);
}
bool jtextcomponent_is_editable(void *p) {
    return as_tc(p)->editable;
}
void jtextcomponent_set_caret_position(void *p, int pos) {
    set_caret(as_tc(p), pos, false);
}
int jtextcomponent_get_caret_position(void *p) {
    return as_tc(p)->caret;
}
int jtextcomponent_get_length(void *p) {
    return as_tc(p)->len;
}
int jtextcomponent_add_document_listener(void *p, const DocumentListener *l) {
    NswRec r = {0};
    r.u.doc = *l;
    return nsw_rec_add(&as_tc(p)->doc_l, &r);
}
void jtextcomponent_add_caret_listener(void *p, CaretListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_tc(p)->caret_l, &r);
}

/* ======================= JTextField / JPasswordField ======================= */
JTextField *jtextfield_new(int columns) {
    return new_tc(&jtextfield_class, TK_FIELD, NULL, columns);
}
JTextField *jtextfield_new_text(const char *text, int columns) {
    return new_tc(&jtextfield_class, TK_FIELD, text, columns);
}
void jtextfield_set_text(JTextField *field, const char *text) {
    jtextcomponent_set_text(field, text);
}
const char *jtextfield_get_text(JTextField *field) {
    return jtextcomponent_get_text(field);
}
void jtextfield_set_columns(JTextField *field, int c) {
    as_tc(field)->columns = c;
    nsw_invalidate();
}
int jtextfield_get_columns(JTextField *field) {
    return as_tc(field)->columns;
}
void jtextfield_set_editable(JTextField *field, bool e) {
    jtextcomponent_set_editable(field, e);
}
bool jtextfield_is_editable(JTextField *field) {
    return as_tc(field)->editable;
}
void jtextfield_set_caret_position(JTextField *field, int pos) {
    jtextcomponent_set_caret_position(field, pos);
}
int jtextfield_get_caret_position(JTextField *field) {
    return as_tc(field)->caret;
}
void jtextfield_set_action_command(JTextField *field, const char *cmd) {
    as_tc(field);
    nsw_set_string(&field->action_command, cmd);
}
void jtextfield_add_action_listener(JTextField *field, ActionListener l, void *d) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = d,
    };
    nsw_rec_add(&as_tc(field)->action_l, &r);
}
void jtextfield_remove_action_listener(JTextField *field, ActionListener l, void *d) {
    nsw_rec_remove_fn(&as_tc(field)->action_l, (NswFn)l, d);
}
int jtextfield_add_document_listener(JTextField *field, const DocumentListener *l) {
    return jtextcomponent_add_document_listener(field, l);
}
void jtextfield_remove_document_listener(JTextField *field, int id) {
    nsw_rec_remove_id(&as_tc(field)->doc_l, id);
}

JPasswordField *jpasswordfield_new(int columns) {
    JTextField *field = new_tc(&jpasswordfield_class, TK_PASSWORD, NULL, columns);
    if (nsw_laf && nsw_laf->unicode) {
        field->echo = L'•';
    } else {
        field->echo = L'*';
    }
    return field;
}
void jpasswordfield_set_echo_char(JPasswordField *p, wchar_t c) {
    ((JTextField *)nsw_cast(p, &jpasswordfield_class))->echo = c;
}
wchar_t jpasswordfield_get_echo_char(JPasswordField *p) {
    return ((JTextField *)nsw_cast(p, &jpasswordfield_class))->echo;
}
const char *jpasswordfield_get_password(JPasswordField *p) {
    nsw_cast(p, &jpasswordfield_class);
    return jtextfield_get_text(p);
}

/* ======================= JTextArea ======================= */
static JTextField *as_area(void *p) {
    return nsw_cast(p, &jtextarea_class);
}
JTextArea *jtextarea_new(int rows, int columns) {
    JTextField *field = new_tc(&jtextarea_class, TK_AREA, NULL, columns);
    field->rows = rows;
    return field;
}
JTextArea *jtextarea_new_text(const char *text, int rows, int columns) {
    JTextField *field = jtextarea_new(rows, columns);
    jtextcomponent_set_text(field, text);
    free_edits(&field->undo);
    return field;
}
void jtextarea_append(JTextArea *p, const char *text) {
    JTextField *field = as_area(p);
    int n;
    wchar_t *w = nsw_utf8_to_wcs(text, &n);
    ed_replace(field, field->len, 0, w, n, false);
    free(w);
}
void jtextarea_insert(JTextArea *p, const char *text, int pos) {
    JTextField *field = as_area(p);
    int n;
    wchar_t *w = nsw_utf8_to_wcs(text, &n);
    pos = nsw_max(0, nsw_min(pos, field->len));
    int before = field->len;
    ed_replace(field, pos, 0, w, n, false);
    int added = field->len - before;
    if (field->caret >= pos) {
        field->caret = nsw_min(field->len, field->caret + added);
        field->mark = nsw_min(field->len, field->mark + added);
    }
    free(w);
}
void jtextarea_replace_range(JTextArea *p, const char *text, int a, int b) {
    JTextField *field = as_area(p);
    a = nsw_max(0, nsw_min(a, field->len));
    b = nsw_max(a, nsw_min(b, field->len));
    ed_replace(field, a, b - a, NULL, 0, false);
    field->mark = nsw_min(a, field->len);
    field->caret = field->mark;
    jtextarea_insert(field, text, a);
}
void jtextarea_set_line_wrap(JTextArea *t, bool w) {
    as_area(t)->line_wrap = w;
    changed(t);
}
void jtextarea_set_wrap_style_word(JTextArea *t, bool w) {
    as_area(t)->word_wrap = w;
    changed(t);
}
void jtextarea_set_tab_size(JTextArea *t, int s) {
    as_area(t)->tab_size = nsw_max(1, s);
    changed(t);
}
void jtextarea_set_rows(JTextArea *t, int r) {
    as_area(t)->rows = r;
    nsw_invalidate();
}
void jtextarea_set_columns(JTextArea *t, int c) {
    as_area(t)->columns = c;
    nsw_invalidate();
}
void jtextarea_set_tab_inserts(JTextArea *t, bool b) {
    as_area(t)->tab_inserts = b;
}
int jtextarea_get_line_count(JTextArea *p) {
    JTextField *field = as_area(p);
    int n = 1;
    for (int i = 0; i < field->len; i++) {
        if (field->buf[i] == L'\n') {
            n++;
        }
    }
    return n;
}
int jtextarea_get_line_of_offset(JTextArea *p, int off) {
    JTextField *field = as_area(p);
    int n = 0;
    for (int i = 0; i < off && i < field->len; i++) {
        if (field->buf[i] == L'\n') {
            n++;
        }
    }
    return n;
}
int jtextarea_get_line_start_offset(JTextArea *p, int line) {
    JTextField *field = as_area(p);
    if (line <= 0) {
        return 0;
    }
    int newlines = 0;
    for (int i = 0; i < field->len; i++) {
        if (field->buf[i] == L'\n') {
            newlines++;
            if (newlines == line) {
                return i + 1; /* the line starts after its newline */
            }
        }
    }
    return field->len;
}

/* ======================= JFormattedTextField ======================= */
static JTextField *as_fmt(void *p) {
    return nsw_cast(p, &jformatted_class);
}
JFormattedTextField *jformattedtextfield_new_number(int kind, int columns) {
    JTextField *field = new_tc(&jformatted_class, TK_FORMATTED, NULL, columns);
    if (kind == FormattedTextField_INTEGER) {
        field->fmt = FMT_INT;
    } else {
        field->fmt = FMT_DEC;
    }
    if (field->fmt == FMT_INT) {
        field->decimals = 0;
    } else {
        field->decimals = 2;
    }
    jformattedtextfield_set_value(field, 0);
    free_edits(&field->undo);
    return field;
}
JFormattedTextField *jformattedtextfield_new_mask(const char *mask) {
    JTextField *field = new_tc(&jformatted_class, TK_FORMATTED, NULL, 0);
    field->fmt = FMT_MASK;
    field->mask = nsw_utf8_to_wcs(mask, &field->mask_len);
    field->columns = field->mask_len + 1;
    wchar_t *init = malloc(sizeof(wchar_t) * (size_t)(field->mask_len + 1));
    if (!init) {
        nsw_fatal("out of memory");
    }
    for (int i = 0; i < field->mask_len; i++) {
        if (mask_slot(field->mask[i])) {
            init[i] = L'_';
        } else {
            init[i] = field->mask[i];
        }
    }
    set_text_raw(field, init, field->mask_len);
    free(init);
    field->last_valid = nsw_strdup(jtextfield_get_text(field));
    free_edits(&field->undo);
    return field;
}
JFormattedTextField *jformattedtextfield_new_validator(TextValidator v, void *data, int columns) {
    JTextField *field = new_tc(&jformatted_class, TK_FORMATTED, NULL, columns);
    field->fmt = FMT_VALID;
    field->validator = v;
    field->vdata = data;
    field->last_valid = nsw_strdup("");
    return field;
}
void jformattedtextfield_set_value(JFormattedTextField *f, double v) {
    JTextField *field = as_fmt(f);
    field->value = v;
    if (field->fmt == FMT_INT || field->fmt == FMT_DEC) {
        wchar_t buf[64];
        fmt_display(field, v, buf, 64);
        set_text_raw(field, buf, (int)wcslen(buf));
        char *old = field->last_valid;
        field->last_valid = nsw_strdup(jtextfield_get_text(field));
        nsw_fire_property_change(&field->base, "value", old, field->last_valid, NULL, NULL);
        free(old);
    }
}
double jformattedtextfield_get_value(JFormattedTextField *f) {
    return as_fmt(f)->value;
}
bool jformattedtextfield_is_edit_valid(JFormattedTextField *f) {
    double v;
    return fmt_parse(as_fmt(f), &v);
}
void jformattedtextfield_set_range(JFormattedTextField *f, double a, double b) {
    JTextField *field = as_fmt(f);
    field->has_range = true;
    field->minv = a;
    field->maxv = b;
}
void jformattedtextfield_set_decimals(JFormattedTextField *f, int d) {
    JTextField *field = as_fmt(f);
    field->decimals = d;
    jformattedtextfield_set_value(f, field->value);
}

/* ======================= 0.4.0 ======================= */
void jtextcomponent_set_document_filter(void *p, const DocumentFilter *f) {
    JTextField *field = as_tc(p);
    if (f) {
        field->filter = *f;
        field->has_filter = true;
    } else {
        memset(&field->filter, 0, sizeof field->filter);
        field->has_filter = false;
    }
}
bool nsw_is_text_component(const void *p) {
    return nsw_instance_of(p, &jtextfield_class);
}
bool nsw_is_text_field(const void *p) {
    return nsw_instance_of(p, &jtextfield_class) && ((const JTextField *)p)->kind != TK_AREA;
}
