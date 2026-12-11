/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* ListModel, DefaultListModel, JList and JComboBox. */
#include "nsw_internal.h"
#include <wctype.h>
#include <strings.h>

/* ======================= ListModel ======================= */
struct ListModel {
    ListModelFns fns;
    void *data;
    NswList listeners;
    bool is_default;
    NswList items; /* char* (DefaultListModel) */
    void *owner;   /* component that created it and frees it */
};

static void list_data_changed(ListDataEvent *e, void *data);
static void combo_data(ListDataEvent *e, void *data);

/* true when a JList or JComboBox shows the model (the application's own listeners do not
 * count) */
static bool shown_by_a_view(ListModel *model) {
    for (int i = 0; i < model->listeners.n; i++) {
        NswRec *record = NSW_REC(&model->listeners, i);
        if (record->fn == (NswFn)list_data_changed || record->fn == (NswFn)combo_data) {
            return true;
        }
    }
    return false;
}

/* Ownership: a view adopts a model that no other view shows yet, and frees it when it is
 * destroyed if no other view still uses it (otherwise the next view becomes the owner).
 * A listener added by the application does not prevent the adoption: before, such a
 * model was never freed. */
static void model_adopt(ListModel *model, void *view) {
    if (!model->owner && !shown_by_a_view(model)) {
        model->owner = view;
    }
}
/* the owner is going away (its listener is already removed): the model passes to
 * another JList/JComboBox that shows it, or must be freed (true) if there is none */
static bool model_release(ListModel *model, void *view) {
    if (model->owner != view) {
        return false;
    }
    for (int i = 0; i < model->listeners.n; i++) {
        NswRec *record = NSW_REC(&model->listeners, i);
        if (record->fn == (NswFn)list_data_changed || record->fn == (NswFn)combo_data) {
            model->owner = record->data;
            return false;
        }
    }
    return true;
}

static int dlm_size(void *data) {
    return ((ListModel *)data)->items.n;
}
static const char *dlm_get(void *data, int i) {
    ListModel *model = data;
    if (i >= 0 && i < model->items.n) {
        return model->items.items[i];
    } else {
        return "";
    }
}

ListModel *listmodel_new_custom(const ListModelFns *fns, void *data) {
    ListModel *model = calloc(1, sizeof *model);
    if (!model) {
        nsw_fatal("out of memory");
    }
    model->fns = *fns;
    model->data = data;
    return model;
}
DefaultListModel *defaultlistmodel_new(void) {
    ListModel *model = calloc(1, sizeof *model);
    if (!model) {
        nsw_fatal("out of memory");
    }
    model->fns.get_size = dlm_size;
    model->fns.get_element_at = dlm_get;
    model->data = model;
    model->is_default = true;
    return model;
}
int listmodel_get_size(ListModel *model) {
    if (model && model->fns.get_size) {
        return model->fns.get_size(model->data);
    } else {
        return 0;
    }
}
const char *listmodel_get_element_at(ListModel *model, int i) {
    if (!model || i < 0 || i >= listmodel_get_size(model)) {
        return "";
    }
    const char *s = model->fns.get_element_at(model->data, i);
    if (s) {
        return s;
    } else {
        return "";
    }
}
void listmodel_add_list_data_listener(ListModel *model, ListDataListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&model->listeners, &r);
}
void listmodel_remove_list_data_listener(ListModel *model, ListDataListener l, void *data) {
    nsw_rec_remove_fn(&model->listeners, (NswFn)l, data);
}
static void fire(ListModel *model, int type, int a, int b) {
    ListDataEvent e = {
        .source = model,
        .type = type,
        .index0 = nsw_min(a, b),
        .index1 = nsw_max(a, b),
    };
    for (int i = 0; i < model->listeners.n; i++) {
        NswRec *r = NSW_REC(&model->listeners, i);
        ((ListDataListener)r->fn)(&e, r->data);
    }
    nsw_invalidate();
}
void listmodel_fire_contents_changed(ListModel *model, int a, int b) {
    fire(model, ListDataEvent_CONTENTS_CHANGED, a, b);
}
void listmodel_fire_interval_added(ListModel *model, int a, int b) {
    fire(model, ListDataEvent_INTERVAL_ADDED, a, b);
}
void listmodel_fire_interval_removed(ListModel *model, int a, int b) {
    fire(model, ListDataEvent_INTERVAL_REMOVED, a, b);
}
void listmodel_free(ListModel *model) {
    if (!model) {
        return;
    }
    /* a JList or JComboBox that still shows the model would free it again later */
    for (int i = 0; i < model->listeners.n; i++) {
        NswRec *record = NSW_REC(&model->listeners, i);
        if (record->fn == (NswFn)list_data_changed || record->fn == (NswFn)combo_data) {
            nsw_fatal("listmodel_free: a JList or JComboBox still shows this model "
                      "(it is freed together with the view)");
        }
    }
    if (model->is_default) {
        nsw_list_free_all(&model->items);
    }
    nsw_list_free_all(&model->listeners);
    free(model);
}

