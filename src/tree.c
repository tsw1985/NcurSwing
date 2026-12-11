/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* JTree, TreeModel (custom and DefaultTreeModel) and DefaultMutableTreeNode. */
#include "nsw_internal.h"
#include <wctype.h>

/* ======================= DefaultMutableTreeNode ======================= */
struct DefaultMutableTreeNode {
    char *text;
    void *user;
    bool allows_children;
    DefaultMutableTreeNode *parent;
    NswList children;
};

DefaultMutableTreeNode *defaultmutabletreenode_new_data(const char *text, void *user, bool allows) {
    DefaultMutableTreeNode *node = calloc(1, sizeof *node);
    if (!node) {
        nsw_fatal("out of memory");
    }
    node->text = nsw_strdup(nsw_str_or(text, ""));
    node->user = user;
    node->allows_children = allows;
    return node;
}
DefaultMutableTreeNode *defaultmutabletreenode_new(const char *text) {
    return defaultmutabletreenode_new_data(text, NULL, true);
}
void defaultmutabletreenode_insert(DefaultMutableTreeNode *node,
                                   DefaultMutableTreeNode *c,
                                   int index) {
    if (!node || !c) {
        return;
    }
    if (!node->allows_children) {
        nsw_fatal("DefaultMutableTreeNode: node '%s' does not allow children", node->text);
    }
    if (c->parent) {
        defaultmutabletreenode_remove_from_parent(c);
    }
    if (index < 0 || index > node->children.n) {
        index = node->children.n;
    }
    nsw_list_insert(&node->children, index, c);
    c->parent = node;
}
void defaultmutabletreenode_add(DefaultMutableTreeNode *node, DefaultMutableTreeNode *c) {
    defaultmutabletreenode_insert(node, c, -1);
}
void defaultmutabletreenode_remove(DefaultMutableTreeNode *node, int index) {
    if (!node || index < 0 || index >= node->children.n) {
        return;
    }
    DefaultMutableTreeNode *c = node->children.items[index];
    nsw_list_remove(&node->children, c);
    c->parent = NULL;
}
void defaultmutabletreenode_remove_from_parent(DefaultMutableTreeNode *node) {
    if (!node || !node->parent) {
        return;
    }
    nsw_list_remove(&node->parent->children, node);
    node->parent = NULL;
}
int defaultmutabletreenode_get_child_count(DefaultMutableTreeNode *node) {
    if (node) {
        return node->children.n;
    } else {
        return 0;
    }
}
DefaultMutableTreeNode *defaultmutabletreenode_get_child_at(DefaultMutableTreeNode *node, int i) {
    if (node && i >= 0 && i < node->children.n) {
        return node->children.items[i];
    } else {
        return NULL;
    }
}
DefaultMutableTreeNode *defaultmutabletreenode_get_parent(DefaultMutableTreeNode *node) {
    if (node) {
        return node->parent;
    } else {
        return NULL;
    }
}
int defaultmutabletreenode_get_index(DefaultMutableTreeNode *node, DefaultMutableTreeNode *c) {
    if (node) {
        return nsw_list_index(&node->children, c);
    } else {
        return -1;
    }
}
bool defaultmutabletreenode_is_leaf(DefaultMutableTreeNode *node) {
    return !node || node->children.n == 0;
}
void defaultmutabletreenode_set_allows_children(DefaultMutableTreeNode *node, bool b) {
    if (node) {
        node->allows_children = b;
    }
}
const char *defaultmutabletreenode_to_string(DefaultMutableTreeNode *node) {
    if (node) {
        return node->text;
    } else {
        return "";
    }
}
void defaultmutabletreenode_set_text(DefaultMutableTreeNode *node, const char *t) {
    if (node) {
        nsw_set_string(&node->text, nsw_str_or(t, ""));
    }
}
void *defaultmutabletreenode_get_user_object(DefaultMutableTreeNode *node) {
    if (node) {
        return node->user;
    } else {
        return NULL;
    }
}
void defaultmutabletreenode_set_user_object(DefaultMutableTreeNode *node, void *o) {
    if (node) {
        node->user = o;
    }
}
int defaultmutabletreenode_get_level(DefaultMutableTreeNode *node) {
    int l = 0;
    while (node && node->parent) {
        l++;
        node = node->parent;
    }
    return l;
}
void defaultmutabletreenode_free(DefaultMutableTreeNode *node) {
    if (!node) {
        return;
    }
    defaultmutabletreenode_remove_from_parent(node);
    for (int i = 0; i < node->children.n; i++) {
        DefaultMutableTreeNode *c = node->children.items[i];
        c->parent = NULL;
        defaultmutabletreenode_free(c);
    }
    free(node->children.items);
    free(node->text);
    free(node);
}

