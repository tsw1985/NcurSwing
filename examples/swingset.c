/* SwingSet: a showcase of almost every component in a single window,
 * organized in tabs (Ctrl+PgUp / Ctrl+PgDn to switch). */
#include <stdio.h>
#include <stdlib.h>
#include <nswing.h>

static JFrame *g_frame;
static JLabel *g_status;
static void status(const char *s) {
    jlabel_set_text(g_status, s);
}

/* ---------- Buttons ---------- */
static void on_btn(ActionEvent *e, void *d) {
    char b[100];
    snprintf(b, sizeof b, "ActionEvent: \"%s\"", e->action_command);
    status(b);
}
static JComponent *buttons_tab(void) {
    JPanel *p = jpanel_new_layout(gridlayout_new_gaps(1, 3, 1, 0));
    JPanel *c1 = jpanel_new();
    jcontainer_set_layout(c1, boxlayout_new(c1, BoxLayout_Y_AXIS));
    jcomponent_set_border(c1, borderfactory_create_titled_border("JButton / JToggleButton"));
    const char *bs[] = {"OK", "Cancel", "Apply"};
    for (int i = 0; i < 3; i++) {
        JButton *b = jbutton_new(bs[i]);
        jbutton_add_action_listener(b, on_btn, NULL);
        jcontainer_add(c1, b);
    }
    JButton *dis = jbutton_new("Disabled");
    jcomponent_set_enabled(dis, false);
    jcontainer_add(c1, dis);
    JToggleButton *t = jtogglebutton_new("Toggle");
    jtogglebutton_add_action_listener(t, on_btn, NULL);
    jcontainer_add(c1, t);
    JPanel *c2 = jpanel_new();
    jcontainer_set_layout(c2, boxlayout_new(c2, BoxLayout_Y_AXIS));
    jcomponent_set_border(c2, borderfactory_create_titled_border("JCheckBox"));
    const char *cs[] = {"Bold", "Italic", "Underline", "Strikethrough"};
    for (int i = 0; i < 4; i++) {
        JCheckBox *c = jcheckbox_new_selected(cs[i], i == 0);
        jcheckbox_add_action_listener(c, on_btn, NULL);
        jcontainer_add(c2, c);
    }
    JPanel *c3 = jpanel_new();
    jcontainer_set_layout(c3, boxlayout_new(c3, BoxLayout_Y_AXIS));
    jcomponent_set_border(c3, borderfactory_create_titled_border("JRadioButton"));
    ButtonGroup *g = buttongroup_new(); /* freed on exit (see main) */
    const char *rs[] = {"Small", "Medium", "Large", "Giant"};
    for (int i = 0; i < 4; i++) {
        JRadioButton *r = jradiobutton_new_selected(rs[i], i == 1);
        jradiobutton_add_action_listener(r, on_btn, NULL);
        buttongroup_add(g, r);
        jcontainer_add(c3, r);
    }
    jcomponent_set_user_data(p, g);
    jcontainer_add(p, c1);
    jcontainer_add(p, c2);
    jcontainer_add(p, c3);
    return p;
}

