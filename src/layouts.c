/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* Layout managers: FlowLayout, BorderLayout, GridLayout, BoxLayout, CardLayout. */
#include "nsw_internal.h"

const char BorderLayout_NORTH[] = "North";
const char BorderLayout_SOUTH[] = "South";
const char BorderLayout_EAST[] = "East";
const char BorderLayout_WEST[] = "West";
const char BorderLayout_CENTER[] = "Center";

typedef enum {
    SZ_PREF,
    SZ_MIN
} SizeKind;

static Dimension child_size(JComponent *component, SizeKind k) {
    if (k == SZ_PREF) {
        return jcomponent_get_preferred_size(component);
    } else {
        return jcomponent_get_minimum_size(component);
    }
}

static void inner_area(JComponent *component, int *x, int *y, int *w, int *h) {
    Insets insets = jcontainer_get_insets(component);
    *x = insets.left;
    *y = insets.top;
    *w = nsw_max(0, component->bounds.width - insets.left - insets.right);
    *h = nsw_max(0, component->bounds.height - insets.top - insets.bottom);
}

static void layout_destroy(LayoutManager *layout) {
    if (layout->cls->destroy) {
        layout->cls->destroy(layout);
    }
    free(layout);
}

/* A layout used by several containers is freed by the last one (before: freed twice) */
void nsw_layout_retain(LayoutManager *layout) {
    if (layout != NULL) {
        layout->users++;
    }
}
void nsw_layout_release(LayoutManager *layout) {
    if (layout == NULL) {
        return;
    }
    layout->users--;
    if (layout->users <= 0) {
        layout_destroy(layout);
    }
}

void layoutmanager_free(LayoutManager *layout) {
    if (!layout) {
        return;
    }
    if (layout->users > 0) {
        nsw_fatal("layoutmanager_free: the layout is still used by a container");
    }
    layout_destroy(layout);
}

/* ======================= FlowLayout ======================= */
typedef struct {
    LayoutManager base;
    int align;
    int hgap;
    int vgap;
} FlowImpl;

static Dimension flow_size(LayoutManager *layout, JComponent *container, SizeKind k) {
    FlowImpl *flow = (FlowImpl *)layout;
    int w = 0;
    int h = 0;
    int n = 0;
    for (int i = 0; i < container->nchildren; i++) {
        JComponent *child = container->children[i];
        if (!child->visible) {
            continue;
        }
        Dimension d = child_size(child, k);
        if (n > 0) {
            w += flow->hgap; /* gap between components, not before the first one */
        }
        n++;
        w += d.width;
        h = nsw_max(h, d.height);
    }
    Insets insets = jcontainer_get_insets(container);
    return dimension_make(w + insets.left + insets.right + flow->hgap * 2,
                          h + insets.top + insets.bottom + flow->vgap * 2);
}
static Dimension flow_pref(LayoutManager *layout, JComponent *container) {
    return flow_size(layout, container, SZ_PREF);
}
static Dimension flow_min(LayoutManager *layout, JComponent *container) {
    return flow_size(layout, container, SZ_MIN);
}

static void flow_place_row(FlowImpl *flow,
                           JComponent *component,
                           int from,
                           int to,
                           int x0,
                           int y,
                           int maxw,
                           int roww,
                           int rowh) {
    int x = x0 + flow->hgap;
    int free_w = maxw - roww;
    switch (flow->align) {
        case FlowLayout_CENTER:
            x += free_w / 2;
            break;
        case FlowLayout_RIGHT:
        case FlowLayout_TRAILING:
            x += free_w;
            break;
        default:
            break;
    }
    for (int i = from; i < to; i++) {
        JComponent *c = component->children[i];
        if (!c->visible) {
            continue;
        }
        Dimension size = jcomponent_get_preferred_size(c);
        size.width = nsw_min(size.width, maxw);
        c->bounds = rectangle_make(x, y + (rowh - size.height) / 2, size.width, size.height);
        x += size.width + flow->hgap;
    }
}

