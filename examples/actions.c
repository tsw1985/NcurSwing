/* Action + JToolBar + KeyStroke/InputMap: the same Action is used in the menu,
 * in the toolbar and through a keyboard shortcut. Disabling the Action disables
 * the menu item and the button at the same time. */
#include <stdio.h>
#include <nswing.h>

typedef struct {
    Action *new_doc;
    Action *open;
    Action *save;
    Action *bold;
    Action *lock;
    JTextArea *area;
    JLabel *status;
    int counter;
} App;

static void say(App *a, const char *s) {
    jlabel_set_text(a->status, s);
}
static void a_new(ActionEvent *e, void *d) {
    App *a = d;
    jtextarea_set_text(a->area, "");
    say(a, "Action \"New\"");
}
static void a_open(ActionEvent *e, void *d) {
    say(d, "Action \"Open\"");
}
static void a_save(ActionEvent *e, void *d) {
    App *a = d;
    char b[64];
    a->counter++;
    snprintf(b, sizeof b, "Action \"Save\" (%d times)", a->counter);
    say(a, b);
}
static void a_bold(ActionEvent *e, void *d) {
    App *a = d;
    int st = jcomponent_get_font_style(a->area);
    if (st & Font_BOLD) {
        jcomponent_set_font_style(a->area, st & ~Font_BOLD); /* remove bold */
    } else {
        jcomponent_set_font_style(a->area, st | Font_BOLD); /* add bold */
    }
    say(a, "Action \"Bold\"");
}
static void a_lock(ActionEvent *e, void *d) {
    App *a = d;
    bool en = !action_is_enabled(a->save);
    action_set_enabled(a->save, en); /* affects the menu, the button and the shortcut */
    if (en) {
        action_set_name(a->lock, "Lock Save");
        say(a, "\"Save\" enabled");
    } else {
        action_set_name(a->lock, "Unlock Save");
        say(a, "\"Save\" disabled: look at the menu and the toolbar");
    }
}
/* A shortcut that is in no menu: InputMap WHEN_IN_FOCUSED_WINDOW */
static void a_time(ActionEvent *e, void *d) {
    App *a = d;
    jtextcomponent_replace_selection(a->area, "[" __TIME__ "]");
    say(a, "Ctrl+T: shortcut registered with InputMap/ActionMap");
}
static void a_focused(ActionEvent *e, void *d) {
    say(d, "Alt+M: WHEN_FOCUSED binding of the text area");
}

static Action *
act(const char *name, const char *tip, const char *acc, wchar_t mn, ActionListener fn, App *a) {
    Action *x = action_new(name, fn, a);
    action_set_short_description(x, tip);
    if (acc) {
        action_set_accelerator(x, keystroke_parse(acc));
    }
    if (mn) {
        action_set_mnemonic(x, mn);
    }
    return x;
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("Action, JToolBar and InputMap");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    a.new_doc = act("New", "New document (Ctrl+N)", "ctrl N", 'N', a_new, &a);
    a.open = act("Open", "Open a document (Ctrl+O)", "ctrl O", 'O', a_open, &a);
    a.save = act("Save", "Save (Ctrl+S)", "ctrl S", 'S', a_save, &a);
    a.bold = act("Bold", "Bold text (Ctrl+B)", "ctrl B", 'B', a_bold, &a);
    a.lock = act("Lock Save", "Enables/disables the Save action", "F9", 'L', a_lock, &a);

    JMenuBar *bar = jmenubar_new();
    JMenu *m = jmenu_new("File");
    jmenuitem_set_mnemonic(m, 'F');
    jmenu_add_action(m, a.new_doc);
    jmenu_add_action(m, a.open);
    jmenu_add_action(m, a.save);
    JMenu *fm = jmenu_new("Format");
    jmenuitem_set_mnemonic(fm, 'o');
    jmenu_add_action(fm, a.bold);
    jmenu_add_separator(fm);
    jmenu_add_action(fm, a.lock);
    jmenubar_add(bar, m);
    jmenubar_add(bar, fm);
    jframe_set_jmenu_bar(f, bar);

    JToolBar *tb = jtoolbar_new();
    jtoolbar_add_action(tb, a.new_doc);
    jtoolbar_add_action(tb, a.open);
    jtoolbar_add_action(tb, a.save);
    jtoolbar_add_separator(tb);
    jtoolbar_add_action(tb, a.bold);
    jtoolbar_add_separator(tb);
    jtoolbar_add_action(tb, a.lock);
    jcontainer_add(tb, box_create_horizontal_glue());
    jframe_add_with_constraints(f, tb, BorderLayout_NORTH);

    a.area = jtextarea_new_text("The same Action lives in the menu, the toolbar and a shortcut.\n"
                                "Press F9 to disable \"Save\" and watch all three places.\n"
                                "Ctrl+T inserts the time (the window's InputMap).\n"
                                "Alt+M is a WHEN_FOCUSED binding of this area.\n"
                                "Hover over a button or press F1 to see its tooltip.\n",
                                8,
                                60);
    jframe_add_with_constraints(f, jscrollpane_new(a.area), BorderLayout_CENTER);

    { /* InputMap + ActionMap */
        Action *time_action = action_new("time", a_time, &a);
        jcomponent_input_map_put(jframe_get_content_pane(f),
                                 JComponent_WHEN_IN_FOCUSED_WINDOW,
                                 keystroke_parse("ctrl T"),
                                 "time");
        jcomponent_action_map_put(jframe_get_content_pane(f), "time", time_action);
        jcomponent_bind_key(a.area,
                            JComponent_WHEN_FOCUSED,
                            keystroke_parse("alt M"),
                            action_new("focused", a_focused, &a));
    }

    a.status = jlabel_new(" Ready");
    jframe_add_with_constraints(f, a.status, BorderLayout_SOUTH);
    jframe_set_size(f, 72, 18);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