/* ---------- Text ---------- */
static JComponent *text_tab(void) {
    JPanel *p = jpanel_new_layout(borderlayout_new());
    JPanel *f = jpanel_new_layout(gridbaglayout_new());
    jcomponent_set_border(f, borderfactory_create_titled_border("Fields"));
    const char *labels[] = {"JTextField:",
                            "JPasswordField:",
                            "Integer (0..99):",
                            "Phone:",
                            "JSpinner:",
                            "Editable JComboBox:"};
    const char *langs[] = {"C", "Java", "Rust", "Go"};
    JComponent *cs[6];
    cs[0] = (JComponent *)jtextfield_new_text("Hello", 20);
    cs[1] = (JComponent *)jpasswordfield_new(20);
    JFormattedTextField *n = jformattedtextfield_new_number(FormattedTextField_INTEGER, 6);
    jformattedtextfield_set_range(n, 0, 99);
    cs[2] = (JComponent *)n;
    cs[3] = (JComponent *)jformattedtextfield_new_mask("(###) ###-####");
    cs[4] = (JComponent *)jspinner_new(spinnernumbermodel_new(5, 0, 10, 1));
    JComboBox *cb = jcombobox_new_items(langs, 4);
    jcombobox_set_editable(cb, true);
    cs[5] = (JComponent *)cb;
    for (int i = 0; i < 6; i++) {
        GridBagConstraints c = gridbagconstraints_default();
        c.anchor = GridBagConstraints_EAST;
        c.insets.right = 1;
        jcontainer_add_with_constraints(f, jlabel_new(labels[i]), &c);
        c = gridbagconstraints_default();
        c.anchor = GridBagConstraints_WEST;
        c.gridwidth = GridBagConstraints_REMAINDER;
        c.weightx = 1;
        jcontainer_add_with_constraints(f, cs[i], &c);
    }
    jcontainer_add_with_constraints(p, f, BorderLayout_WEST);
    JTextArea *ta = jtextarea_new_text(
        "A JTextArea with word wrapping. Select with Shift+arrows or the mouse, "
        "copy with Ctrl+C, paste with Ctrl+V, undo with Ctrl+Z. Double click selects a word "
        "and triple click selects all the text.",
        6,
        30);
    jtextarea_set_line_wrap(ta, true);
    jtextarea_set_wrap_style_word(ta, true);
    JScrollPane *sp = jscrollpane_new(ta);
    jcomponent_set_border(sp, borderfactory_create_titled_border("JTextArea"));
    jcontainer_add_with_constraints(p, sp, BorderLayout_CENTER);
    return p;
}

/* ---------- Lists and table ---------- */
static JComponent *data_tab(void) {
    const char *planets[] =
        {"Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune"};
    JList *l = jlist_new_items(planets, 8);
    jlist_set_selection_mode(l, ListSelectionModel_MULTIPLE_INTERVAL_SELECTION);
    JScrollPane *sl = jscrollpane_new(l);
    jcomponent_set_border(sl, borderfactory_create_titled_border("JList"));
    const char *cols[] = {"Planet", "Diameter (km)", "Moons", "Gaseous"};
    const char *rows[] = {"Mercury", "4879",   "0",  "false", "Venus",   "12104",  "0",   "false",
                          "Earth",   "12742",  "1",  "false", "Mars",    "6779",   "2",   "false",
                          "Jupiter", "139820", "95", "true",  "Saturn",  "116460", "146", "true",
                          "Uranus",  "50724",  "28", "true",  "Neptune", "49244",  "16",  "true"};
    JTable *t = jtable_new_data(cols, 4, rows, 8);
    TableModel *m = jtable_get_model(t);
    defaulttablemodel_set_column_class(m, 1, ColumnClass_NUMBER);
    defaulttablemodel_set_column_class(m, 2, ColumnClass_NUMBER);
    defaulttablemodel_set_column_class(m, 3, ColumnClass_BOOLEAN);
    jtable_set_auto_create_row_sorter(t, true);
    JScrollPane *st = jscrollpane_new(t);
    jcomponent_set_border(st,
                          borderfactory_create_titled_border("JTable (click a header to sort)"));
    JSplitPane *sp = jsplitpane_new(JSplitPane_HORIZONTAL_SPLIT, sl, st);
    jsplitpane_set_divider_location(sp, 18);
    return (JComponent *)sp;
}

/* ---------- Tree ---------- */
static JComponent *tree_tab(void) {
    DefaultMutableTreeNode *r = defaultmutabletreenode_new("Music");
    const char *genres[] = {"Rock", "Jazz", "Classical"};
    const char *art[][3] = {{"Queen", "Led Zeppelin", "Pink Floyd"},
                            {"Miles Davis", "Coltrane", "Bill Evans"},
                            {"Bach", "Mozart", "Beethoven"}};
    for (int i = 0; i < 3; i++) {
        DefaultMutableTreeNode *g = defaultmutabletreenode_new(genres[i]);
        defaultmutabletreenode_add(r, g);
        for (int k = 0; k < 3; k++) {
            defaultmutabletreenode_add(g, defaultmutabletreenode_new(art[i][k]));
        }
    }
    JTree *t = jtree_new_root(r);
    jtree_expand_all(t);
    JScrollPane *sp = jscrollpane_new(t);
    jcomponent_set_border(sp, borderfactory_create_titled_border("JTree"));
    return (JComponent *)sp;
}