static void flow_layout(LayoutManager *layout, JComponent *container) {
    FlowImpl *flow = (FlowImpl *)layout;
    int ix;
    int iy;
    int iw;
    int ih;
    inner_area(container, &ix, &iy, &iw, &ih);
    int maxw = nsw_max(1, iw - flow->hgap * 2);
    int y = iy + flow->vgap;
    int roww = 0;
    int rowh = 0;
    int start = 0;
    int count = 0;
    for (int i = 0; i < container->nchildren; i++) {
        JComponent *child = container->children[i];
        if (!child->visible) {
            continue;
        }
        Dimension size = jcomponent_get_preferred_size(child);
        size.width = nsw_min(size.width, maxw);
        if (count > 0 && roww + flow->hgap + size.width > maxw) {
            flow_place_row(flow, container, start, i, ix, y, maxw, roww, rowh);
            y += rowh + flow->vgap;
            roww = 0;
            rowh = 0;
            count = 0;
            start = i;
        }
        if (count > 0) {
            roww += flow->hgap;
        }
        count++;
        roww += size.width;
        rowh = nsw_max(rowh, size.height);
    }
    flow_place_row(flow, container, start, container->nchildren, ix, y, maxw, roww, rowh);
}

static const LayoutClass flow_class = {
    .preferred = flow_pref,
    .minimum = flow_min,
    .layout = flow_layout,
    .name = "FlowLayout",
};

FlowLayout *flowlayout_new_full(int align, int hgap, int vgap) {
    FlowImpl *flow = calloc(1, sizeof *flow);
    if (!flow) {
        nsw_fatal("out of memory");
    }
    flow->base.cls = &flow_class;
    flow->align = align;
    flow->hgap = hgap;
    flow->vgap = vgap;
    return &flow->base;
}
FlowLayout *flowlayout_new_align(int align) {
    return flowlayout_new_full(align, 1, 0);
}
FlowLayout *flowlayout_new(void) {
    return flowlayout_new_full(FlowLayout_CENTER, 1, 0);
}

static FlowImpl *as_flow(LayoutManager *l) {
    if (!l || l->cls != &flow_class) {
        nsw_fatal("expected a FlowLayout");
    }
    return (FlowImpl *)l;
}
void flowlayout_set_alignment(FlowLayout *l, int a) {
    as_flow(l)->align = a;
    nsw_invalidate();
}
void flowlayout_set_hgap(FlowLayout *l, int g) {
    as_flow(l)->hgap = g;
    nsw_invalidate();
}
void flowlayout_set_vgap(FlowLayout *l, int g) {
    as_flow(l)->vgap = g;
    nsw_invalidate();
}

/* ======================= BorderLayout ======================= */
typedef struct {
    LayoutManager base;
    int hgap;
    int vgap;
    JComponent *north;
    JComponent *south;
    JComponent *east;
    JComponent *west;
    JComponent *center;
} BorderImpl;

static void border_add(LayoutManager *layout, JComponent *container, const void *cons) {
    BorderImpl *border_layout = (BorderImpl *)layout;
    const char *s;
    if (cons) {
        s = (const char *)cons;
    } else {
        s = BorderLayout_CENTER;
    }
    if (strcmp(s, BorderLayout_NORTH) == 0) {
        border_layout->north = container;
    } else if (strcmp(s, BorderLayout_SOUTH) == 0) {
        border_layout->south = container;
    } else if (strcmp(s, BorderLayout_EAST) == 0) {
        border_layout->east = container;
    } else if (strcmp(s, BorderLayout_WEST) == 0) {
        border_layout->west = container;
    } else if (strcmp(s, BorderLayout_CENTER) == 0) {
        border_layout->center = container;
    } else {
        nsw_fatal("unknown BorderLayout constraint: '%s'", s);
    }
}

