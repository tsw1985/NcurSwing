/* Menus: JMenuBar, JMenu, submenus, JMenuItem with accelerators and mnemonics,
 * JCheckBoxMenuItem, JRadioButtonMenuItem + ButtonGroup, disabled items
 * and JPopupMenu (right click, Shift+F10 or the Menu key). */
#include <stdio.h>
#include <nswing.h>

typedef struct {
    JLabel *output;
    JCheckBoxMenuItem *bold;
    JCheckBoxMenuItem *statusbar;
    JLabel *status;
} App;

static void log_action(ActionEvent *e, void *d) {
    App *a = d;
    char buf[200];
    snprintf(buf, sizeof buf, "Last action: \"%s\"", e->action_command);
    jlabel_set_text(a->output, buf);
}
static void on_bold(ItemEvent *e, void *d) {
    App *a = d;
    if (e->state_change == ItemEvent_SELECTED) {
        jcomponent_set_font_style(a->output, Font_BOLD);
    } else {
        jcomponent_set_font_style(a->output, Font_PLAIN);
    }
}
static void on_statusbar(ItemEvent *e, void *d) {
    App *a = d;
    jcomponent_set_visible(a->status, e->state_change == ItemEvent_SELECTED);
    jcomponent_revalidate(a->status);
}
static void on_color(ActionEvent *e, void *d) {
    App *a = d;
    Color c = Color_INHERIT;
    switch (e->action_command[0]) {
        case 'R':
            c = Color_BRIGHT_RED;
            break;
        case 'G':
            c = Color_BRIGHT_GREEN;
            break;
        case 'Y':
            c = Color_BRIGHT_YELLOW;
            break;
    }
    jcomponent_set_foreground(a->output, c);
}
static void on_quit(ActionEvent *e, void *d) {
    nswing_exit(0);
}