/* ---------- Ranges ---------- */
static JProgressBar *g_pb;
static void on_slider(ChangeEvent *e, void *d) {
    jprogressbar_set_value(g_pb, jslider_get_value(d));
}
static JComponent *ranges_tab(void) {
    JPanel *p = jpanel_new();
    jcontainer_set_layout(p, boxlayout_new(p, BoxLayout_Y_AXIS));
    JSlider *s = jslider_new(0, 100, 60);
    jslider_set_major_tick_spacing(s, 20);
    jslider_set_minor_tick_spacing(s, 5);
    jslider_set_paint_ticks(s, true);
    jslider_set_paint_labels(s, true);
    JPanel *ps = jpanel_new_layout(borderlayout_new());
    jcomponent_set_border(ps, borderfactory_create_titled_border("JSlider"));
    jcontainer_add_with_constraints(ps, s, BorderLayout_CENTER);
    g_pb = jprogressbar_new(0, 100);
    jprogressbar_set_string_painted(g_pb, true);
    jprogressbar_set_value(g_pb, 60);
    jslider_add_change_listener(s, on_slider, s);
    JPanel *pp = jpanel_new_layout(borderlayout_new());
    jcomponent_set_border(pp,
                          borderfactory_create_titled_border("JProgressBar (follows the slider)"));
    jcontainer_add_with_constraints(pp, g_pb, BorderLayout_CENTER);
    JProgressBar *ind = jprogressbar_new(0, 100);
    jprogressbar_set_indeterminate(ind, true);
    JPanel *pi = jpanel_new_layout(borderlayout_new());
    jcomponent_set_border(pi, borderfactory_create_titled_border("Indeterminate"));
    jcontainer_add_with_constraints(pi, ind, BorderLayout_CENTER);
    jcontainer_add(p, ps);
    jcontainer_add(p, pp);
    jcontainer_add(p, pi);
    jcontainer_add(p, box_create_vertical_glue());
    return p;
}

/* ---------- Dialogs ---------- */
static void dlg(ActionEvent *e, void *d) {
    switch (e->action_command[0]) {
        case 'M':
            joptionpane_show_message_dialog(g_frame,
                                            "An information JOptionPane.",
                                            "Message",
                                            JOptionPane_INFORMATION_MESSAGE);
            break;
        case 'C': {
            int r = joptionpane_show_confirm_dialog(g_frame,
                                                    "Are you sure?",
                                                    "Confirm",
                                                    JOptionPane_YES_NO_OPTION);
            if (r == 0) {
                status("Answer: yes");
            } else {
                status("Answer: no");
            }
            break;
        }
        case 'I': {
            char *s = joptionpane_show_input_dialog(g_frame, "Type something:", "Input", "");
            if (s) {
                status(s);
                free(s);
            }
            break;
        }
        case 'F': {
            JFileChooser *fc = jfilechooser_new(NULL);
            if (jfilechooser_show_open_dialog(fc, g_frame) == JFileChooser_APPROVE_OPTION) {
                status(jfilechooser_get_selected_file(fc));
            }
            jfilechooser_free(fc);
            break;
        }
        case 'P': {
            Color c = jcolorchooser_show_dialog(g_frame, "Color", Color_GREEN);
            if (c != Color_INHERIT) {
                jcomponent_set_foreground(g_status, c);
            }
            break;
        }
    }
}
static JComponent *dialogs_tab(void) {
    JPanel *p = jpanel_new_layout(flowlayout_new_full(FlowLayout_CENTER, 2, 1));
    const char *t[] = {"Message",
                       "Confirm",
                       "Input",
                       "File (JFileChooser)",
                       "Pick a color (JColorChooser)"};
    for (int i = 0; i < 5; i++) {
        JButton *b = jbutton_new(t[i]);
        jbutton_add_action_listener(b, dlg, NULL);
        jcontainer_add(p, b);
    }
    return p;
}