static void border_remove(LayoutManager *layout, JComponent *container) {
    BorderImpl *border_layout = (BorderImpl *)layout;
    if (border_layout->north == container) {
        border_layout->north = NULL;
    }
    if (border_layout->south == container) {
        border_layout->south = NULL;
    }
    if (border_layout->east == container) {
        border_layout->east = NULL;
    }
    if (border_layout->west == container) {
        border_layout->west = NULL;
    }
    if (border_layout->center == container) {
        border_layout->center = NULL;
    }
}

static bool vis(JComponent *component) {
    return component && component->visible;
}

static Dimension border_size(LayoutManager *layout, JComponent *container, SizeKind k) {
    BorderImpl *border_layout = (BorderImpl *)layout;
    Dimension r = {0, 0};
    if (vis(border_layout->east)) {
        Dimension d = child_size(border_layout->east, k);
        r.width += d.width + border_layout->hgap;
        r.height = nsw_max(d.height, r.height);
    }
    if (vis(border_layout->west)) {
        Dimension d = child_size(border_layout->west, k);
        r.width += d.width + border_layout->hgap;
        r.height = nsw_max(d.height, r.height);
    }
    if (vis(border_layout->center)) {
        Dimension d = child_size(border_layout->center, k);
        r.width += d.width;
        r.height = nsw_max(d.height, r.height);
    }
    if (vis(border_layout->north)) {
        Dimension d = child_size(border_layout->north, k);
        r.width = nsw_max(d.width, r.width);
        r.height += d.height + border_layout->vgap;
    }
    if (vis(border_layout->south)) {
        Dimension d = child_size(border_layout->south, k);
        r.width = nsw_max(d.width, r.width);
        r.height += d.height + border_layout->vgap;
    }
    Insets insets = jcontainer_get_insets(container);
    r.width += insets.left + insets.right;
    r.height += insets.top + insets.bottom;
    return r;
}
static Dimension border_pref(LayoutManager *layout, JComponent *container) {
    return border_size(layout, container, SZ_PREF);
}
static Dimension border_min(LayoutManager *layout, JComponent *container) {
    return border_size(layout, container, SZ_MIN);
}

static void border_layout(LayoutManager *layout, JComponent *container) {
    BorderImpl *border_layout = (BorderImpl *)layout;
    int x;
    int y;
    int w;
    int h;
    inner_area(container, &x, &y, &w, &h);
    int top = y;
    int bottom = y + h;
    int left = x;
    int right = x + w;
    if (vis(border_layout->north)) {
        Dimension size = jcomponent_get_preferred_size(border_layout->north);
        int hh = nsw_min(size.height, bottom - top);
        border_layout->north->bounds = rectangle_make(left, top, right - left, hh);
        top += hh + border_layout->vgap;
    }
    if (vis(border_layout->south)) {
        Dimension size = jcomponent_get_preferred_size(border_layout->south);
        int hh = nsw_min(size.height, nsw_max(0, bottom - top));
        border_layout->south->bounds = rectangle_make(left, bottom - hh, right - left, hh);
        bottom -= hh + border_layout->vgap;
    }
    int mid_h = nsw_max(0, bottom - top);
    if (vis(border_layout->east)) {
        Dimension size = jcomponent_get_preferred_size(border_layout->east);
        int ww = nsw_min(size.width, nsw_max(0, right - left));
        border_layout->east->bounds = rectangle_make(right - ww, top, ww, mid_h);
        right -= ww + border_layout->hgap;
    }
    if (vis(border_layout->west)) {
        Dimension size = jcomponent_get_preferred_size(border_layout->west);
        int ww = nsw_min(size.width, nsw_max(0, right - left));
        border_layout->west->bounds = rectangle_make(left, top, ww, mid_h);
        left += ww + border_layout->hgap;
    }
    if (vis(border_layout->center)) {
        border_layout->center->bounds = rectangle_make(left, top, nsw_max(0, right - left), mid_h);
    }
}

static const LayoutClass border_class = {
    .add = border_add,
    .remove = border_remove,
    .preferred = border_pref,
    .minimum = border_min,
    .layout = border_layout,
    .name = "BorderLayout",
};

