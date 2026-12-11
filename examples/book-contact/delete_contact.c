/* VIEW: "Delete contact" = a confirmation with JOptionPane. */
#include <stdio.h>
#include "views.h"

bool delete_contact_view(App *app, const Contact *contact) {
    char message[512];
    snprintf(message,
             sizeof message,
             "Delete this contact?\n\n%s %s\n%s",
             contact->name,
             contact->first_name,
             contact->phone);
    int answer = joptionpane_show_confirm_dialog_type(app->frame,
                                                      message,
                                                      "Delete contact",
                                                      JOptionPane_YES_NO_OPTION,
                                                      JOptionPane_WARNING_MESSAGE);
    return answer == JOptionPane_YES_OPTION;
}
