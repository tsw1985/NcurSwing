/* The state of the application, shared by the controller and the views.
 * One instance lives in main.c and a pointer to it is passed to every listener. */
#ifndef APP_H
#define APP_H

#include <nswing.h>
#include "contact.h"

typedef struct {
    /* model */
    ContactBook book;
    TableModel *table_model; /* shows the book in the JTable (see main_window.c) */

    /* widgets the program needs to reach later */
    JFrame *frame;
    JTable *table;
    JTextField *search;
    JLabel *status;
    JPopupMenu *table_popup; /* a popup menu is a window of its own: freed in main.c */

    /* commands: each Action is shared by the menu, the toolbar, the popup and the keys */
    Action *add_action;
    Action *edit_action;
    Action *delete_action;
    Action *save_action;
    Action *quit_action;
    Action *about_action;
} App;

#endif