static ListModel *as_dlm(ListModel *model) {
    if (!model || !model->is_default) {
        nsw_fatal("expected a DefaultListModel");
    }
    return model;
}
void defaultlistmodel_add_element(DefaultListModel *m, const char *s) {
    as_dlm(m);
    nsw_list_add(&m->items, nsw_strdup(s));
    fire(m, ListDataEvent_INTERVAL_ADDED, m->items.n - 1, m->items.n - 1);
}
void defaultlistmodel_insert_element_at(DefaultListModel *m, const char *s, int i) {
    as_dlm(m);
    i = nsw_max(0, nsw_min(i, m->items.n));
    nsw_list_insert(&m->items, i, nsw_strdup(s));
    fire(m, ListDataEvent_INTERVAL_ADDED, i, i);
}
void defaultlistmodel_set_element_at(DefaultListModel *m, const char *s, int i) {
    as_dlm(m);
    if (i < 0 || i >= m->items.n) {
        return;
    }
    nsw_set_string((char **)&m->items.items[i], nsw_str_or(s, ""));
    fire(m, ListDataEvent_CONTENTS_CHANGED, i, i);
}
void defaultlistmodel_remove_element_at(DefaultListModel *m, int i) {
    as_dlm(m);
    if (i < 0 || i >= m->items.n) {
        return;
    }
    char *s = m->items.items[i];
    nsw_list_remove(&m->items, s);
    free(s);
    fire(m, ListDataEvent_INTERVAL_REMOVED, i, i);
}
int defaultlistmodel_index_of(DefaultListModel *m, const char *s) {
    as_dlm(m);
    for (int i = 0; i < m->items.n; i++) {
        if (!strcmp(m->items.items[i], s)) {
            return i;
        }
    }
    return -1;
}
bool defaultlistmodel_remove_element(DefaultListModel *m, const char *s) {
    int i = defaultlistmodel_index_of(m, s);
    if (i < 0) {
        return false;
    }
    defaultlistmodel_remove_element_at(m, i);
    return true;
}
void defaultlistmodel_clear(DefaultListModel *m) {
    as_dlm(m);
    int n = m->items.n;
    nsw_list_free_all(&m->items);
    if (n) {
        fire(m, ListDataEvent_INTERVAL_REMOVED, 0, n - 1);
    }
}

/* ======================= JList ======================= */
struct JList {
    JComponent base;
    ListModel *model;
    int mode;
    bool *sel;
    int nsel;
    int anchor;
    int lead;
    int visible_rows;
    int fixed_w;
    ListCellRenderer renderer;
    void *rdata;
    NswList sel_l;
    NswList action_l;
    wchar_t typed[32];
    int ntyped;
    long typed_time;
    bool click_action; /* JComboBox popup: a single click is enough */
};

static const ComponentClass jlist_class;
static JList *as_list(JList *list) {
    return nsw_cast(list, &jlist_class);
}

static int lsize(JList *list) {
    return listmodel_get_size(list->model);
}

static void sync_sel(JList *list) {
    int n = lsize(list);
    if (n == list->nsel) {
        return;
    }
    list->sel = realloc(list->sel, sizeof(bool) * (size_t)(n + 1));
    if (!list->sel) {
        nsw_fatal("out of memory");
    }
    for (int i = list->nsel; i < n; i++) {
        list->sel[i] = false;
    }
    list->nsel = n;
    if (list->lead >= n) {
        list->lead = n - 1;
    }
    if (list->anchor >= n) {
        list->anchor = n - 1;
    }
}

static void fire_sel(JList *list, int a, int b) {
    ListSelectionEvent e = {
        .source = list,
        .first_index = nsw_min(a, b),
        .last_index = nsw_max(a, b),
    };
    for (int i = 0; i < list->sel_l.n; i++) {
        NswRec *r = NSW_REC(&list->sel_l, i);
        ((ListSelectionListener)r->fn)(&e, r->data);
        if (list->base.magic != NSW_MAGIC) {
            return;
        }
    }
}

static void fire_list_action(JList *list) {
    ActionEvent e = {
        .source = list,
        .action_command = jlist_get_selected_value(list),
        .when = nsw_now_ms(),
    };
    for (int i = 0; i < list->action_l.n; i++) {
        NswRec *r = NSW_REC(&list->action_l, i);
        ((ActionListener)r->fn)(&e, r->data);
        if (list->base.magic != NSW_MAGIC) {
            return;
        }
    }
}

/* forgets the whole selection (used when a model event makes no sense) */
static void reset_selection(JList *list) {
    free(list->sel);
    list->sel = NULL;
    list->nsel = 0;
    list->lead = -1;
    list->anchor = -1;
    sync_sel(list);
}

static void list_data_changed(ListDataEvent *e, void *data) {
    JList *list = data;
    int n0 = list->nsel;
    /* The indices come from the model, maybe from the application (custom models). They
     * are checked before touching the selection array: a wrong event must never write
     * outside it. */
    bool added_ok = e->index0 >= 0 && e->index0 <= n0 && e->index1 >= e->index0;
    bool removed_ok = e->index0 >= 0 && e->index0 <= e->index1 && e->index1 < n0;
    if (e->type == ListDataEvent_INTERVAL_ADDED && !added_ok) {
        reset_selection(list);
    } else if (e->type == ListDataEvent_INTERVAL_REMOVED && !removed_ok) {
        reset_selection(list);
    } else if (e->type == ListDataEvent_INTERVAL_ADDED) {
        int k = e->index1 - e->index0 + 1;
        sync_sel(list);
        if (list->nsel == n0 + k) {
            memmove(&list->sel[e->index0 + k],
                    &list->sel[e->index0],
                    sizeof(bool) * (size_t)(n0 - e->index0));
            for (int i = e->index0; i <= e->index1; i++) {
                list->sel[i] = false;
            }
            if (list->lead >= e->index0) {
                list->lead += k;
            }
            if (list->anchor >= e->index0) {
                list->anchor += k;
            }
        }
    } else if (e->type == ListDataEvent_INTERVAL_REMOVED) {
        int k = e->index1 - e->index0 + 1;
        memmove(&list->sel[e->index0],
                &list->sel[e->index1 + 1],
                sizeof(bool) * (size_t)(n0 - e->index1 - 1));
        list->nsel = nsw_max(0, n0 - k);
        if (list->lead > e->index1) {
            list->lead -= k;
        } else if (list->lead >= e->index0) {
            list->lead = nsw_min(e->index0, list->nsel - 1);
        }
        if (list->anchor > e->index1) {
            list->anchor -= k;
        } else if (list->anchor >= e->index0) {
            list->anchor = list->lead;
        }
        sync_sel(list);
        fire_sel(list, e->index0, e->index1);
    } else {
        sync_sel(list);
    }
    nsw_invalidate();
}