/* ======================= TreeModel ======================= */
struct TreeModel {
    TreeModelFns fns;
    void *data;
    bool is_default;
    NswList trees;
    void *owner;
};

static void *dm_root(void *data) {
    return data;
}
static int dm_count(void *data, void *n) {
    (void)data;
    return defaultmutabletreenode_get_child_count(n);
}
static void *dm_child(void *data, void *n, int i) {
    (void)data;
    return defaultmutabletreenode_get_child_at(n, i);
}
static bool dm_leaf(void *data, void *n) {
    (void)data;
    DefaultMutableTreeNode *node = n;
    return node->children.n == 0;
}
static const char *dm_str(void *data, void *n) {
    (void)data;
    return defaultmutabletreenode_to_string(n);
}

TreeModel *treemodel_new_custom(const TreeModelFns *fns, void *data) {
    TreeModel *model = calloc(1, sizeof *model);
    if (!model) {
        nsw_fatal("out of memory");
    }
    model->fns = *fns;
    model->data = data;
    return model;
}
DefaultTreeModel *defaulttreemodel_new(DefaultMutableTreeNode *root) {
    static const TreeModelFns f = {
        .get_root = dm_root,
        .get_child_count = dm_count,
        .get_child = dm_child,
        .is_leaf = dm_leaf,
        .to_string = dm_str,
    };
    TreeModel *model = treemodel_new_custom(&f, root);
    model->is_default = true;
    return model;
}
void *treemodel_get_root(TreeModel *model) {
    return model->fns.get_root(model->data);
}
static void tree_model_destroy(TreeModel *model) {
    if (model->is_default) {
        defaultmutabletreenode_free(model->data); /* the model owns its nodes */
    }
    free(model->trees.items);
    free(model);
}

void treemodel_free(TreeModel *model) {
    if (model == NULL) {
        return;
    }
    if (model->trees.n > 0) {
        nsw_fatal("treemodel_free: a JTree still shows this model "
                  "(it is freed together with the tree)");
    }
    tree_model_destroy(model);
}

static int tm_count(TreeModel *model, void *n) {
    return model->fns.get_child_count(model->data, n);
}
static void *tm_child(TreeModel *model, void *n, int i) {
    return model->fns.get_child(model->data, n, i);
}
static bool tm_leaf(TreeModel *model, void *n) {
    if (model->fns.is_leaf) {
        return model->fns.is_leaf(model->data, n);
    }
    return tm_count(model, n) == 0;
}
static const char *tm_str(TreeModel *model, void *n) {
    const char *s;
    if (model->fns.to_string) {
        s = model->fns.to_string(model->data, n);
    } else {
        s = NULL;
    }
    if (s) {
        return s;
    } else {
        return "";
    }
}

/* ======================= JTree ======================= */
typedef struct Row {
    void *node;
    int depth;
    unsigned long long last_mask;
    bool leaf;
    bool expanded;
} Row;
struct JTree {
    JComponent base;
    TreeModel *model;
    bool root_visible;
    bool root_handles;
    NswList expanded; /* expanded nodes */
    void *selected;
    Row *rows;
    int nrows;
    int cap;
    bool dirty;
    int visible_rows;
    NswList sel_l;
    NswList exp_l;
    NswList action_l;
    char typeahead[32];
    long typeahead_time;
    /* editing (0.4.0) */
    bool editable;
    CellEditor *cell_ed; /* NULL = text field */
    CellEditor *text_ed;
    JComponent *editor;
    CellEditor *cur_ed;
    void *edit_node;
    NswEditHost host;
};
static const ComponentClass jtree_class;
static JTree *as_tree(JTree *tree) {
    return nsw_cast(tree, &jtree_class);
}

static bool is_exp(JTree *tree, void *n) {
    return nsw_list_index(&tree->expanded, n) >= 0;
}

