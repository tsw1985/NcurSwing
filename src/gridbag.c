/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* GridBagLayout: flexible grid with GridBagConstraints, as in Swing. */
#include "nsw_internal.h"

GridBagConstraints gridbagconstraints_default(void) {
    GridBagConstraints c = {
        .gridx = GridBagConstraints_RELATIVE,
        .gridy = GridBagConstraints_RELATIVE,
        .gridwidth = 1,
        .gridheight = 1,
        .weightx = 0,
        .weighty = 0,
        .anchor = GridBagConstraints_CENTER,
        .fill = GridBagConstraints_NONE,
        .insets = {0, 0, 0, 0},
        .ipadx = 0,
        .ipady = 0,
    };
    return c;
}

typedef struct GbEntry {
    JComponent *comp;
    GridBagConstraints c;
    int x;
    int y;
    int w;
    int h;
} GbEntry;
typedef struct GbImpl {
    LayoutManager base;
    NswList entries; /* GbEntry* in insertion order */
    /* result of the last computation */
    int ncols;
    int nrows;
    int *colw;
    int *rowh;
    double *colwt;
    double *rowwt;
} GbImpl;

static void gb_add(LayoutManager *l, JComponent *comp, const void *cons) {
    GbImpl *gridbag = (GbImpl *)l;
    GbEntry *entry = calloc(1, sizeof *entry);
    if (!entry) {
        nsw_fatal("out of memory");
    }
    entry->comp = comp;
    if (cons) {
        entry->c = *(const GridBagConstraints *)cons;
    } else {
        entry->c = gridbagconstraints_default();
    }
    nsw_list_add(&gridbag->entries, entry);
}
static void gb_remove(LayoutManager *l, JComponent *comp) {
    GbImpl *gridbag = (GbImpl *)l;
    for (int i = 0; i < gridbag->entries.n; i++) {
        GbEntry *entry = gridbag->entries.items[i];
        if (entry->comp == comp) {
            nsw_list_remove(&gridbag->entries, entry);
            free(entry);
            return;
        }
    }
}
static void gb_destroy(LayoutManager *l) {
    GbImpl *gridbag = (GbImpl *)l;
    nsw_list_free_all(&gridbag->entries);
    free(gridbag->entries.items);
    free(gridbag->colw);
    free(gridbag->rowh);
    free(gridbag->colwt);
    free(gridbag->rowwt);
}

/* 1) assign cells (RELATIVE / REMAINDER) */
static void gb_assign(GbImpl *gridbag, JComponent *parent) {
    int cur_x = 0;
    int cur_y = 0;
    int ncols = 0;
    int nrows = 0;
    for (int i = 0; i < gridbag->entries.n; i++) {
        GbEntry *entry = gridbag->entries.items[i];
        const GridBagConstraints *c = &entry->c;
        bool vis = entry->comp->visible && entry->comp->parent == parent;
        int x = c->gridx;
        int y = c->gridy;
        if (y < 0 && x < 0) {
            x = cur_x;
            y = cur_y;
        } else if (x < 0) { /* fixed row, relative column: after the last one in that row */
            x = 0;
            for (int k = 0; k < i; k++) {
                GbEntry *o = gridbag->entries.items[k];
                if (y >= o->y && y < o->y + o->h) {
                    x = nsw_max(x, o->x + o->w);
                }
            }
        } else if (y < 0) {
            y = 0;
            for (int k = 0; k < i; k++) {
                GbEntry *o = gridbag->entries.items[k];
                if (x >= o->x && x < o->x + o->w) {
                    y = nsw_max(y, o->y + o->h);
                }
            }
        }
        entry->x = x;
        entry->y = y;
        if (c->gridwidth > 0) {
            entry->w = c->gridwidth;
        } else {
            entry->w = 1;
        }
        if (c->gridheight > 0) {
            entry->h = c->gridheight;
        } else {
            entry->h = 1;
        }
        if (c->gridwidth == GridBagConstraints_REMAINDER) {
            cur_x = 0;
            cur_y = y + entry->h;
        } else {
            cur_x = x + entry->w;
            cur_y = y;
        }
        (void)vis;
        ncols = nsw_max(ncols, x + entry->w);
        nrows = nsw_max(nrows, y + entry->h);
    }
    /* REMAINDER extends to the last column/row */
    for (int i = 0; i < gridbag->entries.n; i++) {
        GbEntry *entry = gridbag->entries.items[i];
        if (entry->c.gridwidth == GridBagConstraints_REMAINDER) {
            entry->w = nsw_max(1, ncols - entry->x);
        }
        if (entry->c.gridheight == GridBagConstraints_REMAINDER) {
            entry->h = nsw_max(1, nrows - entry->y);
        }
    }
    gridbag->ncols = ncols;
    gridbag->nrows = nrows;
    gridbag->colw = realloc(gridbag->colw, (size_t)nsw_max(1, ncols) * sizeof(int));
    gridbag->rowh = realloc(gridbag->rowh, (size_t)nsw_max(1, nrows) * sizeof(int));
    gridbag->colwt = realloc(gridbag->colwt, (size_t)nsw_max(1, ncols) * sizeof(double));
    gridbag->rowwt = realloc(gridbag->rowwt, (size_t)nsw_max(1, nrows) * sizeof(double));
    if (!gridbag->colw || !gridbag->rowh || !gridbag->colwt || !gridbag->rowwt) {
        nsw_fatal("out of memory");
    }
}