BorderLayout *borderlayout_new_gaps(int hgap, int vgap) {
    BorderImpl *border_layout = calloc(1, sizeof *border_layout);
    if (!border_layout) {
        nsw_fatal("out of memory");
    }
    border_layout->base.cls = &border_class;
    border_layout->hgap = hgap;
    border_layout->vgap = vgap;
    return &border_layout->base;
}
BorderLayout *borderlayout_new(void) {
    return borderlayout_new_gaps(0, 0);
}

/* ======================= GridLayout ======================= */
typedef struct {
    LayoutManager base;
    int rows;
    int cols;
    int hgap;
    int vgap;
} GridImpl;

static void grid_dims(GridImpl *grid, int n, int *rows, int *cols) {
    if (grid->rows > 0) {
        *rows = grid->rows;
        *cols = (n + grid->rows - 1) / grid->rows;
    } else {
        *cols = nsw_max(1, grid->cols);
        *rows = (n + *cols - 1) / *cols;
    }
    if (*cols < 1) {
        *cols = 1;
    }
    if (*rows < 1) {
        *rows = 1;
    }
}

static Dimension grid_size(LayoutManager *layout, JComponent *container, SizeKind k) {
    GridImpl *grid = (GridImpl *)layout;
    int rows;
    int cols;
    int mw = 0;
    int mh = 0;
    grid_dims(grid, container->nchildren, &rows, &cols);
    for (int i = 0; i < container->nchildren; i++) {
        Dimension d = child_size(container->children[i], k);
        mw = nsw_max(mw, d.width);
        mh = nsw_max(mh, d.height);
    }
    Insets insets = jcontainer_get_insets(container);
    return dimension_make(insets.left + insets.right + cols * mw + (cols - 1) * grid->hgap,
                          insets.top + insets.bottom + rows * mh + (rows - 1) * grid->vgap);
}
static Dimension grid_pref(LayoutManager *layout, JComponent *container) {
    return grid_size(layout, container, SZ_PREF);
}
static Dimension grid_min(LayoutManager *layout, JComponent *container) {
    return grid_size(layout, container, SZ_MIN);
}

static void grid_layout(LayoutManager *layout, JComponent *container) {
    GridImpl *grid = (GridImpl *)layout;
    if (container->nchildren == 0) {
        return;
    }
    int rows;
    int cols;
    int x0;
    int y0;
    int w;
    int h;
    grid_dims(grid, container->nchildren, &rows, &cols);
    inner_area(container, &x0, &y0, &w, &h);
    int tw = nsw_max(0, w - (cols - 1) * grid->hgap);
    int th = nsw_max(0, h - (rows - 1) * grid->vgap);
    int cw = tw / cols;
    int cxr = tw % cols;
    int ch = th / rows;
    int cyr = th % rows;
    int y = y0;
    for (int r = 0; r < rows; r++) {
        int hh = ch;
        if (r < cyr) {
            hh += 1; /* the remainder goes to the first rows */
        }
        int x = x0;
        for (int c = 0; c < cols; c++) {
            int ww = cw;
            if (c < cxr) {
                ww += 1; /* the remainder goes to the first columns */
            }
            int i = r * cols + c;
            if (i < container->nchildren) {
                container->children[i]->bounds = rectangle_make(x, y, ww, hh);
            }
            x += ww + grid->hgap;
        }
        y += hh + grid->vgap;
    }
}

static const LayoutClass grid_class = {
    .preferred = grid_pref,
    .minimum = grid_min,
    .layout = grid_layout,
    .name = "GridLayout",
};