static void attach_model(JList *l, ListModel *model) {
    if (l->model) {
        listmodel_remove_list_data_listener(l->model, list_data_changed, l);
        if (model_release(l->model, l)) {
            listmodel_free(l->model);
        }
    }
    if (!model) {
        model = defaultlistmodel_new();
        model->owner = l;
    }
    model_adopt(model, l);
    l->model = model;
    listmodel_add_list_data_listener(model, list_data_changed, l);
    free(l->sel);
    l->sel = NULL;
    l->nsel = 0;
    l->lead = -1;
    l->anchor = -1;
    sync_sel(l);
    nsw_invalidate();
}

static Dimension list_pref(JComponent *component) {
    JList *list = (JList *)component;
    int n = lsize(list);
    int w = list->fixed_w;
    if (w <= 0) {
        int lim = nsw_min(n, 2000);
        for (int i = 0; i < lim; i++) {
            w = nsw_max(w, nsw_string_width(listmodel_get_element_at(list->model, i)));
        }
        w += 2;
    }
    return dimension_make(nsw_max(w, 4), nsw_max(n, 1));
}
static Dimension list_vp(JComponent *component) {
    JList *list = (JList *)component;
    Dimension size = list_pref(component);
    size.height = nsw_max(1, list->visible_rows);
    return size;
}
static bool list_tracks(JComponent *component) {
    (void)component;
    return true;
}
static Dimension list_max(JComponent *component) {
    (void)component;
    return dimension_make(NSW_INFINITE, NSW_INFINITE);
}

static void default_render(Graphics *g,
                           JList *list,
                           const char *v,
                           int i,
                           bool sel,
                           bool focus,
                           int w,
                           void *data) {
    (void)list;
    (void)i;
    (void)data;
    if (sel) {
        g->bg = nsw_laf->selection_bg;
        g->fg = nsw_laf->selection_fg;
        g->style |= nsw_laf->selection_style;
    }
    if (focus && !sel) {
        g->style |= Font_UNDERLINE;
    }
    if (focus && sel && nsw_laf->selection_bg == Color_DEFAULT) {
        g->style |= Font_BOLD;
    }
    graphics_fill_rect(g, 0, 0, w, 1);
    graphics_draw_string(g, v, 1, 0);
}

static void list_paint(JComponent *component, Graphics *g) {
    JList *list = (JList *)component;
    sync_sel(list);
    bool focus = jcomponent_has_focus(component) || list->click_action;
    int n = lsize(list);
    int first = nsw_max(0, g->clip.y - g->oy);
    int last = nsw_min(n, g->clip.y + g->clip.height - g->oy);
    for (int i = first; i < last; i++) {
        Graphics rg = *g;
        rg.oy = g->oy + i;
        rg.clip.y = nsw_max(g->clip.y, rg.oy);
        rg.clip.height = nsw_min(g->clip.y + g->clip.height, rg.oy + 1) - rg.clip.y;
        if (rg.clip.height <= 0) {
            continue;
        }
        bool sel = list->sel[i];
        ListCellRenderer r = default_render;
        void *renderer_data = NULL;
        if (list->renderer) {
            r = list->renderer;
            renderer_data = list->rdata;
        }
        const char *value = listmodel_get_element_at(list->model, i);
        bool lead_focused = focus && i == list->lead;
        r(&rg, list, value, i, sel, lead_focused, component->bounds.width, renderer_data);
    }
}

static void clear_all(JList *list) {
    for (int i = 0; i < list->nsel; i++) {
        list->sel[i] = false;
    }
}

static void select_range(JList *list, int a, int b, bool keep) {
    sync_sel(list);
    if (list->nsel == 0) {
        return;
    }
    a = nsw_max(0, nsw_min(a, list->nsel - 1));
    b = nsw_max(0, nsw_min(b, list->nsel - 1));
    if (!keep || list->mode != ListSelectionModel_MULTIPLE_INTERVAL_SELECTION) {
        clear_all(list);
    }
    if (list->mode == ListSelectionModel_SINGLE_SELECTION) {
        a = b;
    }
    for (int i = nsw_min(a, b); i <= nsw_max(a, b); i++) {
        list->sel[i] = true;
    }
}