/* 2) column/row sizes and weights */
static void gb_measure(GbImpl *gridbag, JComponent *parent) {
    memset(gridbag->colw, 0, (size_t)nsw_max(1, gridbag->ncols) * sizeof(int));
    memset(gridbag->rowh, 0, (size_t)nsw_max(1, gridbag->nrows) * sizeof(int));
    for (int i = 0; i < gridbag->ncols; i++) {
        gridbag->colwt[i] = 0;
    }
    for (int i = 0; i < gridbag->nrows; i++) {
        gridbag->rowwt[i] = 0;
    }
    int maxspan = 1;
    for (int i = 0; i < gridbag->entries.n; i++) {
        GbEntry *entry = gridbag->entries.items[i];
        maxspan = nsw_max(maxspan, nsw_max(entry->w, entry->h));
    }
    /* from smallest to largest span, as in Swing */
    for (int span = 1; span <= maxspan; span++) {
        for (int i = 0; i < gridbag->entries.n; i++) {
            GbEntry *entry = gridbag->entries.items[i];
            if (!entry->comp->visible || entry->comp->parent != parent) {
                continue;
            }
            Dimension size = jcomponent_get_preferred_size(entry->comp);
            const GridBagConstraints *c = &entry->c;
            if (entry->w == span) {
                int need = size.width + c->ipadx + c->insets.left + c->insets.right;
                int have = 0;
                double wsum = 0;
                for (int k = entry->x; k < entry->x + entry->w; k++) {
                    have += gridbag->colw[k];
                    wsum += gridbag->colwt[k];
                }
                if (need > have) {
                    int extra = need - have;
                    if (wsum > 0) {
                        int given = 0;
                        for (int k = entry->x; k < entry->x + entry->w; k++) {
                            int add = (int)(extra * gridbag->colwt[k] / wsum);
                            gridbag->colw[k] += add;
                            given += add;
                        }
                        gridbag->colw[entry->x + entry->w - 1] += extra - given;
                    } else {
                        gridbag->colw[entry->x + entry->w - 1] += extra;
                    }
                }
                if (c->weightx > wsum) {
                    gridbag->colwt[entry->x + entry->w - 1] += c->weightx - wsum;
                }
            }
            if (entry->h == span) {
                int need = size.height + c->ipady + c->insets.top + c->insets.bottom;
                int have = 0;
                double wsum = 0;
                for (int k = entry->y; k < entry->y + entry->h; k++) {
                    have += gridbag->rowh[k];
                    wsum += gridbag->rowwt[k];
                }
                if (need > have) {
                    int extra = need - have;
                    if (wsum > 0) {
                        int given = 0;
                        for (int k = entry->y; k < entry->y + entry->h; k++) {
                            int add = (int)(extra * gridbag->rowwt[k] / wsum);
                            gridbag->rowh[k] += add;
                            given += add;
                        }
                        gridbag->rowh[entry->y + entry->h - 1] += extra - given;
                    } else {
                        gridbag->rowh[entry->y + entry->h - 1] += extra;
                    }
                }
                if (c->weighty > wsum) {
                    gridbag->rowwt[entry->y + entry->h - 1] += c->weighty - wsum;
                }
            }
        }
    }
}

static Dimension gb_pref(LayoutManager *l, JComponent *parent) {
    GbImpl *gridbag = (GbImpl *)l;
    gb_assign(gridbag, parent);
    gb_measure(gridbag, parent);
    Insets insets = jcontainer_get_insets(parent);
    int w = 0;
    int h = 0;
    for (int i = 0; i < gridbag->ncols; i++) {
        w += gridbag->colw[i];
    }
    for (int i = 0; i < gridbag->nrows; i++) {
        h += gridbag->rowh[i];
    }
    return dimension_make(w + insets.left + insets.right, h + insets.top + insets.bottom);
}