GridLayout *gridlayout_new_gaps(int rows, int cols, int hgap, int vgap) {
    if (rows <= 0 && cols <= 0) {
        nsw_fatal("GridLayout: rows and columns cannot both be 0");
    }
    GridImpl *grid = calloc(1, sizeof *grid);
    if (!grid) {
        nsw_fatal("out of memory");
    }
    grid->base.cls = &grid_class;
    grid->rows = rows;
    grid->cols = cols;
    grid->hgap = hgap;
    grid->vgap = vgap;
    return &grid->base;
}
GridLayout *gridlayout_new(int rows, int cols) {
    return gridlayout_new_gaps(rows, cols, 0, 0);
}

/* ======================= BoxLayout ======================= */
typedef struct {
    LayoutManager base;
    JComponent *target;
    int axis;
} BoxImpl;

static bool box_horizontal(BoxImpl *box) {
    return box->axis == BoxLayout_X_AXIS || box->axis == BoxLayout_LINE_AXIS;
}

static Dimension box_size(LayoutManager *layout, JComponent *container, SizeKind k) {
    BoxImpl *box = (BoxImpl *)layout;
    bool hz = box_horizontal(box);
    int along = 0;
    int cross = 0;
    for (int i = 0; i < container->nchildren; i++) {
        JComponent *child = container->children[i];
        if (!child->visible) {
            continue;
        }
        Dimension d = child_size(child, k);
        if (hz) {
            along += d.width;
        } else {
            along += d.height;
        }
        if (hz) {
            cross = nsw_max(cross, d.height);
        } else {
            cross = nsw_max(cross, d.width);
        }
    }
    Insets insets = jcontainer_get_insets(container);
    Dimension r;
    if (hz) {
        r = dimension_make(along, cross);
    } else {
        r = dimension_make(cross, along);
    }
    r.width += insets.left + insets.right;
    r.height += insets.top + insets.bottom;
    return r;
}
static Dimension box_pref(LayoutManager *layout, JComponent *container) {
    return box_size(layout, container, SZ_PREF);
}
static Dimension box_min(LayoutManager *layout, JComponent *container) {
    return box_size(layout, container, SZ_MIN);
}

static void box_layout(LayoutManager *layout, JComponent *container) {
    BoxImpl *box = (BoxImpl *)layout;
    bool hz = box_horizontal(box);
    int x0;
    int y0;
    int w;
    int h;
    inner_area(container, &x0, &y0, &w, &h);
    int avail;       /* space along the axis */
    int cross_avail; /* space across the axis */
    if (hz) {
        avail = w;
        cross_avail = h;
    } else {
        avail = h;
        cross_avail = w;
    }
    int n = container->nchildren;
    if (n == 0) {
        return;
    }
    int *size = calloc((size_t)n, sizeof(int));
    int *mx = calloc((size_t)n, sizeof(int));
    int *mn = calloc((size_t)n, sizeof(int));
    if (!size || !mx || !mn) {
        nsw_fatal("out of memory");
    }
    int total = 0;
    for (int i = 0; i < n; i++) {
        JComponent *child = container->children[i];
        if (!child->visible) {
            continue;
        }
        Dimension pd = jcomponent_get_preferred_size(child);
        Dimension xd = jcomponent_get_maximum_size(child);
        Dimension nd = jcomponent_get_minimum_size(child);
        if (hz) {
            size[i] = pd.width;
        } else {
            size[i] = pd.height;
        }
        if (hz) {
            mx[i] = nsw_max(size[i], xd.width);
            mn[i] = nsw_min(size[i], nd.width);
        } else {
            mx[i] = nsw_max(size[i], xd.height);
            mn[i] = nsw_min(size[i], nd.height);
        }
        total += size[i];
    }
    if (total < avail) { /* distribute extra space among those that grow */
        int extra = avail - total;
        while (extra > 0) {
            int growable = 0;
            for (int i = 0; i < n; i++) {
                if (container->children[i]->visible && size[i] < mx[i]) {
                    growable++;
                }
            }
            if (!growable) {
                break;
            }
            int share = nsw_max(1, extra / growable);
            for (int i = 0; i < n && extra > 0; i++) {
                if (!container->children[i]->visible || size[i] >= mx[i]) {
                    continue;
                }
                int add = nsw_min(share, nsw_min(extra, mx[i] - size[i]));
                size[i] += add;
                extra -= add;
            }
        }
    } else if (total > avail) { /* shrink toward the minimum */
        int deficit = total - avail;
        while (deficit > 0) {
            int shrinkable = 0;
            for (int i = 0; i < n; i++) {
                if (container->children[i]->visible && size[i] > mn[i]) {
                    shrinkable++;
                }
            }
            if (!shrinkable) {
                break;
            }
            int share = nsw_max(1, deficit / shrinkable);
            for (int i = n - 1; i >= 0 && deficit > 0; i--) {
                if (!container->children[i]->visible || size[i] <= mn[i]) {
                    continue;
                }
                int sub = nsw_min(share, nsw_min(deficit, size[i] - mn[i]));
                size[i] -= sub;
                deficit -= sub;
            }
        }
    }
    int pos = 0;
    for (int i = 0; i < n; i++) {
        JComponent *child = container->children[i];
        if (!child->visible) {
            continue;
        }
        Dimension xd = jcomponent_get_maximum_size(child);
        Dimension pd = jcomponent_get_preferred_size(child);
        int cmax;
        if (hz) {
            cmax = xd.height;
        } else {
            cmax = xd.width;
        }
        int cpref;
        if (hz) {
            cpref = pd.height;
        } else {
            cpref = pd.width;
        }
        int csize = nsw_min(cross_avail, nsw_max(cmax, cpref));
        float align;
        if (hz) {
            align = child->align_y;
        } else {
            align = child->align_x;
        }
        int coff = (int)((cross_avail - csize) * align + 0.5f);
        if (hz) {
            child->bounds = rectangle_make(x0 + pos, y0 + coff, size[i], csize);
        } else {
            child->bounds = rectangle_make(x0 + coff, y0 + pos, csize, size[i]);
        }
        pos += size[i];
    }
    free(size);
    free(mx);
    free(mn);
}