static void add_row(JTree *tree, void *node, int depth, unsigned long long mask) {
    if (tree->nrows == tree->cap) {
        if (tree->cap) {
            tree->cap = tree->cap * 2;
        } else {
            tree->cap = 64;
        }
        tree->rows = realloc(tree->rows, (size_t)tree->cap * sizeof(Row));
        if (!tree->rows) {
            nsw_fatal("out of memory");
        }
    }
    Row *row_info = &tree->rows[tree->nrows];
    tree->nrows++;
    row_info->node = node;
    row_info->depth = depth;
    row_info->last_mask = mask;
    row_info->leaf = tm_leaf(tree->model, node);
    row_info->expanded = !row_info->leaf && is_exp(tree, node);
}
static void walk(JTree *tree, void *node, int depth, unsigned long long mask) {
    int n = tm_count(tree->model, node);
    for (int i = 0; i < n; i++) {
        void *ch = tm_child(tree->model, node, i);
        unsigned long long m = mask;
        if (i == n - 1 && depth < 64) {
            m |= 1ULL << depth;
        }
        add_row(tree, ch, depth, m);
        if (!tm_leaf(tree->model, ch) && is_exp(tree, ch)) {
            walk(tree, ch, depth + 1, m);
        }
    }
}
static void rebuild(JTree *tree) {
    tree->nrows = 0;
    void *root;
    if (tree->model) {
        root = treemodel_get_root(tree->model);
    } else {
        root = NULL;
    }
    if (!root) {
        return;
    }
    if (tree->root_visible) {
        add_row(tree, root, 0, 1);
        if (is_exp(tree, root)) {
            walk(tree, root, 1, 1);
        }
    } else {
        if (!is_exp(tree, root)) {
            nsw_list_add(&tree->expanded, root);
        }
        walk(tree, root, 0, 0);
    }
}
static void ensure_rows(JTree *tree) {
    rebuild(tree);
}

static int row_of(JTree *tree, void *node) {
    for (int i = 0; i < tree->nrows; i++) {
        if (tree->rows[i].node == node) {
            return i;
        }
    }
    return -1;
}

/* effective depth (with the root hidden, the first level counts as 1) */
static int eff_depth(JTree *tree, const Row *row_info) {
    if (tree->root_visible) {
        return row_info->depth;
    } else {
        return row_info->depth + 1;
    }
}
static bool level_last(JTree *tree, const Row *row_info, int lv_eff) {
    int bit;
    if (tree->root_visible) {
        bit = lv_eff;
    } else {
        bit = lv_eff - 1;
    }
    return bit >= 0 && bit < 64 && ((row_info->last_mask >> bit) & 1ULL);
}
/* prefix columns of a row */
static int prefix_width(JTree *tree, const Row *row_info) {
    int e = eff_depth(tree, row_info);
    if (e == 0) {
        if (tree->root_handles) {
            return 2;
        } else {
            return 0;
        }
    }
    return (e - 1) * 4 + 4;
}

static Dimension tree_pref(JComponent *component) {
    JTree *t = (JTree *)component;
    ensure_rows(t);
    int w = 1;
    for (int i = 0; i < t->nrows; i++) {
        int n;
        wchar_t *ws = nsw_utf8_to_wcs(tm_str(t->model, t->rows[i].node), &n);
        w = nsw_max(w, prefix_width(t, &t->rows[i]) + nsw_wcs_width(ws, n) + 1);
        free(ws);
    }
    return dimension_make(w, nsw_max(1, t->nrows));
}
static Dimension tree_vp(JComponent *component) {
    JTree *t = (JTree *)component;
    Dimension size = tree_pref(component);
    size.height = t->visible_rows;
    return size;
}
static bool tree_tracks(JComponent *component) {
    JComponent *p = component->parent;
    return p && nsw_is_viewport(p) && p->bounds.width >= tree_pref(component).width;
}
static Dimension tree_max(JComponent *component) {
    (void)component;
    return dimension_make(NSW_INFINITE, NSW_INFINITE);
}