static void move_lead(JList *list, int idx, bool shift, bool ctrl) {
    sync_sel(list);
    int n = list->nsel;
    if (n == 0) {
        return;
    }
    idx = nsw_max(0, nsw_min(idx, n - 1));
    int old = list->lead;
    list->lead = idx;
    if (shift && list->mode != ListSelectionModel_SINGLE_SELECTION && list->anchor >= 0) {
        select_range(list, list->anchor, idx, false);
    } else if (!ctrl) {
        select_range(list, idx, idx, false);
        list->anchor = idx;
    }
    jlist_ensure_index_is_visible(list, idx);
    if (old < 0) {
        old = idx;
    }
    fire_sel(list, old, idx);
    nsw_invalidate();
}

static int page_size(JList *list) {
    JComponent *component = list->base.parent;
    if (component && nsw_is_viewport(component)) {
        return nsw_max(1, component->bounds.height - 1);
    } else {
        return nsw_max(1, list->visible_rows - 1);
    }
}

static void list_key(JComponent *component, KeyEvent *e) {
    JList *list = (JList *)component;
    bool shift = e->modifiers & InputEvent_SHIFT_DOWN_MASK;
    bool ctrl = e->modifiers & InputEvent_CTRL_DOWN_MASK;
    int n = lsize(list);
    int lead = list->lead;
    if (lead < 0) {
        lead = -1;
    }
    if (e->modifiers & InputEvent_ALT_DOWN_MASK) {
        return;
    }
    switch (e->key_code) {
        case VK_UP:
            if (lead < 0) {
                move_lead(list, 0, shift, ctrl);
            } else {
                move_lead(list, lead - 1, shift, ctrl);
            }
            break;
        case VK_DOWN:
            move_lead(list, lead + 1, shift, ctrl);
            break;
        case VK_HOME:
            move_lead(list, 0, shift, ctrl);
            break;
        case VK_END:
            move_lead(list, n - 1, shift, ctrl);
            break;
        case VK_PAGE_UP:
            move_lead(list, lead - page_size(list), shift, ctrl);
            break;
        case VK_PAGE_DOWN:
            move_lead(list, lead + page_size(list), shift, ctrl);
            break;
        case VK_SPACE:
            if (lead < 0) {
                return;
            }
            if (list->mode == ListSelectionModel_MULTIPLE_INTERVAL_SELECTION) {
                list->sel[lead] = !list->sel[lead];
            } else {
                select_range(list, lead, lead, false);
            }
            list->anchor = lead;
            fire_sel(list, lead, lead);
            break;
        case VK_ENTER:
            if (!list->action_l.n) {
                return;
            }
            fire_list_action(list);
            break;
        default:
            if (ctrl && e->key_code == 'A' &&
                list->mode == ListSelectionModel_MULTIPLE_INTERVAL_SELECTION) {
                select_range(list, 0, n - 1, false);
                fire_sel(list, 0, n - 1);
                break;
            }
            if (!ctrl && e->key_char != KeyEvent_CHAR_UNDEFINED && e->key_char > 32 && n > 0) {
                long now = nsw_now_ms();
                if (now - list->typed_time > 1000) {
                    list->ntyped = 0;
                }
                list->typed_time = now;
                if (list->ntyped < 31) {
                    list->typed[list->ntyped] = (wchar_t)towlower((wint_t)e->key_char);
                    list->ntyped++;
                }
                int start;
                if (list->ntyped == 1) {
                    start = lead + 1;
                } else {
                    start = nsw_max(lead, 0);
                }
                for (int k = 0; k < n; k++) {
                    int i = (start + k) % n;
                    int len;
                    wchar_t *w = nsw_utf8_to_wcs(listmodel_get_element_at(list->model, i), &len);
                    bool ok = len >= list->ntyped;
                    for (int j = 0; ok && j < list->ntyped; j++) {
                        if ((wchar_t)towlower((wint_t)w[j]) != list->typed[j]) {
                            ok = false;
                        }
                    }
                    free(w);
                    if (ok) {
                        move_lead(list, i, false, false);
                        break;
                    }
                }
                break;
            }
            return;
    }
    e->consumed = true;
}

static void list_mouse(JComponent *component, MouseEvent *e) {
    JList *list = (JList *)component;
    int i = e->y;
    if (e->id == MouseEvent_MOUSE_WHEEL || i < 0 || i >= lsize(list)) {
        return;
    }
    bool shift = e->modifiers & InputEvent_SHIFT_DOWN_MASK;
    bool ctrl = e->modifiers & InputEvent_CTRL_DOWN_MASK;
    if (e->id == MouseEvent_MOUSE_PRESSED && e->button == 1) {
        if (ctrl && list->mode == ListSelectionModel_MULTIPLE_INTERVAL_SELECTION) {
            sync_sel(list);
            list->sel[i] = !list->sel[i];
            list->lead = i;
            list->anchor = i;
            fire_sel(list, i, i);
        } else {
            move_lead(list, i, shift, false);
        }
        nsw_mouse_capture = component;
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_PRESSED && e->button == 3) {
        sync_sel(list);
        if (!list->sel[i]) {
            move_lead(list, i, false, false);
        }
    } else if (e->id == MouseEvent_MOUSE_DRAGGED) {
        if (list->mode != ListSelectionModel_SINGLE_SELECTION) {
            move_lead(list, i, true, false);
        } else {
            move_lead(list, i, false, false);
        }
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_RELEASED && list->click_action && e->button == 1) {
        e->consumed = true;
        fire_list_action(list);
    } else if (e->id == MouseEvent_MOUSE_CLICKED && e->click_count == 2 && !list->click_action) {
        e->consumed = true;
        fire_list_action(list);
    }
}

