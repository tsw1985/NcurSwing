/* JTabbedPane: tabs on top and at the bottom, per-tab mnemonics (Alt+letter),
 * Ctrl+PgUp / Ctrl+PgDn to switch from anywhere, a disabled tab, per-tab
 * tooltips, and adding and closing tabs at run time. */
#include <stdio.h>
#include <nswing.h>

typedef struct {
    JTabbedPane *tabs;
    JTabbedPane *bottom;
    JLabel *status;
    int n;
} App;

static void on_change(ChangeEvent *e, void *d) {
    App *a = d;
    char buf[160];
    int i = jtabbedpane_get_selected_index(a->tabs);
    const char *title = "-";
    if (i >= 0) {
        title = jtabbedpane_get_title_at(a->tabs, i);
    }
    snprintf(buf,
             sizeof buf,
             "Tab %d of %d: \"%s\"",
             i + 1,
             jtabbedpane_get_tab_count(a->tabs),
             title);
    jlabel_set_text(a->status, buf);
}
static void on_new(ActionEvent *e, void *d) {
    App *a = d;
    char t[32];
    char txt[64];
    a->n++;
    snprintf(t, sizeof t, "Doc %d", a->n);
    snprintf(txt, sizeof txt, "Contents of document %d", a->n);
    JTextArea *area = jtextarea_new_text(txt, 5, 30);
    jtabbedpane_add_tab_tip(a->tabs, t, jscrollpane_new(area), "Tab created at run time");
    jtabbedpane_set_selected_index(a->tabs, jtabbedpane_get_tab_count(a->tabs) - 1);
}
static void on_close(ActionEvent *e, void *d) {
    App *a = d;
    int i = jtabbedpane_get_selected_index(a->tabs);
    if (i >= 4) {
        jtabbedpane_remove_tab_at(a->tabs, i); /* the first 4 stay */
    } else {
        joptionpane_show_message_dialog(a->tabs,
                                        "Only the \"Doc N\" tabs can be closed.",
                                        "Close",
                                        JOptionPane_WARNING_MESSAGE);
    }
}

static JPanel *general_panel(void) {
    JPanel *p = jpanel_new_layout(gridlayout_new_gaps(3, 2, 1, 1));
    jcomponent_set_border(p, borderfactory_create_empty_border(1, 2, 1, 2));
    jcontainer_add(p, jlabel_new_align("Name:", SwingConstants_RIGHT));
    jcontainer_add(p, jtextfield_new_text("My project", 20));
    jcontainer_add(p, jlabel_new_align("Author:", SwingConstants_RIGHT));
    jcontainer_add(p, jtextfield_new_text("Ada", 20));
    jcontainer_add(p, jlabel_new_align("Version:", SwingConstants_RIGHT));
    jcontainer_add(p, jspinner_new(spinnernumbermodel_new(1, 1, 99, 1)));
    return p;
}
static JPanel *options_panel(void) {
    JPanel *p = jpanel_new();
    jcontainer_set_layout(p, boxlayout_new(p, BoxLayout_Y_AXIS));
    jcomponent_set_border(p, borderfactory_create_empty_border(1, 2, 0, 0));
    jcontainer_add(p, jcheckbox_new_selected("Save automatically", true));
    jcontainer_add(p, jcheckbox_new("Create backups"));
    jcontainer_add(p, jcheckbox_new_selected("Check for updates", true));
    JSlider *s = jslider_new(1, 10, 5);
    jslider_set_paint_labels(s, true);
    jslider_set_major_tick_spacing(s, 3);
    jcontainer_add(p, jlabel_new("Interval (minutes):"));
    jcontainer_add(p, s);
    return p;
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JTabbedPane");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    a.tabs = jtabbedpane_new();
    jtabbedpane_add_tab_tip(a.tabs, "General", general_panel(), "Basic data");
    jtabbedpane_add_tab_tip(a.tabs, "Options", options_panel(), "Preferences");
    const char *items[] = {"One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight"};
    jtabbedpane_add_tab(a.tabs, "List", jscrollpane_new(jlist_new_items(items, 8)));
    jtabbedpane_add_tab(a.tabs, "Disabled", jlabel_new("you should not see this"));
    jtabbedpane_set_enabled_at(a.tabs, 3, false);
    jtabbedpane_set_mnemonic_at(a.tabs, 0, 'G');
    jtabbedpane_set_mnemonic_at(a.tabs, 1, 'O');
    jtabbedpane_set_mnemonic_at(a.tabs, 2, 'L');
    jtabbedpane_add_change_listener(a.tabs, on_change, &a);

    a.bottom = jtabbedpane_new_placement(SwingConstants_BOTTOM);
    jtabbedpane_add_tab(a.bottom,
                        "Console",
                        jscrollpane_new(jtextarea_new_text("$ make\nok\n$ ", 3, 40)));
    jtabbedpane_add_tab(a.bottom, "Problems", jlabel_new(" 0 errors, 0 warnings"));
    jtabbedpane_add_tab(a.bottom, "Output", jlabel_new(" (empty)"));

    JPanel *center = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(center, a.tabs, BorderLayout_CENTER);
    jcontainer_add_with_constraints(center, a.bottom, BorderLayout_SOUTH);
    jframe_add_with_constraints(f, center, BorderLayout_CENTER);

    JPanel *south = jpanel_new_layout(borderlayout_new());
    JPanel *btns = jpanel_new();
    JButton *b = jbutton_new("New tab");
    jbutton_set_mnemonic(b, 'N');
    jbutton_add_action_listener(b, on_new, &a);
    jcontainer_add(btns, b);
    b = jbutton_new("Close tab");
    jbutton_set_mnemonic(b, 'C');
    jbutton_add_action_listener(b, on_close, &a);
    jcontainer_add(btns, b);
    jcontainer_add_with_constraints(south, btns, BorderLayout_CENTER);
    a.status = jlabel_new(" ");
    jcontainer_add_with_constraints(south, a.status, BorderLayout_SOUTH);
    jframe_add_with_constraints(f, south, BorderLayout_SOUTH);
    on_change(NULL, &a);

    jframe_set_size(f, 70, 26);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
