/* MODEL: the contacts and the address book.
 * Plain C, nothing about windows: it could be used by a command-line program too. */
#ifndef CONTACT_H
#define CONTACT_H

#include <stdbool.h>

#define CONTACT_NAME_MAX  40 /* characters (the text fields use the same limits) */
#define CONTACT_PHONE_MAX 20

typedef struct {
    char name[CONTACT_NAME_MAX * 4 + 1]; /* UTF-8: up to 4 bytes per character */
    char first_name[CONTACT_NAME_MAX * 4 + 1];
    char phone[CONTACT_PHONE_MAX * 4 + 1];
} Contact;

typedef struct {
    Contact *items; /* dynamic array */
    int count;
    int capacity;
    bool modified;  /* changed since it was loaded or saved */
    char path[512]; /* file where it is stored */
} ContactBook;

void contactbook_init(ContactBook *book, const char *path);
void contactbook_free(ContactBook *book);
bool contactbook_load(ContactBook *book); /* false if the file could not be read */
bool contactbook_save(ContactBook *book);

int contactbook_count(const ContactBook *book);
Contact *contactbook_get(ContactBook *book, int index);
int contactbook_add(ContactBook *book, const Contact *c); /* returns its index */
void contactbook_update(ContactBook *book, int index, const Contact *c);
void contactbook_remove(ContactBook *book, int index);

void contact_set(Contact *c, const char *name, const char *first_name, const char *phone);
const char *contact_validate(const Contact *c);           /* NULL if valid, otherwise the error */
bool contact_matches(const Contact *c, const char *text); /* for the search box */

#endif