static void list_destroy(JComponent *component) {
    JList *list = (JList *)component;
    if (list->model) {
        listmodel_remove_list_data_listener(list->model, list_data_changed, list);
        if (model_release(list->model, list)) {
            listmodel_free(list->model);
        }
    }
    free(list->sel);
    nsw_list_free_all(&list->sel_l);
    nsw_list_free_all(&list->action_l);
}

static const ComponentClass jlist_class = {
    .name = "JList",
    .super = &nsw_jcomponent_class,
    .paint = list_paint,
    .preferred_size = list_pref,
    .maximum_size = list_max,
    .process_key = list_key,
    .process_mouse = list_mouse,
    .destroy = list_destroy,
    .viewport_size = list_vp,
    .tracks_width = list_tracks,
};

JList *jlist_new(ListModel *model) {
    JList *l = nsw_new_component(sizeof(JList), &jlist_class);
    l->base.focusable = true;
    l->base.opaque = true;
    l->mode = ListSelectionModel_MULTIPLE_INTERVAL_SELECTION;
    l->visible_rows = 8;
    l->lead = -1;
    l->anchor = -1;
    attach_model(l, model);
    return l;
}
JList *jlist_new_items(const char *items[], int n) {
    JList *list = jlist_new(NULL);
    for (int i = 0; i < n; i++) {
        defaultlistmodel_add_element(list->model, items[i]);
    }
    return list;
}
ListModel *jlist_get_model(JList *list) {
    return as_list(list)->model;
}
void jlist_set_model(JList *l, ListModel *model) {
    attach_model(as_list(l), model);
}
void jlist_set_selection_mode(JList *list, int m) {
    as_list(list)->mode = m;
}
void jlist_set_selected_index(JList *list, int i) {
    as_list(list);
    sync_sel(list);
    if (i < 0 || i >= list->nsel) {
        jlist_clear_selection(list);
        return;
    }
    int old = list->lead;
    select_range(list, i, i, false);
    list->lead = i;
    list->anchor = i;
    jlist_ensure_index_is_visible(list, i);
    if (old < 0) {
        old = i;
    }
    fire_sel(list, old, i);
}
int jlist_get_selected_index(JList *list) {
    as_list(list);
    sync_sel(list);
    for (int i = 0; i < list->nsel; i++) {
        if (list->sel[i]) {
            return i;
        }
    }
    return -1;
}
const char *jlist_get_selected_value(JList *list) {
    int i = jlist_get_selected_index(list);
    if (i < 0) {
        return NULL;
    } else {
        return listmodel_get_element_at(list->model, i);
    }
}
int jlist_get_selected_indices(JList *list, int *out, int max) {
    as_list(list);
    sync_sel(list);
    int k = 0;
    for (int i = 0; i < list->nsel; i++) {
        if (list->sel[i]) {
            if (k < max && out) {
                out[k] = i;
            }
            k++;
        }
    }
    return k;
}
bool jlist_is_selected_index(JList *list, int i) {
    as_list(list);
    sync_sel(list);
    return i >= 0 && i < list->nsel && list->sel[i];
}
void jlist_set_selection_interval(JList *list, int a, int b) {
    as_list(list);
    select_range(list, a, b, false);
    list->anchor = a;
    list->lead = b;
    fire_sel(list, a, b);
}
void jlist_add_selection_interval(JList *list, int a, int b) {
    as_list(list);
    select_range(list, a, b, true);
    list->anchor = a;
    list->lead = b;
    fire_sel(list, a, b);
}
void jlist_clear_selection(JList *list) {
    as_list(list);
    sync_sel(list);
    clear_all(list);
    fire_sel(list, 0, nsw_max(0, list->nsel - 1));
}
bool jlist_is_selection_empty(JList *list) {
    return jlist_get_selected_index(list) < 0;
}
void jlist_set_visible_row_count(JList *list, int r) {
    as_list(list)->visible_rows = r;
    nsw_invalidate();
}
void jlist_ensure_index_is_visible(JList *list, int i) {
    as_list(list);
    if (i >= 0) {
        jcomponent_scroll_rect_to_visible(list, rectangle_make(0, i, 1, 1));
    }
}
void jlist_set_cell_renderer(JList *list, ListCellRenderer r, void *data) {
    as_list(list)->renderer = r;
    list->rdata = data;
}
void jlist_set_fixed_cell_width(JList *list, int w) {
    as_list(list)->fixed_w = w;
    nsw_invalidate();
}
int jlist_location_to_index(JList *list, Point p) {
    as_list(list);
    if (p.y >= 0 && p.y < lsize(list)) {
        return p.y;
    } else {
        return -1;
    }
}
void jlist_add_list_selection_listener(JList *list, ListSelectionListener fn, void *data) {
    NswRec r = {
        .fn = (NswFn)fn,
        .data = data,
    };
    nsw_rec_add(&as_list(list)->sel_l, &r);
}
void jlist_add_action_listener(JList *list, ActionListener fn, void *data) {
    NswRec r = {
        .fn = (NswFn)fn,
        .data = data,
    };
    nsw_rec_add(&as_list(list)->action_l, &r);
}

