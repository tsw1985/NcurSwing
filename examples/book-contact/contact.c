/* MODEL: implementation. The file format is one contact per line:
 *     name<TAB>first name<TAB>phone                                         */
#include "contact.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* copies a field, replacing tabs and line breaks (they would break the file) */
static void copy_field(char *dst, size_t size, const char *src) {
    size_t i = 0;
    for (; src && src[i] && i < size - 1; i++) {
        char c = src[i];
        if (c == '\t' || c == '\n' || c == '\r') {
            c = ' '; /* the file uses tabs and newlines as separators */
        }
        dst[i] = c;
    }
    dst[i] = '\0';
}

void contact_set(Contact *c, const char *name, const char *first_name, const char *phone) {
    copy_field(c->name, sizeof c->name, name);
    copy_field(c->first_name, sizeof c->first_name, first_name);
    copy_field(c->phone, sizeof c->phone, phone);
}

/* ---------------- the book ---------------- */
void contactbook_init(ContactBook *book, const char *path) {
    memset(book, 0, sizeof *book);
    snprintf(book->path, sizeof book->path, "%s", path);
}

void contactbook_free(ContactBook *book) {
    free(book->items);
    book->items = NULL;
    book->count = 0;
    book->capacity = 0;
}

int contactbook_count(const ContactBook *book) {
    return book->count;
}

Contact *contactbook_get(ContactBook *book, int index) {
    if (index < 0 || index >= book->count) {
        return NULL;
    }
    return &book->items[index];
}

int contactbook_add(ContactBook *book, const Contact *c) {
    if (book->count == book->capacity) {
        if (book->capacity) {
            book->capacity = book->capacity * 2;
        } else {
            book->capacity = 16;
        }
        book->items = realloc(book->items, sizeof(Contact) * (size_t)book->capacity);
        if (!book->items) {
            perror("realloc");
            exit(1);
        }
    }
    book->items[book->count] = *c;
    book->modified = true;
    return book->count++;
}

void contactbook_update(ContactBook *book, int index, const Contact *c) {
    if (index < 0 || index >= book->count) {
        return;
    }
    book->items[index] = *c;
    book->modified = true;
}

void contactbook_remove(ContactBook *book, int index) {
    if (index < 0 || index >= book->count) {
        return;
    }
    memmove(&book->items[index],
            &book->items[index + 1],
            sizeof(Contact) * (size_t)(book->count - index - 1));
    book->count--;
    book->modified = true;
}

/* ---------------- file ---------------- */
bool contactbook_load(ContactBook *book) {
    FILE *f = fopen(book->path, "r");
    if (!f) {
        return false;
    }
    char line[1024];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }
        char *name = line;
        char *first = strchr(name, '\t');
        if (first) {
            *first = '\0'; /* the name ends here */
            first = first + 1;
        } else {
            first = "";
        }
        char *phone = strchr(first, '\t');
        if (phone) {
            *phone = '\0'; /* the first name ends here */
            phone = phone + 1;
        } else {
            phone = "";
        }
        Contact c;
        contact_set(&c, name, first, phone);
        contactbook_add(book, &c);
    }
    fclose(f);
    book->modified = false;
    return true;
}

bool contactbook_save(ContactBook *book) {
    FILE *f = fopen(book->path, "w");
    if (!f) {
        return false;
    }
    for (int i = 0; i < book->count; i++) {
        Contact *c = &book->items[i];
        fprintf(f, "%s\t%s\t%s\n", c->name, c->first_name, c->phone);
    }
    bool ok = fclose(f) == 0;
    if (ok) {
        book->modified = false;
    }
    return ok;
}

/* ---------------- rules ---------------- */
const char *contact_validate(const Contact *c) {
    if (c->name[0] == '\0') {
        return "The name is required.";
    }
    int digits = 0;
    for (const char *p = c->phone; *p; p++) {
        if (isdigit((unsigned char)*p)) {
            digits++;
        }
    }
    if (digits < 3) {
        return "The phone needs at least 3 digits.";
    }
    return NULL;
}

/* case-insensitive "contains" (ASCII letters) */
static bool contains(const char *text, const char *query) {
    size_t n = strlen(query);
    if (n == 0) {
        return true;
    }
    for (; *text; text++) {
        size_t i = 0;
        while (i < n && text[i] &&
               tolower((unsigned char)text[i]) == tolower((unsigned char)query[i])) {
            i++;
        }
        if (i == n) {
            return true;
        }
    }
    return false;
}

bool contact_matches(const Contact *c, const char *text) {
    return contains(c->name, text) || contains(c->first_name, text) || contains(c->phone, text);
}