static void tree_paint(JComponent *component, Graphics *g) {
    JTree *t = (JTree *)component;
    ensure_rows(t);
    bool focus = jcomponent_has_focus(component);
    /* only rows inside the clip are painted */
    int first = nsw_max(0, g->clip.y - g->oy);
    int last = nsw_min(t->nrows, g->clip.y + g->clip.height - g->oy);
    for (int i = first; i < last; i++) {
        Row *row_info = &t->rows[i];
        Graphics gl = *g;
        gl.fg = nsw_laf->border_fg;
        int e = eff_depth(t, row_info);
        int x = 0;
        Graphics gh = gl;
        if (!row_info->leaf) {
            gh.fg = nsw_effective_fg(component);
            gh.style |= Font_BOLD;
        }
        wchar_t handle;
        if (row_info->leaf) {
            handle = nsw_glyph(L'─', '-');
        } else if (row_info->expanded) {
            handle = nsw_glyph(L'▾', '-');
        } else {
            handle = nsw_glyph(L'▸', '+');
        }
        if (e == 0) {
            if (t->root_handles) {
                if (row_info->leaf) {
                    graphics_draw_char(&gh, L' ', 0, i);
                } else {
                    graphics_draw_char(&gh, handle, 0, i);
                }
            }
        } else {
            for (int lv = 1; lv < e; lv++) {
                if (!level_last(t, row_info, lv)) {
                    graphics_draw_char(&gl, nsw_glyph(L'│', '|'), x, i);
                }
                x += 4;
            }
            if (level_last(t, row_info, e)) {
                graphics_draw_char(&gl, nsw_glyph(L'└', '`'), x, i); /* last child */
            } else {
                graphics_draw_char(&gl, nsw_glyph(L'├', '|'), x, i);
            }
            graphics_draw_char(&gl, nsw_glyph(L'─', '-'), x + 1, i);
            if (row_info->leaf) {
                graphics_draw_char(&gl, handle, x + 2, i);
            } else {
                graphics_draw_char(&gh, handle, x + 2, i);
            }
        }
        x = prefix_width(t, row_info);
        Graphics gt = *g;
        bool sel = row_info->node == t->selected;
        int tw = component->bounds.width - x;
        if (sel) {
            if (focus) {
                gt.bg = nsw_laf->selection_bg;
            } else {
                gt.bg = nsw_laf->field_bg;
            }
            if (focus) {
                gt.fg = nsw_laf->selection_fg;
            } else {
                gt.fg = nsw_effective_fg(component);
            }
            if (focus) {
                gt.style |= nsw_laf->selection_style;
            } else {
                gt.style |= Font_REVERSE;
            }
            if (focus && nsw_laf->selection_bg == Color_DEFAULT) {
                gt.style |= Font_REVERSE | Font_BOLD;
            }
            int n;
            wchar_t *ws = nsw_utf8_to_wcs(tm_str(t->model, row_info->node), &n);
            tw = nsw_min(tw, nsw_wcs_width(ws, n) + 1);
            free(ws);
            graphics_fill_rect(&gt, x, i, tw, 1);
        }
        graphics_draw_string(&gt, tm_str(t->model, row_info->node), x, i);
    }
}

static void fire_sel(JTree *t, void *old) {
    TreeSelectionEvent e = {
        .source = t,
        .old_node = old,
        .new_node = t->selected,
    };
    for (int i = 0; i < t->sel_l.n; i++) {
        NswRec *r = NSW_REC(&t->sel_l, i);
        ((TreeSelectionListener)r->fn)(&e, r->data);
    }
}
static void fire_exp(JTree *t, void *node, bool exp) {
    TreeExpansionEvent e = {
        .source = t,
        .node = node,
        .expanded = exp,
    };
    for (int i = 0; i < t->exp_l.n; i++) {
        NswRec *r = NSW_REC(&t->exp_l, i);
        ((TreeExpansionListener)r->fn)(&e, r->data);
    }
}
static void fire_action(JTree *t) {
    ActionEvent e = {0};
    e.source = t;
    e.action_command = "";
    if (t->selected != NULL) {
        e.action_command = tm_str(t->model, t->selected);
    }
    for (int i = 0; i < t->action_l.n; i++) {
        NswRec *r = NSW_REC(&t->action_l, i);
        ((ActionListener)r->fn)(&e, r->data);
    }
}

static void select_row(JTree *tree, int i) {
    ensure_rows(tree);
    if (!tree->nrows) {
        return;
    }
    i = nsw_max(0, nsw_min(i, tree->nrows - 1));
    jtree_set_selected_node(tree, tree->rows[i].node);
}

static void toggle(JTree *tree, void *node) {
    if (jtree_is_expanded(tree, node)) {
        jtree_collapse_node(tree, node);
    } else {
        jtree_expand_node(tree, node);
    }
}

static int page_rows(JTree *t) {
    JComponent *component = t->base.parent;
    if (component && nsw_is_viewport(component)) {
        return nsw_max(1, component->bounds.height - 1);
    } else {
        return 10;
    }
}