/* ======================= JComboBox ======================= */
struct JComboBox {
    JComponent base;
    ListModel *model;
    int selected;
    bool editable;
    JTextField *editor;
    int max_rows;
    NswWindow *popup;
    JList *plist;
    NswList action_l;
    NswList item_l;
    void (*popup_hook)(void *); /* cell editor: an item was chosen in the popup */
    void *popup_hook_data;
};

static const ComponentClass jcombobox_class;
static JComboBox *as_combo(JComboBox *combo) {
    return nsw_cast(combo, &jcombobox_class);
}

static void combo_fire(JComboBox *c, int old) {
    if (old >= 0 && old != c->selected) {
        ItemEvent e = {
            .source = c,
            .item = (void *)listmodel_get_element_at(c->model, old),
            .state_change = ItemEvent_DESELECTED,
        };
        for (int i = 0; i < c->item_l.n; i++) {
            NswRec *r = NSW_REC(&c->item_l, i);
            ((ItemListener)r->fn)(&e, r->data);
        }
    }
    if (c->selected >= 0 && old != c->selected) {
        ItemEvent e = {
            .source = c,
            .item = (void *)listmodel_get_element_at(c->model, c->selected),
            .state_change = ItemEvent_SELECTED,
        };
        for (int i = 0; i < c->item_l.n; i++) {
            NswRec *r = NSW_REC(&c->item_l, i);
            ((ItemListener)r->fn)(&e, r->data);
        }
    }
    ActionEvent a = {
        .source = c,
        .action_command = "comboBoxChanged",
        .when = nsw_now_ms(),
    };
    for (int i = 0; i < c->action_l.n; i++) {
        NswRec *r = NSW_REC(&c->action_l, i);
        ((ActionListener)r->fn)(&a, r->data);
        if (c->base.magic != NSW_MAGIC) {
            return;
        }
    }
}

static void combo_select(JComboBox *combo, int idx, bool fire_always) {
    int n = listmodel_get_size(combo->model);
    if (idx >= n) {
        idx = n - 1;
    }
    if (idx < -1) {
        idx = -1;
    }
    int old = combo->selected;
    combo->selected = idx;
    if (combo->editor && idx >= 0) {
        jtextfield_set_text(combo->editor, listmodel_get_element_at(combo->model, idx));
    }
    if (old != idx || fire_always) {
        combo_fire(combo, old);
    }
    nsw_invalidate();
}

static void combo_data(ListDataEvent *e, void *data) {
    JComboBox *combo = data;
    int n = listmodel_get_size(combo->model);
    if (e->type == ListDataEvent_INTERVAL_REMOVED && combo->selected >= e->index0) {
        if (combo->selected <= e->index1) {
            if (n > 0) {
                combo_select(combo, nsw_min(e->index0, n - 1), false);
            } else {
                combo_select(combo, -1, false); /* the list is empty now */
            }
        } else {
            combo->selected -= e->index1 - e->index0 + 1;
        }
    } else if (e->type == ListDataEvent_INTERVAL_ADDED) {
        if (combo->selected >= e->index0) {
            combo->selected += e->index1 - e->index0 + 1;
        } else if (combo->selected < 0 && n > 0) {
            combo_select(combo, 0, false);
        }
    }
}

static Dimension combo_pref(JComponent *component) {
    JComboBox *combo = (JComboBox *)component;
    int w = 4;
    int n = listmodel_get_size(combo->model);
    for (int i = 0; i < n && i < 500; i++) {
        w = nsw_max(w, nsw_string_width(listmodel_get_element_at(combo->model, i)));
    }
    return dimension_make(w + 4, 1);
}

static void combo_paint(JComponent *component, Graphics *g) {
    JComboBox *combo = (JComboBox *)component;
    bool focus =
        jcomponent_has_focus(component) || (combo->editor && jcomponent_has_focus(combo->editor));
    int w = component->bounds.width;
    if (!combo->editable) {
        Graphics f = *g;
        if (focus) {
            f.bg = nsw_laf->field_focus_bg;
            f.fg = nsw_laf->field_focus_fg;
            f.style = nsw_laf->field_focus_style;
        } else {
            f.bg = nsw_laf->field_bg;
            f.fg = nsw_laf->field_fg;
            f.style = nsw_laf->field_style;
        }
        if (!component->enabled) {
            f.fg = nsw_disabled_foreground(f.bg);
        }
        graphics_fill_rect(&f, 0, 0, w - 2, 1);
        if (combo->selected >= 0) {
            Graphics t = f;
            t.clip.width = nsw_min(t.clip.width, nsw_max(0, g->ox + w - 2 - t.clip.x));
            graphics_draw_string(&t, listmodel_get_element_at(combo->model, combo->selected), 1, 0);
        }
    }
    Graphics b = *g;
    if (focus) {
        b.bg = nsw_laf->button_focus_bg;
    } else {
        b.bg = nsw_laf->button_bg;
    }
    if (focus) {
        b.fg = nsw_laf->button_focus_fg;
    } else {
        b.fg = nsw_laf->button_fg;
    }
    if (focus) {
        b.style = nsw_laf->button_focus_style;
    } else {
        b.style = nsw_laf->button_style;
    }
    graphics_fill_rect(&b, w - 2, 0, 2, 1);
    graphics_draw_char(&b, nsw_glyph(L'▼', L'v'), w - 2, 0);
}