/* ---------- Desktop ---------- */
static JComponent *desktop_tab(void) {
    JDesktopPane *d = jdesktoppane_new();
    for (int i = 0; i < 3; i++) {
        char t[32];
        snprintf(t, sizeof t, "Window %d", i + 1);
        JInternalFrame *f = jinternalframe_new(t, true, true, true);
        jinternalframe_add(f, jlabel_new_align("Drag me by the title", SwingConstants_CENTER));
        jcomponent_set_bounds(f, 2 + i * 8, 1 + i * 3, 30, 6);
        jcontainer_add(d, f);
    }
    return d;
}

static void on_laf(ActionEvent *e, void *d) {
    uimanager_set_look_and_feel(e->action_command);
}
static void on_quit(ActionEvent *e, void *d) {
    nswing_exit(0);
}

int main(void) {
    g_frame = jframe_new("NcurSwing SwingSet");
    jframe_set_default_close_operation(g_frame, JFrame_EXIT_ON_CLOSE);

    JMenuBar *bar = jmenubar_new();
    JMenu *m = jmenu_new("File");
    jmenuitem_set_mnemonic(m, 'F');
    JMenuItem *quit = jmenuitem_new_mnemonic("Exit", 'x');
    jmenuitem_set_accelerator(quit, keystroke_parse("ctrl Q"));
    jmenuitem_add_action_listener(quit, on_quit, NULL);
    jmenu_add(m, quit);
    JMenu *laf = jmenu_new("Look & Feel");
    jmenuitem_set_mnemonic(laf, 'L');
    ButtonGroup *lg = buttongroup_new();
    const char *lafs[] = {"Metal", "Dark", "Plain"};
    for (int i = 0; i < 3; i++) {
        JRadioButtonMenuItem *r = jradiobuttonmenuitem_new(lafs[i], i == 0);
        jradiobuttonmenuitem_set_mnemonic(r, lafs[i][0]);
        jradiobuttonmenuitem_set_action_command(r, lafs[i]);
        jradiobuttonmenuitem_add_action_listener(r, on_laf, NULL);
        buttongroup_add(lg, r);
        jmenu_add(laf, r);
    }
    jmenubar_add(bar, m);
    jmenubar_add(bar, laf);
    jframe_set_jmenu_bar(g_frame, bar);

    JTabbedPane *tabs = jtabbedpane_new();
    JComponent *buttons = buttons_tab();
    jtabbedpane_add_tab(tabs, "Buttons", buttons);
    jtabbedpane_add_tab(tabs, "Text", text_tab());
    jtabbedpane_add_tab(tabs, "Data", data_tab());
    jtabbedpane_add_tab(tabs, "Tree", tree_tab());
    jtabbedpane_add_tab(tabs, "Ranges", ranges_tab());
    jtabbedpane_add_tab(tabs, "Dialogs", dialogs_tab());
    jtabbedpane_add_tab(tabs, "Desktop", desktop_tab());
    const wchar_t mn[] = L"BTDeRik";
    for (int i = 0; i < 7; i++) {
        jtabbedpane_set_mnemonic_at(tabs, i, mn[i]);
    }
    jframe_add_with_constraints(g_frame, tabs, BorderLayout_CENTER);

    g_status = jlabel_new(" Alt+PgUp/PgDn switches tabs · Alt+underlined letter · F10 menu");
    jframe_add_with_constraints(g_frame, g_status, BorderLayout_SOUTH);

    jframe_set_size(g_frame, 80, 24);
    jframe_set_extended_state(g_frame, JFrame_MAXIMIZED_BOTH);
    jframe_set_visible(g_frame, true);
    ButtonGroup *bg = jcomponent_get_user_data(buttons);
    int r = nswing_main_loop();
    buttongroup_free(bg);
    buttongroup_free(lg);
    return r;
}