static void tree_key(JComponent *component, KeyEvent *e) {
    JTree *t = (JTree *)component;
    if (t->editor) {
        return; /* keys of the editor stay there */
    }
    ensure_rows(t);
    if (!t->nrows) {
        return;
    }
    int cur = row_of(t, t->selected);
    Row *row_info;
    if (cur >= 0) {
        row_info = &t->rows[cur];
    } else {
        row_info = NULL;
    }
    switch (e->key_code) {
        case VK_UP:
            if (cur < 0) {
                select_row(t, 0);
            } else {
                select_row(t, cur - 1);
            }
            break;
        case VK_DOWN:
            select_row(t, cur + 1);
            break;
        case VK_HOME:
            select_row(t, 0);
            break;
        case VK_END:
            select_row(t, t->nrows - 1);
            break;
        case VK_PAGE_UP:
            select_row(t, cur - page_rows(t));
            break;
        case VK_PAGE_DOWN:
            select_row(t, cur + page_rows(t));
            break;
        case VK_RIGHT:
            if (!row_info) {
                select_row(t, 0);
                break;
            }
            if (!row_info->leaf && !row_info->expanded) {
                jtree_expand_node(t, row_info->node);
            } else if (!row_info->leaf && cur + 1 < t->nrows &&
                       t->rows[cur + 1].depth > row_info->depth) {
                select_row(t, cur + 1);
            }
            break;
        case VK_LEFT:
            if (!row_info) {
                break;
            }
            if (!row_info->leaf && row_info->expanded &&
                !(row_info->depth == 0 && !t->root_visible && false)) {
                jtree_collapse_node(t, row_info->node);
                break;
            }
            for (int i = cur - 1; i >= 0; i--) {
                if (t->rows[i].depth < row_info->depth) {
                    select_row(t, i);
                    break;
                }
            }
            break;
        case VK_ENTER:
            if (!row_info) {
                return;
            }
            if (t->action_l.n) {
                fire_action(t);
            } else if (!row_info->leaf) {
                toggle(t, row_info->node);
            } else {
                return;
            }
            break;
        case VK_SPACE:
            if (row_info && !row_info->leaf) {
                toggle(t, row_info->node);
            } else {
                return;
            }
            break;
        case VK_F2:
            if (!row_info || !t->editable || !jtree_start_editing_at_node(t, row_info->node)) {
                return;
            }
            break;
        default:
            if (e->key_char != KeyEvent_CHAR_UNDEFINED && e->key_char > ' ' &&
                !(e->modifiers & (InputEvent_CTRL_DOWN_MASK | InputEvent_ALT_DOWN_MASK))) {
                long now = nsw_now_ms();
                size_t len = strlen(t->typeahead);
                if (now - t->typeahead_time > 1000) {
                    len = 0;
                }
                t->typeahead_time = now;
                if (len < sizeof t->typeahead - 1) {
                    t->typeahead[len] = (char)towlower(e->key_char);
                    t->typeahead[len + 1] = 0;
                }
                int start;
                if (len == 0) {
                    start = cur + 1;
                } else {
                    start = nsw_max(cur, 0);
                }
                for (int k = 0; k < t->nrows; k++) {
                    int i = (start + k) % t->nrows;
                    const char *s = tm_str(t->model, t->rows[i].node);
                    if (strncasecmp(s, t->typeahead, strlen(t->typeahead)) == 0) {
                        select_row(t, i);
                        break;
                    }
                }
                break;
            }
            return;
    }
    e->consumed = true;
}

static void tree_mouse(JComponent *component, MouseEvent *e) {
    JTree *t = (JTree *)component;
    ensure_rows(t);
    if (t->editor && e->id == MouseEvent_MOUSE_PRESSED) {
        jtree_stop_editing(t);
    }
    if (e->id == MouseEvent_MOUSE_PRESSED && (e->button == 1 || e->button == 3)) {
        if (e->y < 0 || e->y >= t->nrows) {
            return;
        }
        Row *row_info = &t->rows[e->y];
        void *node = row_info->node;
        int px = prefix_width(t, row_info);
        bool on_handle = !row_info->leaf && e->x >= px - 2 && e->x < px;
        select_row(t, e->y);
        if (on_handle && e->button == 1) {
            toggle(t, node);
        }
        if (e->button == 1) {
            e->consumed = true;
        }
    } else if (e->id == MouseEvent_MOUSE_CLICKED && e->click_count == 2 && e->button == 1) {
        if (e->y < 0 || e->y >= t->nrows) {
            return;
        }
        Row *row_info = &t->rows[e->y];
        if (!row_info->leaf) {
            toggle(t, row_info->node);
        }
        fire_action(t);
        e->consumed = true;
    }
}

