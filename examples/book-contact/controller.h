/* CONTROLLER: reacts to the user's commands, changes the model and updates the views. */
#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "app.h"

void controller_create_actions(App *app); /* creates app->add_action, ... */
void controller_free_actions(App *app);

void controller_add_contact(App *app);
void controller_edit_contact(App *app);
void controller_delete_contact(App *app);
bool controller_save(App *app);
void controller_quit(App *app); /* asks to save the changes first */
void controller_selection_changed(App *app);

#endif