static void combo_do_layout(JComponent *component) {
    JComboBox *combo = (JComboBox *)component;
    if (combo->editor) {
        ((JComponent *)combo->editor)->bounds =
            rectangle_make(0, 0, nsw_max(1, component->bounds.width - 2), 1);
    }
}

static void popup_action(ActionEvent *e, void *data) {
    JComboBox *combo = data;
    int i = jlist_get_selected_index(combo->plist);
    jcombobox_hide_popup(combo);
    if (i >= 0) {
        combo_select(combo, i, true);
    }
    if (combo->base.magic != NSW_MAGIC) {
        return;
    }
    if (combo->editor != NULL) {
        jcomponent_request_focus(combo->editor);
    } else {
        jcomponent_request_focus(combo);
    }
    if (i >= 0 && combo->popup_hook) {
        combo->popup_hook(combo->popup_hook_data);
    }
}
void nsw_combo_set_popup_hook(JComboBox *combo, void (*fn)(void *), void *data) {
    as_combo(combo);
    combo->popup_hook = fn;
    combo->popup_hook_data = data;
}

static void popup_closed(NswWindow *window, void *data) {
    JComboBox *combo = data;
    (void)window;
    if (combo->popup == window) {
        combo->popup = NULL;
        combo->plist = NULL;
        swingutilities_invoke_later((void (*)(void *))jframe_dispose, window);
    }
}

void jcombobox_show_popup(JComboBox *combo) {
    as_combo(combo);
    if (combo->popup || !combo->base.enabled) {
        return;
    }
    NswWindow *window = nsw_popup_new();
    JList *list = jlist_new(combo->model);
    list->click_action = true;
    jlist_set_selection_mode(list, ListSelectionModel_SINGLE_SELECTION);
    int n = listmodel_get_size(combo->model);
    jlist_set_visible_row_count(list, nsw_max(1, nsw_min(n, combo->max_rows)));
    jlist_add_action_listener(list, popup_action, combo);
    JScrollPane *scroll_pane = jscrollpane_new(list);
    jcomponent_set_background(window, nsw_laf->field_bg);
    jcomponent_set_foreground(window, nsw_laf->field_fg);
    jframe_add_with_constraints(window, scroll_pane, BorderLayout_CENTER);
    combo->popup = window;
    combo->plist = list;
    window->on_close = popup_closed;
    window->on_close_data = combo;
    Point o = nsw_abs_location(&combo->base);
    window->base.bounds.width = combo->base.bounds.width;
    window->size_set = true;
    nsw_popup_show(window, &combo->base, o.x, o.y + 1);
    if (combo->selected >= 0) {
        jlist_set_selected_index(list, combo->selected);
    }
    nsw_set_focus(window, &list->base);
}
void jcombobox_hide_popup(JComboBox *combo) {
    as_combo(combo);
    if (combo->popup) {
        jframe_set_visible(combo->popup, false);
    }
}

static void combo_key(JComponent *component, KeyEvent *e) {
    JComboBox *combo = (JComboBox *)component;
    bool alt = e->modifiers & InputEvent_ALT_DOWN_MASK;
    int n = listmodel_get_size(combo->model);
    if ((alt && e->key_code == VK_DOWN) || e->key_code == VK_F4 ||
        (!combo->editable && e->key_code == VK_SPACE)) {
        jcombobox_show_popup(combo);
        e->consumed = true;
    } else if (e->modifiers == 0 && e->key_code == VK_DOWN && n > 0) {
        combo_select(combo, nsw_min(n - 1, combo->selected + 1), false);
        e->consumed = true;
    } else if (e->modifiers == 0 && e->key_code == VK_UP && n > 0) {
        combo_select(combo, nsw_max(0, combo->selected - 1), false);
        e->consumed = true;
    } else if (!combo->editable && e->modifiers == 0 && e->key_code == VK_HOME && n > 0) {
        combo_select(combo, 0, false);
        e->consumed = true;
    } else if (!combo->editable && e->modifiers == 0 && e->key_code == VK_END && n > 0) {
        combo_select(combo, n - 1, false);
        e->consumed = true;
    } else if (!combo->editable && !alt && !(e->modifiers & InputEvent_CTRL_DOWN_MASK) &&
               e->key_char != KeyEvent_CHAR_UNDEFINED && e->key_char > 32) {
        for (int k = 1; k <= n; k++) {
            int i = (combo->selected + k) % n;
            int len;
            wchar_t *w = nsw_utf8_to_wcs(listmodel_get_element_at(combo->model, i), &len);
            bool ok = len > 0 && towlower(w[0]) == towlower(e->key_char);
            free(w);
            if (ok) {
                combo_select(combo, i, false);
                break;
            }
        }
        e->consumed = true;
    }
}

static void combo_mouse(JComponent *component, MouseEvent *e) {
    JComboBox *combo = (JComboBox *)component;
    if (e->id == MouseEvent_MOUSE_PRESSED && e->button == 1) {
        if (combo->editable && e->x < component->bounds.width - 2) {
            return;
        }
        e->consumed = true;
        if (combo->popup) {
            jcombobox_hide_popup(combo);
        } else {
            jcombobox_show_popup(combo);
        }
    } else if (e->id == MouseEvent_MOUSE_WHEEL && !combo->popup) {
        int n = listmodel_get_size(combo->model);
        if (n) {
            combo_select(combo,
                         nsw_max(0, nsw_min(n - 1, combo->selected + e->wheel_rotation)),
                         false);
        }
        e->consumed = true;
    }
}