static const LayoutClass box_class = {
    .preferred = box_pref,
    .minimum = box_min,
    .layout = box_layout,
    .name = "BoxLayout",
};

BoxLayout *boxlayout_new(void *target, int axis) {
    BoxImpl *box = calloc(1, sizeof *box);
    if (!box) {
        nsw_fatal("out of memory");
    }
    box->base.cls = &box_class;
    if (target) {
        box->target = nsw_c(target);
    } else {
        box->target = NULL;
    }
    box->axis = axis;
    return &box->base;
}

/* ======================= CardLayout ======================= */
typedef struct {
    char *name;
    JComponent *comp;
} Card;
typedef struct {
    LayoutManager base;
    int hgap;
    int vgap;
    NswList cards;
} CardImpl;

static void card_add(LayoutManager *layout, JComponent *container, const void *cons) {
    CardImpl *cards = (CardImpl *)layout;
    Card *card = malloc(sizeof *card);
    if (!card) {
        nsw_fatal("out of memory");
    }
    card->name = nsw_strdup(nsw_str_or(cons, ""));
    card->comp = container;
    nsw_list_add(&cards->cards, card);
    container->visible = (cards->cards.n == 1); /* like Swing: only the first one is visible */
}

static void card_remove(LayoutManager *layout, JComponent *container) {
    CardImpl *cards = (CardImpl *)layout;
    for (int i = 0; i < cards->cards.n; i++) {
        Card *card = cards->cards.items[i];
        if (card->comp == container) {
            bool was_visible = container->visible;
            nsw_list_remove(&cards->cards, card);
            free(card->name);
            free(card);
            if (was_visible && cards->cards.n > 0) {
                ((Card *)cards->cards.items[0])->comp->visible = true;
            }
            return;
        }
    }
}