static void tree_destroy(JComponent *component) {
    JTree *t = (JTree *)component;
    if (t->model) {
        nsw_list_remove(&t->model->trees, t);
        /* the owner frees it only when no other JTree shows it any more */
        if (t->model->owner == t) {
            if (t->model->trees.n == 0) {
                tree_model_destroy(t->model);
            } else {
                t->model->owner = t->model->trees.items[0]; /* another JTree keeps it */
            }
        }
    }
    nsw_celleditor_unref(t->cell_ed);
    nsw_celleditor_unref(t->text_ed);
    free(t->rows);
    free(t->expanded.items);
    nsw_list_free_all(&t->sel_l);
    nsw_list_free_all(&t->exp_l);
    nsw_list_free_all(&t->action_l);
}

static const ComponentClass jtree_class = {
    .name = "JTree",
    .super = &nsw_jcomponent_class,
    .paint = tree_paint,
    .preferred_size = tree_pref,
    .maximum_size = tree_max,
    .process_key = tree_key,
    .process_mouse = tree_mouse,
    .destroy = tree_destroy,
    .viewport_size = tree_vp,
    .tracks_width = tree_tracks,
};

JTree *jtree_new(TreeModel *model) {
    JTree *tree = nsw_new_component(sizeof(JTree), &jtree_class);
    tree->base.focusable = true;
    tree->base.opaque = true;
    tree->base.bg = nsw_laf->field_bg;
    tree->base.fg = nsw_laf->field_fg;
    tree->root_visible = true;
    tree->visible_rows = 20;
    if (!model) {
        model = defaulttreemodel_new(defaultmutabletreenode_new("JTree"));
    }
    tree->model = model;
    if (!model->owner && model->trees.n == 0) {
        model->owner = tree;
    }
    nsw_list_add(&model->trees, tree);
    void *root = treemodel_get_root(model);
    if (root) {
        nsw_list_add(&tree->expanded, root);
    }
    return tree;
}
JTree *jtree_new_root(DefaultMutableTreeNode *root) {
    return jtree_new(defaulttreemodel_new(root));
}
TreeModel *jtree_get_model(JTree *tree) {
    return as_tree(tree)->model;
}
void jtree_set_root_visible(JTree *tree, bool b) {
    as_tree(tree)->root_visible = b;
    jcomponent_revalidate(tree);
}
void jtree_set_shows_root_handles(JTree *tree, bool b) {
    as_tree(tree)->root_handles = b;
    jcomponent_revalidate(tree);
}
static bool tree_stop_ex(JTree *t, bool commit, bool from_focus);
void jtree_expand_node(JTree *tree, void *node) {
    as_tree(tree);
    if (!node || is_exp(tree, node) || tm_leaf(tree->model, node)) {
        return;
    }
    nsw_list_add(&tree->expanded, node);
    fire_exp(tree, node, true);
    jcomponent_revalidate(tree);
}
void jtree_collapse_node(JTree *tree, void *node) {
    as_tree(tree);
    if (!node || !is_exp(tree, node)) {
        return;
    }
    if (!tree->root_visible && node == treemodel_get_root(tree->model)) {
        return;
    }
    if (tree->editor) {
        tree_stop_ex(tree, true, false);
    }
    nsw_list_remove(&tree->expanded, node);
    /* if the selection becomes hidden, it moves to the collapsed node */
    ensure_rows(tree);
    if (tree->selected && row_of(tree, tree->selected) < 0) {
        void *old = tree->selected;
        tree->selected = node;
        fire_sel(tree, old);
    }
    fire_exp(tree, node, false);
    jcomponent_revalidate(tree);
}
bool jtree_is_expanded(JTree *tree, void *node) {
    return is_exp(as_tree(tree), node);
}
static void expand_rec(JTree *tree, void *n) {
    if (tm_leaf(tree->model, n)) {
        return;
    }
    if (!is_exp(tree, n)) {
        nsw_list_add(&tree->expanded, n);
    }
    int k = tm_count(tree->model, n);
    for (int i = 0; i < k; i++) {
        expand_rec(tree, tm_child(tree->model, n, i));
    }
}
void jtree_expand_all(JTree *tree) {
    as_tree(tree);
    void *r = treemodel_get_root(tree->model);
    if (r) {
        expand_rec(tree, r);
    }
    jcomponent_revalidate(tree);
}

