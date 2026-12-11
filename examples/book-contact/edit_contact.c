/* VIEW: "Edit contact" = the contact form, filled with the contact. */
#include "views.h"

bool edit_contact_view(App *app, Contact *contact) {
    return contact_dialog_run(app, "Edit contact", "Save", contact);
}