static Dimension card_size(LayoutManager *layout, JComponent *container, SizeKind kind) {
    CardImpl *cards = (CardImpl *)layout;
    int w = 0;
    int h = 0;
    for (int i = 0; i < cards->cards.n; i++) {
        Dimension d = child_size(((Card *)cards->cards.items[i])->comp, kind);
        w = nsw_max(w, d.width);
        h = nsw_max(h, d.height);
    }
    Insets insets = jcontainer_get_insets(container);
    return dimension_make(w + insets.left + insets.right + 2 * cards->hgap,
                          h + insets.top + insets.bottom + 2 * cards->vgap);
}
static Dimension card_pref(LayoutManager *layout, JComponent *container) {
    return card_size(layout, container, SZ_PREF);
}
static Dimension card_min(LayoutManager *layout, JComponent *container) {
    return card_size(layout, container, SZ_MIN);
}

static void card_layout(LayoutManager *layout, JComponent *container) {
    CardImpl *cards = (CardImpl *)layout;
    int x;
    int y;
    int w;
    int h;
    inner_area(container, &x, &y, &w, &h);
    for (int i = 0; i < cards->cards.n; i++) {
        ((Card *)cards->cards.items[i])->comp->bounds =
            rectangle_make(x + cards->hgap,
                           y + cards->vgap,
                           nsw_max(0, w - 2 * cards->hgap),
                           nsw_max(0, h - 2 * cards->vgap));
    }
}

static void card_destroy(LayoutManager *l) {
    CardImpl *cards = (CardImpl *)l;
    for (int i = 0; i < cards->cards.n; i++) {
        free(((Card *)cards->cards.items[i])->name);
    }
    nsw_list_free_all(&cards->cards);
}

static const LayoutClass card_class = {
    .add = card_add,
    .remove = card_remove,
    .preferred = card_pref,
    .minimum = card_min,
    .layout = card_layout,
    .destroy = card_destroy,
    .name = "CardLayout",
};

CardLayout *cardlayout_new_gaps(int hgap, int vgap) {
    CardImpl *cards = calloc(1, sizeof *cards);
    if (!cards) {
        nsw_fatal("out of memory");
    }
    cards->base.cls = &card_class;
    cards->hgap = hgap;
    cards->vgap = vgap;
    return &cards->base;
}
CardLayout *cardlayout_new(void) {
    return cardlayout_new_gaps(0, 0);
}

static CardImpl *as_card(LayoutManager *l) {
    if (!l || l->cls != &card_class) {
        nsw_fatal("expected a CardLayout");
    }
    return (CardImpl *)l;
}

static int card_current(CardImpl *cards) {
    for (int i = 0; i < cards->cards.n; i++) {
        if (((Card *)cards->cards.items[i])->comp->visible) {
            return i;
        }
    }
    return -1;
}

static void card_select(CardImpl *cards, int idx) {
    if (cards->cards.n == 0) {
        return;
    }
    idx = ((idx % cards->cards.n) + cards->cards.n) % cards->cards.n;
    for (int i = 0; i < cards->cards.n; i++) {
        ((Card *)cards->cards.items[i])->comp->visible = (i == idx);
    }
    nsw_invalidate();
}

void cardlayout_show(CardLayout *l, void *parent, const char *name) {
    CardImpl *cards = as_card(l);
    (void)parent;
    for (int i = 0; i < cards->cards.n; i++) {
        if (strcmp(((Card *)cards->cards.items[i])->name, name) == 0) {
            card_select(cards, i);
            return;
        }
    }
}
void cardlayout_first(CardLayout *l, void *parent) {
    (void)parent;
    card_select(as_card(l), 0);
}
void cardlayout_last(CardLayout *l, void *parent) {
    (void)parent;
    CardImpl *cards = as_card(l);
    card_select(cards, cards->cards.n - 1);
}
void cardlayout_next(CardLayout *l, void *parent) {
    (void)parent;
    CardImpl *cards = as_card(l);
    card_select(cards, card_current(cards) + 1);
}
void cardlayout_previous(CardLayout *l, void *parent) {
    (void)parent;
    CardImpl *cards = as_card(l);
    card_select(cards, card_current(cards) - 1);
}