void jtree_scroll_node_to_visible(JTree *tree, void *node) {
    ensure_rows(as_tree(tree));
    int i = row_of(tree, node);
    if (i >= 0) {
        jcomponent_scroll_rect_to_visible(tree, rectangle_make(0, i, 1, 1));
    }
}
void jtree_set_selected_node(JTree *tree, void *node) {
    as_tree(tree);
    if (node == tree->selected) {
        if (node) {
            jtree_scroll_node_to_visible(tree, node);
        }
        return;
    }
    void *old = tree->selected;
    tree->selected = node;
    if (node) {
        jtree_scroll_node_to_visible(tree, node);
    }
    fire_sel(tree, old);
    nsw_request_repaint();
}
void *jtree_get_selected_node(JTree *tree) {
    return as_tree(tree)->selected;
}
int jtree_get_row_count(JTree *tree) {
    ensure_rows(as_tree(tree));
    return tree->nrows;
}
void jtree_set_visible_row_count(JTree *tree, int rows) {
    as_tree(tree)->visible_rows = nsw_max(1, rows);
    jcomponent_revalidate(tree);
}
void jtree_add_tree_selection_listener(JTree *tree, TreeSelectionListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_tree(tree)->sel_l, &r);
}
void jtree_add_tree_expansion_listener(JTree *tree, TreeExpansionListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_tree(tree)->exp_l, &r);
}
void jtree_add_action_listener(JTree *tree, ActionListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_tree(tree)->action_l, &r);
}

/* ---- model notifications ---- */
static bool is_descendant(DefaultMutableTreeNode *anc, DefaultMutableTreeNode *node) {
    for (; node; node = node->parent) {
        if (node == anc) {
            return true;
        }
    }
    return false;
}
/* true when "node" is "root" or one of its descendants. It searches downwards from the root
 * and only compares pointers: "node" itself is never read, so it may be a node that the
 * application already removed and freed. */
static bool tree_contains(DefaultMutableTreeNode *root, void *node) {
    if (root == NULL) {
        return false;
    }
    if ((void *)root == node) {
        return true;
    }
    for (int i = 0; i < root->children.n; i++) {
        if (tree_contains(root->children.items[i], node)) {
            return true;
        }
    }
    return false;
}

void treemodel_reload(TreeModel *model) {
    for (int i = 0; i < model->trees.n; i++) {
        JTree *tree = model->trees.items[i];
        if (tree->editor) {
            tree_stop_ex(tree, false, false);
        }
        if (model->is_default) {
            /* nodes changed directly (maybe removed and freed): forget the ones that are not
             * in the tree any more, before anything reads them */
            for (int k = tree->expanded.n - 1; k >= 0; k--) {
                if (!tree_contains(model->data, tree->expanded.items[k])) {
                    nsw_list_remove(&tree->expanded, tree->expanded.items[k]);
                }
            }
            if (tree->selected != NULL && !tree_contains(model->data, tree->selected)) {
                tree->selected = NULL;
                fire_sel(tree, NULL); /* the old node may be freed: listeners do not get it */
            }
        }
        ensure_rows(tree);
        jcomponent_revalidate(tree);
    }
}
void defaulttreemodel_insert_node_into(DefaultTreeModel *m,
                                       DefaultMutableTreeNode *child,
                                       DefaultMutableTreeNode *parent,
                                       int index) {
    defaultmutabletreenode_insert(parent, child, index);
    treemodel_reload(m);
}
void defaulttreemodel_remove_node_from_parent(DefaultTreeModel *m, DefaultMutableTreeNode *node) {
    for (int i = 0; i < m->trees.n; i++) {
        JTree *tree = m->trees.items[i];
        if (tree->selected && is_descendant(node, tree->selected)) {
            void *old = tree->selected;
            tree->selected = node->parent;
            fire_sel(tree, old);
        }
        for (int k = tree->expanded.n - 1; k >= 0; k--) {
            if (is_descendant(node, tree->expanded.items[k])) {
                nsw_list_remove(&tree->expanded, tree->expanded.items[k]);
            }
        }
    }
    defaultmutabletreenode_remove_from_parent(node);
    treemodel_reload(m);
}
void defaulttreemodel_node_changed(DefaultTreeModel *m, DefaultMutableTreeNode *node) {
    (void)node;
    treemodel_reload(m);
}

/* ======================= editing (0.4.0) ======================= */
void treemodel_value_for_path_changed(TreeModel *model, void *node, const char *v) {
    if (!model || !node) {
        return;
    }
    if (model->fns.value_for_path_changed) {
        model->fns.value_for_path_changed(model->data, node, nsw_str_or(v, ""));
    } else if (model->is_default) {
        defaultmutabletreenode_set_text(node, v);
    } else {
        return;
    }
    treemodel_reload(model);
}

static void tree_destroy_later(void *p) {
    jcomponent_destroy(p);
}

