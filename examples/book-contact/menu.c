/* VIEW: menu bar, toolbar and the table's popup menu.
 * They are all built from the same Actions (created by the controller), so the
 * text, the shortcut and the enabled state are always the same everywhere. */
#include "views.h"

JMenuBar *menu_bar_new(App *app) {
    JMenu *file = jmenu_new("File");
    jmenuitem_set_mnemonic(file, 'F');
    jmenu_add_action(file, app->save_action);
    jmenu_add_separator(file);
    JMenuItem *quit = jmenu_add_action(file, app->quit_action);
    jmenuitem_set_accelerator(quit, keystroke_parse("ctrl Q")); /* Ctrl+Q closes the window */

    JMenu *contacts = jmenu_new("Contacts");
    jmenuitem_set_mnemonic(contacts, 'C');
    jmenu_add_action(contacts, app->add_action);
    jmenu_add_action(contacts, app->edit_action);
    jmenu_add_action(contacts, app->delete_action);

    JMenu *help = jmenu_new("Help");
    jmenuitem_set_mnemonic(help, 'H');
    jmenu_add_action(help, app->about_action);

    JMenuBar *bar = jmenubar_new();
    jmenubar_add(bar, file);
    jmenubar_add(bar, contacts);
    jmenubar_add(bar, help);
    return bar;
}

JToolBar *tool_bar_new(App *app) {
    JToolBar *bar = jtoolbar_new();
    jtoolbar_add_action(bar, app->add_action);
    jtoolbar_add_action(bar, app->edit_action);
    jtoolbar_add_action(bar, app->delete_action);
    jtoolbar_add_separator(bar);
    jtoolbar_add_action(bar, app->save_action);
    return bar;
}

JPopupMenu *table_popup_new(App *app) {
    JPopupMenu *popup = jpopupmenu_new();
    jpopupmenu_add_action(popup, app->edit_action);
    jpopupmenu_add_action(popup, app->delete_action);
    jpopupmenu_add_separator(popup);
    jpopupmenu_add_action(popup, app->add_action);
    return popup;
}
