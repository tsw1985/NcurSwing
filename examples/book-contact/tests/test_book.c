/* Tests of the phone book: the model alone, the main window on a virtual screen
 * (nswing_test.h), and the dialogs (answered by a "modal handler", like a user would). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <nswing_test.h>
#include "app.h"
#include "controller.h"
#include "views.h"

static int failures;
#define CHECK(cond)                                                  \
    do {                                                             \
        if (!(cond)) {                                               \
            failures++;                                              \
            printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                            \
    } while (0)

/* the text of a field of contact "index", or "" when there is no such contact (the test fails
 * with a message instead of crashing) */
static const char *name_of(ContactBook *book, int index) {
    Contact *contact = contactbook_get(book, index);
    if (contact == NULL) {
        return "";
    }
    return contact->name;
}

static void test_model(void) {
    char path[] = "/tmp/test_contact_XXXXXX"; /* a temporary file, wherever the test runs */
    int fd = mkstemp(path);
    CHECK(fd >= 0);
    close(fd);
    ContactBook book;
    contactbook_init(&book, path);
    Contact c;
    contact_set(&c, "Ana", "García", "600 111 222");
    CHECK(contact_validate(&c) == NULL);
    contactbook_add(&book, &c);
    contact_set(&c, "Bruno", "Díaz", "12");
    CHECK(contact_validate(&c) != NULL); /* too few digits */
    contact_set(&c, "", "x", "123");
    CHECK(contact_validate(&c) != NULL);           /* no name */
    contact_set(&c, "Bruno", "Dí\taz", "555 123"); /* tabs are removed */
    contactbook_add(&book, &c);
    CHECK(contactbook_get(&book, 1) != NULL);
    CHECK(strcmp(contactbook_get(&book, 1)->first_name, "Dí az") == 0);
    CHECK(contactbook_count(&book) == 2 && book.modified);

    CHECK(contactbook_save(&book) && !book.modified); /* save and load again */
    ContactBook again;
    contactbook_init(&again, path);
    CHECK(contactbook_load(&again));
    CHECK(contactbook_count(&again) == 2);
    if (contactbook_count(&again) < 2) {
        contactbook_free(&book);
        contactbook_free(&again);
        unlink(path);
        return; /* already failed: the rest would only repeat it */
    }
    CHECK(strcmp(contactbook_get(&again, 0)->phone, "600 111 222") == 0);

    CHECK(contact_matches(contactbook_get(&again, 0), "garc")); /* search ignores case */
    CHECK(!contact_matches(contactbook_get(&again, 0), "bruno"));
    contactbook_remove(&again, 0);
    CHECK(contactbook_count(&again) == 1);
    CHECK(strcmp(name_of(&again, 0), "Bruno") == 0);
    contactbook_free(&book);
    contactbook_free(&again);
    unlink(path);
}

static void test_main_window(void) {
    static App app;
    nswtest_init(80, 24);
    contactbook_init(&app.book, "build/unused.dat");
    const char *rows[][3] = {{"Ana", "García", "600 111 222"},
                             {"Bruno", "Díaz", "555 1234"},
                             {"Carla", "Ruiz", "612 000"}};
    for (int i = 0; i < 3; i++) {
        Contact c;
        contact_set(&c, rows[i][0], rows[i][1], rows[i][2]);
        contactbook_add(&app.book, &c);
    }
    app.book.modified = false;
    controller_create_actions(&app);
    JFrame *f = main_window_new(&app);
    jframe_set_visible(f, true);
    nswtest_flush();

    CHECK(nswtest_screen_contains("Phone book"));
    CHECK(nswtest_screen_contains("Carla"));
    CHECK(nswtest_screen_contains("3 contacts · 3 shown"));
    CHECK(!action_is_enabled(app.edit_action)); /* nothing selected yet */

    main_window_select_contact(&app, 1);
    nswtest_flush();
    CHECK(main_window_selected_contact(&app) == 1);
    CHECK(action_is_enabled(app.edit_action) && action_is_enabled(app.delete_action));

    jcomponent_request_focus(app.search); /* search */
    nswtest_type("ruiz");
    CHECK(nswtest_screen_contains("3 contacts · 1 shown"));
    CHECK(!nswtest_screen_contains("Bruno"));

    jcomponent_destroy(f);
    jcomponent_destroy(app.table_popup);
    nswtest_shutdown();
    controller_free_actions(&app);
    contactbook_free(&app.book);
}

/* ---------------- the dialogs ---------------- */

/* the keys the next dialog receives (one string per key; "TYPE:" types text) */
static const char *g_answer[8];

static void answer_dialog(JFrame *dialog, void *data) {
    (void)dialog;
    (void)data;
    for (int i = 0; i < 8 && g_answer[i] != NULL; i++) {
        if (strncmp(g_answer[i], "TYPE:", 5) == 0) {
            nswtest_type(g_answer[i] + 5);
        } else {
            nswtest_press(g_answer[i]);
        }
    }
}

static void set_answer(const char *k1,
                       const char *k2,
                       const char *k3,
                       const char *k4,
                       const char *k5,
                       const char *k6) {
    memset(g_answer, 0, sizeof g_answer);
    g_answer[0] = k1;
    g_answer[1] = k2;
    g_answer[2] = k3;
    g_answer[3] = k4;
    g_answer[4] = k5;
    g_answer[5] = k6;
}

static void test_dialogs(void) {
    static App app;
    nswtest_init(80, 24);
    nswtest_set_modal_handler(answer_dialog, NULL);
    contactbook_init(&app.book, "/tmp/unused_contact.dat");
    Contact ana;
    contact_set(&ana, "Ana", "García", "600 111 222");
    contactbook_add(&app.book, &ana);
    controller_create_actions(&app);
    JFrame *f = main_window_new(&app);
    jframe_set_visible(f, true);
    nswtest_flush();

    /* "New contact": the form is filled and accepted */
    set_answer("TYPE:Diego", "TAB", "TYPE:Sanz", "TAB", "TYPE:+34 911 22 33", "ENTER");
    controller_add_contact(&app);
    nswtest_flush(); /* repaint before reading the screen */
    CHECK(contactbook_count(&app.book) == 2);
    CHECK(nswtest_screen_contains("Diego"));

    /* an invalid phone: the dialog stays open (error shown), then it is cancelled */
    set_answer("TYPE:Eva", "TAB", "TAB", "TYPE:1", "ENTER", "ESCAPE");
    controller_add_contact(&app);
    CHECK(contactbook_count(&app.book) == 2);

    /* "Edit": the name of the selected contact changes */
    main_window_select_contact(&app, 0);
    set_answer("ctrl A", "TYPE:Anabel", "ENTER", NULL, NULL, NULL);
    controller_edit_contact(&app);
    CHECK(strcmp(name_of(&app.book, 0), "Anabel") == 0);

    /* "Delete": the confirmation is answered "Yes" (the default button) */
    main_window_select_contact(&app, 0);
    set_answer("ENTER", NULL, NULL, NULL, NULL, NULL);
    controller_delete_contact(&app);
    CHECK(contactbook_count(&app.book) == 1);
    CHECK(app.book.modified);

    jcomponent_destroy(f);
    jcomponent_destroy(app.table_popup);
    nswtest_shutdown();
    controller_free_actions(&app);
    contactbook_free(&app.book);
}

int main(void) {
    test_model();
    test_main_window();
    test_dialogs();
    if (failures) {
        printf("TESTS FAILED\n");
    } else {
        printf("ALL TESTS PASSED\n");
    }
    if (failures) {
        return 1;
    } else {
        return 0;
    }
}