static bool tree_stop_ex(JTree *t, bool commit, bool from_focus) {
    JComponent *component = t->editor;
    if (!component) {
        return true;
    }
    CellEditor *editor = t->cur_ed;
    if (commit && !nsw_celleditor_validate(editor, component)) {
        if (!from_focus) {
            if (!nsw_test_mode) {
                beep();
            }
            return false;
        }
        commit = false;
    }
    t->editor = NULL;
    t->cur_ed = NULL;
    void *node = t->edit_node;
    t->edit_node = NULL;
    char *v;
    if (commit) {
        v = nsw_strdup(nsw_celleditor_value(editor, component));
    } else {
        v = NULL;
    }
    NswWindow *window = nsw_window_of(component);
    bool had_focus =
        window && window->focus_owner && nsw_is_ancestor(component, window->focus_owner);
    jcontainer_remove(t, component);
    swingutilities_invoke_later(tree_destroy_later, component);
    if (commit) {
        treemodel_value_for_path_changed(t->model, node, v);
    }
    free(v);
    if (!from_focus && had_focus) {
        jcomponent_request_focus(t);
    }
    nsw_celleditor_fire(editor, &t->base, commit);
    return true;
}
static bool tree_host_stop(JComponent *owner, bool commit, bool from_focus) {
    return tree_stop_ex((JTree *)owner, commit, from_focus);
}
static void tree_host_navigate(JComponent *owner, int key, int mods) {
    (void)mods;
    JTree *t = (JTree *)owner;
    ensure_rows(t);
    int cur = row_of(t, t->selected);
    if (key == VK_UP) {
        select_row(t, cur - 1);
    } else if (key == VK_DOWN) {
        select_row(t, cur + 1);
    }
}

bool jtree_start_editing_at_node(JTree *t, void *node) {
    as_tree(t);
    if (!node || !t->editable) {
        return false;
    }
    if (t->editor && !tree_stop_ex(t, true, false)) {
        return false;
    }
    jtree_set_selected_node(t, node);
    ensure_rows(t);
    int row = row_of(t, node);
    if (row < 0) {
        return false;
    }
    CellEditor *editor = t->cell_ed;
    if (!editor) {
        if (!t->text_ed) {
            t->text_ed = defaultcelleditor_new_text();
            nsw_celleditor_ref(t->text_ed);
        }
        editor = t->text_ed;
    }
    t->host.owner = &t->base;
    t->host.stop = tree_host_stop;
    t->host.navigate = tree_host_navigate;
    char *value = nsw_strdup(tm_str(t->model, node));
    JComponent *component = nsw_celleditor_create(editor, &t->host, value, row, 0);
    free(value);
    if (!component) {
        return false;
    }
    t->editor = component;
    t->cur_ed = editor;
    t->edit_node = node;
    jcontainer_add(t, component);
    int x = prefix_width(t, &t->rows[row]);
    int w =
        nsw_max(12,
                nsw_max(t->base.bounds.width - x, jcomponent_get_preferred_size(component).width));
    component->bounds = rectangle_make(x, row, w, 1);
    JComponent *target = nsw_celleditor_focus_target(component);
    if (target != NULL) {
        jcomponent_request_focus(target);
    } else {
        jcomponent_request_focus(component);
    }
    /* renaming: the whole name is selected, typing replaces it */
    if (target && nsw_is_text_field(target)) {
        jtextcomponent_select_all(target);
    }
    return true;
}
bool jtree_stop_editing(JTree *tree) {
    return tree_stop_ex(as_tree(tree), true, false);
}
void jtree_cancel_editing(JTree *tree) {
    tree_stop_ex(as_tree(tree), false, false);
}
bool jtree_is_editing(JTree *tree) {
    return as_tree(tree)->editor != NULL;
}
void *jtree_get_editing_node(JTree *tree) {
    return as_tree(tree)->edit_node;
}
void jtree_set_editable(JTree *tree, bool b) {
    as_tree(tree)->editable = b;
    if (!b && tree->editor) {
        tree_stop_ex(tree, false, false);
    }
}
bool jtree_is_editable(JTree *tree) {
    return as_tree(tree)->editable;
}
void jtree_set_cell_editor(JTree *tree, CellEditor *e) {
    as_tree(tree);
    if (tree->cell_ed == e) {
        return;
    }
    if (tree->editor) {
        tree_stop_ex(tree, false, false);
    }
    nsw_celleditor_ref(e);
    nsw_celleditor_unref(tree->cell_ed);
    tree->cell_ed = e;
}
