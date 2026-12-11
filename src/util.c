/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* Utilities: lists, listener records and UTF-8 text. */
#include "nsw_internal.h"
#include <locale.h>
#include <stdarg.h>
#include <stdio.h>
#include <wctype.h>

/* ---------------- NswList ---------------- */
static void list_grow(NswList *list) {
    if (list->n < list->cap) {
        return;
    }
    if (list->cap) {
        list->cap = list->cap * 2;
    } else {
        list->cap = 8;
    }
    list->items = realloc(list->items, sizeof(void *) * (size_t)list->cap);
    if (!list->items) {
        nsw_fatal("out of memory");
    }
}

void nsw_list_add(NswList *list, void *item) {
    list_grow(list);
    list->items[list->n] = item;
    list->n++;
}

void nsw_list_insert(NswList *list, int index, void *item) {
    if (index < 0 || index > list->n) {
        index = list->n;
    }
    list_grow(list);
    memmove(&list->items[index + 1],
            &list->items[index],
            sizeof(void *) * (size_t)(list->n - index));
    list->items[index] = item;
    list->n++;
}

int nsw_list_index(const NswList *list, const void *item) {
    for (int i = 0; i < list->n; i++) {
        if (list->items[i] == item) {
            return i;
        }
    }
    return -1;
}

bool nsw_list_remove(NswList *list, void *item) {
    int i = nsw_list_index(list, item);
    if (i < 0) {
        return false;
    }
    memmove(&list->items[i], &list->items[i + 1], sizeof(void *) * (size_t)(list->n - i - 1));
    list->n--;
    return true;
}

void nsw_list_clear(NswList *list) {
    free(list->items);
    list->items = NULL;
    list->n = 0;
    list->cap = 0;
}

void nsw_list_free_all(NswList *list) {
    for (int i = 0; i < list->n; i++) {
        free(list->items[i]);
    }
    nsw_list_clear(list);
}

/* ---------------- NswRec ---------------- */
static int g_next_id = 1;

int nsw_rec_add(NswList *list, const NswRec *record) {
    NswRec *copy = malloc(sizeof *copy);
    if (!copy) {
        nsw_fatal("out of memory");
    }
    *copy = *record;
    copy->id = g_next_id;
    g_next_id++;
    nsw_list_add(list, copy);
    return copy->id;
}

void nsw_rec_remove_id(NswList *list, int id) {
    for (int i = 0; i < list->n; i++) {
        NswRec *record = NSW_REC(list, i);
        if (record->id == id) {
            nsw_list_remove(list, record);
            free(record);
            return;
        }
    }
}

void nsw_rec_remove_fn(NswList *list, NswFn fn, void *data) {
    for (int i = 0; i < list->n; i++) {
        NswRec *record = NSW_REC(list, i);
        if (record->fn == fn && record->data == data) {
            nsw_list_remove(list, record);
            free(record);
            return;
        }
    }
}

/* ---------------- text ---------------- */
/* malloc / realloc that never return NULL: without memory the program stops with a message */
void *nsw_malloc(size_t size) {
    void *memory = malloc(size);
    if (memory == NULL) {
        nsw_fatal("out of memory");
    }
    return memory;
}

void *nsw_realloc(void *old_memory, size_t size) {
    void *memory = realloc(old_memory, size);
    if (memory == NULL) {
        nsw_fatal("out of memory");
    }
    return memory;
}

/* *slot = a copy of value (NULL stays NULL), then the old text is freed. The copy is made
 * BEFORE freeing, so set_x(obj, get_x(obj)) is safe even when value points to the old text. */
void nsw_set_string(char **slot, const char *value) {
    char *copy = NULL;
    if (value != NULL) {
        copy = nsw_strdup(value);
    }
    free(*slot);
    *slot = copy;
}

char *nsw_strdup(const char *s) {
    if (!s) {
        s = "";
    }
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (!d) {
        nsw_fatal("out of memory");
    }
    memcpy(d, s, n);
    return d;
}

