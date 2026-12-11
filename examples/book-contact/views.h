/* VIEWS: everything the user sees. Each view lives in its own file. */
#ifndef VIEWS_H
#define VIEWS_H

#include "app.h"

/* main_window.c: the window with the table, the search box and the status bar */
JFrame *main_window_new(App *app);
void main_window_refresh(App *app);         /* after the model changed */
int main_window_selected_contact(App *app); /* index in the book, or -1 */
void main_window_select_contact(App *app, int index);

/* menu.c: menu bar, toolbar and the table's popup menu */
JMenuBar *menu_bar_new(App *app);
JToolBar *tool_bar_new(App *app);
JPopupMenu *table_popup_new(App *app);

/* contact_dialog.c: the form shared by "add" and "edit" (a modal JDialog) */
bool contact_dialog_run(App *app, const char *title, const char *ok_text, Contact *contact);

/* add_contact.c, edit_contact.c, delete_contact.c: one view per operation */
bool add_contact_view(App *app, Contact *new_contact);      /* true: the user pressed "Add" */
bool edit_contact_view(App *app, Contact *contact);         /* true: the user pressed "Save" */
bool delete_contact_view(App *app, const Contact *contact); /* true: the user confirmed */

#endif
