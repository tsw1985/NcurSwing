/* VIEW: "Add contact" = the contact form, empty. */
#include "views.h"

bool add_contact_view(App *app, Contact *new_contact) {
    contact_set(new_contact, "", "", "");
    return contact_dialog_run(app, "New contact", "Add", new_contact);
}