/* Own UTF-8 codec: does not depend on the locale (works before nswing_init) */
wchar_t *nsw_utf8_to_wcs(const char *s, int *out_len) {
    if (!s) {
        s = "";
    }
    size_t cap = strlen(s) + 1;
    wchar_t *w = malloc(sizeof(wchar_t) * cap);
    if (!w) {
        nsw_fatal("out of memory");
    }
    size_t n = 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        unsigned c = *p;
        int extra;
        if (c >= 0xF0 && c < 0xF8) {
            extra = 3;
        } else if (c >= 0xE0) {
            extra = 2;
        } else if (c >= 0xC2 && c < 0xE0) {
            extra = 1;
        } else {
            extra = 0;
        }
        if (c >= 0xF8) {
            extra = 0;
        }
        unsigned cp;
        if (extra == 3) {
            cp = c & 0x07;
        } else if (extra == 2) {
            cp = c & 0x0F;
        } else if (extra == 1) {
            cp = c & 0x1F;
        } else {
            cp = c;
        }
        int k;
        for (k = 1; k <= extra; k++) {
            if ((p[k] & 0xC0) != 0x80) {
                break;
            }
            cp = (cp << 6) | (p[k] & 0x3F);
        }
        if (k <= extra || (c >= 0x80 && extra == 0)) { /* invalid sequence: Latin-1 */
            w[n] = (wchar_t)c;
            n++;
            p++;
            continue;
        }
        w[n] = (wchar_t)cp;
        n++;
        p += 1 + extra;
    }
    w[n] = 0;
    if (out_len) {
        *out_len = (int)n;
    }
    return w;
}

char *nsw_wcs_to_utf8(const wchar_t *s, int len) {
    char *out = malloc((size_t)len * 4 + 1);
    if (!out) {
        nsw_fatal("out of memory");
    }
    size_t pos = 0;
    for (int i = 0; i < len; i++) {
        unsigned c = (unsigned)s[i];
        if (c < 0x80) {
            out[pos] = (char)c;
            pos++;
        } else if (c < 0x800) {
            out[pos] = (char)(0xC0 | (c >> 6));
            pos++;
            out[pos] = (char)(0x80 | (c & 0x3F));
            pos++;
        } else if (c < 0x10000) {
            out[pos] = (char)(0xE0 | (c >> 12));
            pos++;
            out[pos] = (char)(0x80 | ((c >> 6) & 0x3F));
            pos++;
            out[pos] = (char)(0x80 | (c & 0x3F));
            pos++;
        } else if (c < 0x110000) {
            out[pos] = (char)(0xF0 | (c >> 18));
            pos++;
            out[pos] = (char)(0x80 | ((c >> 12) & 0x3F));
            pos++;
            out[pos] = (char)(0x80 | ((c >> 6) & 0x3F));
            pos++;
            out[pos] = (char)(0x80 | (c & 0x3F));
            pos++;
        } else {
            out[pos] = '?';
            pos++;
        }
    }
    out[pos] = 0;
    return out;
}

static void ensure_locale(void) {
    static bool done;
    if (done) {
        return;
    }
    done = true;
    const char *l = setlocale(LC_CTYPE, NULL);
    if (!l || strcmp(l, "C") == 0 || strcmp(l, "POSIX") == 0) {
        setlocale(LC_CTYPE, "");
    }
}

int nsw_wc_width(wchar_t c) {
    if (c < 0x7F) {
        return 1;
    }
    ensure_locale();
    int w = wcwidth(c);
    if (w < 0) {
        return 1;
    } else {
        return w;
    }
}

int nsw_wcs_width(const wchar_t *s, int n) {
    int w = 0;
    for (int i = 0; i < n; i++) {
        w += nsw_wc_width(s[i]);
    }
    return w;
}

int nswing_string_width(const char *utf8) {
    return nsw_string_width(utf8);
}

int nsw_string_width(const char *utf8) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(utf8, &n);
    int width = nsw_wcs_width(w, n);
    free(w);
    return width;
}

_Noreturn void nsw_fatal(const char *fmt, ...) {
    nswing_shutdown();
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "NcurSwing: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    abort();
}
