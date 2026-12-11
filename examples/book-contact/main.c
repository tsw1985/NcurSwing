/* Phone book: a small CRUD with NcurSwing, split into Model-View-Controller.
 *
 *   MODEL       contact.c         the contacts, the rules and the file contact.dat
 *   VIEWS       main_window.c     table + search + status bar
 *               menu.c            menu bar, toolbar, popup menu
 *               contact_dialog.c  the form (shared by add and edit)
 *               add_contact.c, edit_contact.c, delete_contact.c
 *   CONTROLLER  controller.c      the commands (Actions): add, edit, delete, save, quit
 *
 * Usage: ./book-contact [file]      (default: contact.dat)                   */
#include "app.h"
#include "controller.h"
#include "views.h"

/* the first time there is no file: a few contacts to start with */
static void add_samples(ContactBook *book) {
    const char *samples[][3] = {
        {"Ana", "García", "+34 600 111 222"},
        {"Bruno", "Díaz", "(555) 987-6543"},
        {"Carla", "Ruiz", "612 345 678"},
    };
    for (int i = 0; i < 3; i++) {
        Contact c;
        contact_set(&c, samples[i][0], samples[i][1], samples[i][2]);
        contactbook_add(book, &c);
    }
    book->modified = false;
}

int main(int argc, char **argv) {
    static App app; /* shared by every listener */

    const char *file = "contact.dat"; /* default file */
    if (argc > 1) {
        file = argv[1]; /* "./book-contact other.dat" */
    }
    contactbook_init(&app.book, file);
    if (!contactbook_load(&app.book)) {
        add_samples(&app.book);
    }

    controller_create_actions(&app);
    JFrame *frame = main_window_new(&app);
    jframe_set_visible(frame, true);
    main_window_select_contact(&app, 0);

    int rc = nswing_main_loop(); /* until "Quit" */

    jcomponent_destroy(frame);           /* the window and everything inside */
    jcomponent_destroy(app.table_popup); /* the popup menu is a separate window */
    controller_free_actions(&app);       /* the Actions are ours */
    contactbook_free(&app.book);
    return rc;
}