/* distributes "extra" (positive or negative) among n slots by weight */
static int distribute(int *sizes, const double *wt, int n, int extra) {
    if (n <= 0) {
        return 0;
    }
    double ws = 0;
    for (int i = 0; i < n; i++) {
        ws += wt[i];
    }
    if (ws > 0) {
        int given = 0;
        int lastw = -1;
        for (int i = 0; i < n; i++) {
            if (wt[i] <= 0) {
                continue;
            }
            int add = (int)(extra * wt[i] / ws);
            if (sizes[i] + add < 0) {
                add = -sizes[i];
            }
            sizes[i] += add;
            given += add;
            lastw = i;
        }
        if (lastw >= 0) {
            int rest = extra - given;
            if (sizes[lastw] + rest < 0) {
                rest = -sizes[lastw];
            }
            sizes[lastw] += rest;
            given += rest;
        }
        return extra - given; /* what could not be distributed */
    }
    if (extra < 0) { /* no weights and no room: shrink from the end */
        int rem = -extra;
        for (int i = n - 1; i >= 0 && rem > 0; i--) {
            int take = nsw_min(rem, sizes[i]);
            sizes[i] -= take;
            rem -= take;
        }
        return 0;
    }
    return extra; /* spare room: the grid is centered */
}

static void gb_layout(LayoutManager *l, JComponent *parent) {
    GbImpl *gridbag = (GbImpl *)l;
    gb_assign(gridbag, parent);
    gb_measure(gridbag, parent);
    Insets insets = jcontainer_get_insets(parent);
    int W = parent->bounds.width - insets.left - insets.right;
    int H = parent->bounds.height - insets.top - insets.bottom;
    int pw = 0;
    int ph = 0;
    for (int i = 0; i < gridbag->ncols; i++) {
        pw += gridbag->colw[i];
    }
    for (int i = 0; i < gridbag->nrows; i++) {
        ph += gridbag->rowh[i];
    }
    int leftx = distribute(gridbag->colw, gridbag->colwt, gridbag->ncols, W - pw);
    int lefty = distribute(gridbag->rowh, gridbag->rowwt, gridbag->nrows, H - ph);
    /* space nobody wanted: the grid is centered */
    int ox = insets.left;
    if (leftx > 0) {
        ox += leftx / 2;
    }
    int oy = insets.top;
    if (lefty > 0) {
        oy += lefty / 2;
    }
    for (int i = 0; i < gridbag->entries.n; i++) {
        GbEntry *entry = gridbag->entries.items[i];
        if (entry->comp->parent != parent) {
            continue;
        }
        const GridBagConstraints *c = &entry->c;
        int cx = ox;
        int cy = oy;
        int cw = 0;
        int ch = 0;
        for (int k = 0; k < entry->x; k++) {
            cx += gridbag->colw[k];
        }
        for (int k = 0; k < entry->y; k++) {
            cy += gridbag->rowh[k];
        }
        for (int k = entry->x; k < entry->x + entry->w && k < gridbag->ncols; k++) {
            cw += gridbag->colw[k];
        }
        for (int k = entry->y; k < entry->y + entry->h && k < gridbag->nrows; k++) {
            ch += gridbag->rowh[k];
        }
        cx += c->insets.left;
        cy += c->insets.top;
        cw = nsw_max(0, cw - c->insets.left - c->insets.right);
        ch = nsw_max(0, ch - c->insets.top - c->insets.bottom);
        Dimension size = jcomponent_get_preferred_size(entry->comp);
        int w = nsw_min(cw, size.width + c->ipadx);
        int h = nsw_min(ch, size.height + c->ipady);
        if (c->fill == GridBagConstraints_BOTH || c->fill == GridBagConstraints_HORIZONTAL) {
            w = cw;
        }
        if (c->fill == GridBagConstraints_BOTH || c->fill == GridBagConstraints_VERTICAL) {
            h = ch;
        }
        int x = cx + (cw - w) / 2;
        int y = cy + (ch - h) / 2;
        switch (c->anchor) {
            case GridBagConstraints_NORTH:
                y = cy;
                break;
            case GridBagConstraints_SOUTH:
                y = cy + ch - h;
                break;
            case GridBagConstraints_WEST:
                x = cx;
                break;
            case GridBagConstraints_EAST:
                x = cx + cw - w;
                break;
            case GridBagConstraints_NORTHWEST:
                x = cx;
                y = cy;
                break;
            case GridBagConstraints_NORTHEAST:
                x = cx + cw - w;
                y = cy;
                break;
            case GridBagConstraints_SOUTHWEST:
                x = cx;
                y = cy + ch - h;
                break;
            case GridBagConstraints_SOUTHEAST:
                x = cx + cw - w;
                y = cy + ch - h;
                break;
            default:
                break;
        }
        entry->comp->bounds = rectangle_make(x, y, w, h);
    }
}

static const LayoutClass gridbag_class = {
    .add = gb_add,
    .remove = gb_remove,
    .preferred = gb_pref,
    .minimum = gb_pref,
    .layout = gb_layout,
    .destroy = gb_destroy,
    .name = "GridBagLayout",
};

LayoutManager *gridbaglayout_new(void) {
    GbImpl *gridbag = calloc(1, sizeof *gridbag);
    if (!gridbag) {
        nsw_fatal("out of memory");
    }
    gridbag->base.cls = &gridbag_class;
    return &gridbag->base;
}