static JMenuItem *mi(JMenu *m, const char *t, wchar_t mn, const char *acc, App *a) {
    JMenuItem *i = jmenuitem_new_mnemonic(t, mn);
    if (acc) {
        jmenuitem_set_accelerator(i, keystroke_parse(acc));
    }
    jmenuitem_add_action_listener(i, log_action, a);
    jmenu_add(m, i);
    return i;
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("Menus");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    JMenuBar *bar = jmenubar_new();
    JMenu *file = jmenu_new("File");
    jmenuitem_set_mnemonic(file, 'F');
    mi(file, "New", 'N', "ctrl N", &a);
    mi(file, "Open...", 'O', "ctrl O", &a);
    JMenu *recent = jmenu_new("Recent");
    jmenuitem_set_mnemonic(recent, 'R');
    mi(recent, "report.txt", '1', NULL, &a);
    mi(recent, "data.csv", '2', NULL, &a);
    JMenu *older = jmenu_new("Older");
    jmenuitem_set_mnemonic(older, 'l');
    mi(older, "2023/notes.md", '3', NULL, &a);
    mi(older, "2022/draft.txt", '4', NULL, &a);
    jmenu_add(recent, older);
    jmenu_add(file, recent);
    mi(file, "Save", 'S', "ctrl S", &a);
    JMenuItem *prn = mi(file, "Print...", 'P', "ctrl P", &a);
    jcomponent_set_enabled(prn, false); /* disabled */
    jmenu_add_separator(file);
    JMenuItem *quit = jmenuitem_new_mnemonic("Exit", 'x');
    jmenuitem_set_accelerator(quit, keystroke_parse("ctrl Q"));
    jmenuitem_add_action_listener(quit, on_quit, NULL);
    jmenu_add(file, quit);

    JMenu *edit = jmenu_new("Edit");
    jmenuitem_set_mnemonic(edit, 'E');
    mi(edit, "Undo", 'U', "ctrl Z", &a);
    mi(edit, "Redo", 'R', "ctrl shift Z", &a);
    jmenu_add_separator(edit);
    mi(edit, "Find", 'F', "F3", &a);
    mi(edit, "Replace", 'p', "alt F3", &a);

    JMenu *format = jmenu_new("Format");
    jmenuitem_set_mnemonic(format, 'o');
    a.bold = jcheckboxmenuitem_new("Bold", false);
    jcheckboxmenuitem_set_mnemonic(a.bold, 'B');
    jmenuitem_set_accelerator(a.bold, keystroke_parse("ctrl B"));
    jcheckboxmenuitem_add_item_listener(a.bold, on_bold, &a);
    jmenu_add(format, a.bold);
    a.statusbar = jcheckboxmenuitem_new("Status bar", true);
    jcheckboxmenuitem_set_mnemonic(a.statusbar, 'S');
    jcheckboxmenuitem_add_item_listener(a.statusbar, on_statusbar, &a);
    jmenu_add(format, a.statusbar);
    jmenu_add_separator(format);
    ButtonGroup *g = buttongroup_new();
    const char *colors[] = {"Normal", "Red", "Green", "Yellow"};
    for (int i = 0; i < 4; i++) {
        JRadioButtonMenuItem *r = jradiobuttonmenuitem_new(colors[i], i == 0);
        jradiobuttonmenuitem_set_mnemonic(r, colors[i][0]);
        jradiobuttonmenuitem_add_action_listener(r, on_color, &a);
        buttongroup_add(g, r);
        jmenu_add(format, r);
    }
    JMenu *help = jmenu_new("Help");
    jmenuitem_set_mnemonic(help, 'H');
    mi(help, "Contents", 'C', "F1", &a);
    mi(help, "About", 'A', NULL, &a);
    jmenubar_add(bar, file);
    jmenubar_add(bar, edit);
    jmenubar_add(bar, format);
    jmenubar_add(bar, help);
    jframe_set_jmenu_bar(f, bar);

    JPanel *center = jpanel_new_layout(borderlayout_new());
    jcomponent_set_border(center,
                          borderfactory_create_titled_border("Right click here (or Shift+F10)"));
    a.output =
        jlabel_new_align("F10 or Alt+letter opens the menu · Left/Right switch menus · Esc closes",
                         SwingConstants_CENTER);
    jcontainer_add_with_constraints(center, a.output, BorderLayout_CENTER);
    jframe_add_with_constraints(f, center, BorderLayout_CENTER);

    JPopupMenu *pop = jpopupmenu_new();
    const char *pops[] = {"Cut", "Copy", "Paste"};
    const wchar_t pop_mn[] = {'t', 'C', 'P'};
    for (int i = 0; i < 3; i++) {
        JMenuItem *it = jmenuitem_new(pops[i]);
        jmenuitem_set_mnemonic(it, pop_mn[i]);
        jmenuitem_add_action_listener(it, log_action, &a);
        jpopupmenu_add(pop, it);
    }
    jpopupmenu_add_separator(pop);
    JMenu *sub = jmenu_new("Sort by");
    jmenuitem_set_mnemonic(sub, 'S');
    mi(sub, "Name", 'N', NULL, &a);
    mi(sub, "Date", 'D', NULL, &a);
    mi(sub, "Size", 'S', NULL, &a);
    jpopupmenu_add(pop, sub);
    jcomponent_set_component_popup_menu(center, pop);
    jcomponent_set_component_popup_menu(a.output, pop);
    /* a focusable button so Shift+F10 has somewhere to act */
    JButton *b = jbutton_new("Button with a context menu");
    jcomponent_set_component_popup_menu(b, pop);
    JPanel *bp = jpanel_new();
    jcontainer_add(bp, b);
    jcontainer_add_with_constraints(center, bp, BorderLayout_SOUTH);

    a.status = jlabel_new(" Status bar (Format > Status bar)");
    jcomponent_set_opaque(a.status, true);
    jcomponent_set_background(a.status, uimanager_get_look_and_feel()->menu_bg);
    jcomponent_set_foreground(a.status, uimanager_get_look_and_feel()->menu_fg);
    jframe_add_with_constraints(f, a.status, BorderLayout_SOUTH);

    jframe_set_size(f, 74, 16);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    int r = nswing_main_loop();
    buttongroup_free(g);
    return r;
}