/* runs after the popup list (destroyed with invokeLater too) stopped listening */
static void free_model_later(void *p) {
    ListModel *model = p;
    void *combo = model->owner;
    if (model_release(model, combo)) {
        listmodel_free(model);
    }
}

static void combo_destroy(JComponent *component) {
    JComboBox *combo = (JComboBox *)component;
    if (combo->popup) {
        combo->popup->on_close = NULL;
        jframe_set_visible(combo->popup, false);
        jcomponent_destroy(combo->popup);
    }
    listmodel_remove_list_data_listener(combo->model, combo_data, combo);
    /* the list of a popup that was just closed is destroyed later (invokeLater) and
     * still listens to this model: the model is freed after it */
    if (combo->model->owner == combo) {
        swingutilities_invoke_later(free_model_later, combo->model);
    }
    nsw_list_free_all(&combo->action_l);
    nsw_list_free_all(&combo->item_l);
}

static const ComponentClass jcombobox_class = {
    .name = "JComboBox",
    .super = &nsw_jcomponent_class,
    .paint = combo_paint,
    .preferred_size = combo_pref,
    .do_layout = combo_do_layout,
    .process_key = combo_key,
    .process_mouse = combo_mouse,
    .destroy = combo_destroy,
};

JComboBox *jcombobox_new(ListModel *model) {
    JComboBox *combo = nsw_new_component(sizeof(JComboBox), &jcombobox_class);
    combo->base.focusable = true;
    combo->max_rows = 8;
    combo->selected = -1;
    if (!model) {
        model = defaultlistmodel_new();
        model->owner = combo;
    }
    model_adopt(model, combo);
    combo->model = model;
    listmodel_add_list_data_listener(model, combo_data, combo);
    if (listmodel_get_size(model) > 0) {
        combo->selected = 0;
    }
    return combo;
}
JComboBox *jcombobox_new_items(const char *items[], int n) {
    JComboBox *combo = jcombobox_new(NULL);
    for (int i = 0; i < n; i++) {
        defaultlistmodel_add_element(combo->model, items[i]);
    }
    if (n > 0) {
        combo->selected = 0;
    } else {
        combo->selected = -1;
    }
    return combo;
}
void jcombobox_add_item(JComboBox *combo, const char *s) {
    defaultlistmodel_add_element(as_combo(combo)->model, s);
}
void jcombobox_insert_item_at(JComboBox *combo, const char *s, int i) {
    defaultlistmodel_insert_element_at(as_combo(combo)->model, s, i);
}
void jcombobox_remove_item_at(JComboBox *combo, int i) {
    defaultlistmodel_remove_element_at(as_combo(combo)->model, i);
}
void jcombobox_remove_all_items(JComboBox *combo) {
    defaultlistmodel_clear(as_combo(combo)->model);
    combo->selected = -1;
}
int jcombobox_get_item_count(JComboBox *combo) {
    return listmodel_get_size(as_combo(combo)->model);
}
const char *jcombobox_get_item_at(JComboBox *combo, int i) {
    return listmodel_get_element_at(as_combo(combo)->model, i);
}
void jcombobox_set_selected_index(JComboBox *combo, int i) {
    combo_select(as_combo(combo), i, false);
}
int jcombobox_get_selected_index(JComboBox *combo) {
    return as_combo(combo)->selected;
}
const char *jcombobox_get_selected_item(JComboBox *combo) {
    as_combo(combo);
    if (combo->editor) {
        return jtextfield_get_text(combo->editor);
    }
    if (combo->selected >= 0) {
        return listmodel_get_element_at(combo->model, combo->selected);
    } else {
        return NULL;
    }
}
void jcombobox_set_selected_item(JComboBox *combo, const char *s) {
    as_combo(combo);
    int n = listmodel_get_size(combo->model);
    for (int i = 0; i < n; i++) {
        if (!strcmp(listmodel_get_element_at(combo->model, i), s)) {
            combo_select(combo, i, false);
            return;
        }
    }
    if (combo->editor) {
        jtextfield_set_text(combo->editor, s);
    }
}
static void editor_action(ActionEvent *e, void *data) {
    (void)e;
    JComboBox *combo = data;
    combo_fire(combo, combo->selected);
}
void jcombobox_set_editable(JComboBox *combo, bool ed) {
    as_combo(combo);
    if (combo->editable == ed) {
        return;
    }
    combo->editable = ed;
    if (ed) {
        combo->editor = jtextfield_new(0);
        if (combo->selected >= 0) {
            jtextfield_set_text(combo->editor,
                                listmodel_get_element_at(combo->model, combo->selected));
        }
        jtextfield_add_action_listener(combo->editor, editor_action, combo);
        jcontainer_add(combo, combo->editor);
        combo->base.focusable = false;
    } else if (combo->editor) {
        jcomponent_destroy(combo->editor);
        combo->editor = NULL;
        combo->base.focusable = true;
    }
    nsw_invalidate();
}
void jcombobox_set_maximum_row_count(JComboBox *combo, int r) {
    as_combo(combo)->max_rows = nsw_max(1, r);
}
ListModel *jcombobox_get_model(JComboBox *combo) {
    return as_combo(combo)->model;
}
void jcombobox_add_action_listener(JComboBox *c, ActionListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_combo(c)->action_l, &r);
}
void jcombobox_add_item_listener(JComboBox *c, ItemListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_combo(c)->item_l, &r);
}
