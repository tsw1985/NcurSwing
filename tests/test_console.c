/* The Linux text console (TERM=linux): its fonts only have the CP437 symbols. With
 * NSWING_GLYPHS=console (automatic on TERM=linux) every character the library draws must be
 * one of them. A window with every kind of component is painted and the whole screen is
 * checked, so a new symbol without a console replacement makes this test fail. */
#include "check.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* the characters of a VGA / Linux console font (CP437, upper half and symbols) */
static const wchar_t *CONSOLE_SET =
    L"ÇüéâäàåçêëèïîìÄÅÉæÆôöòûùÿÖÜ¢£¥₧ƒáíóúñÑªº¿⌐¬½¼¡«»░▒▓│┤╡╢╖╕╣║╗╝╜╛┐└┴┬├─┼╞╟╚╔╩╦╠═╬╧╨"
    L"╤╥╙╘╒╓╫╪┘┌█▄▌▐▀αßΓπΣσµτΦΘΩδ∞φε∩≡±≥≤⌠⌡÷≈°∙·√ⁿ²■ ☺☻♥♦♣♠•◘○◙♂♀►◄↕‼¶§▬↨↑↓→←∟↔▲▼⌂";

/* how many characters of the screen are not in the console set (and prints them) */
static int foreign_characters(bool print) {
    int count = 0;
    for (int y = 0; y < 30; y++) {
        const char *line = nswtest_screen_line(y);
        mbstate_t state;
        memset(&state, 0, sizeof state);
        const char *p = line;
        wchar_t wide[512];
        size_t n = mbsrtowcs(wide, &p, 511, &state);
        if (n == (size_t)-1) {
            count++;
            continue;
        }
        for (size_t i = 0; i < n; i++) {
            bool ascii = wide[i] >= 32 && wide[i] < 127;
            if (!ascii && wcschr(CONSOLE_SET, wide[i]) == NULL && print) {
                fprintf(stderr,
                        "  not in a console font: U+%04X on line %d\n",
                        (unsigned)wide[i],
                        y);
            }
            if (!ascii && wcschr(CONSOLE_SET, wide[i]) == NULL) {
                count++;
            }
        }
    }
    return count;
}

static const char *COLUMNS[] = {"Product", "Shop", "Units"};
static const char *ROWS[] = {"Hammer", "North", "5", "Saw", "South", "2", "Nails", "North", "40"};

/* a window with menus, borders of every style, a sorted table, a tree, check boxes, radio
 * buttons, a combo box, a slider, a spinner, a progress bar, tabs, a split pane and an
 * internal frame */
static JFrame *build_everything(void) {
    JFrame *frame = jframe_new("Console");
    JMenuBar *bar = jmenubar_new();
    JMenu *file = jmenu_new("File");
    jmenu_add(file, jcheckboxmenuitem_new("Checked", true));
    jmenu_add(file, jradiobuttonmenuitem_new("Radio", true));
    JMenu *sub = jmenu_new("More");
    jmenu_add(sub, jmenuitem_new("Inside"));
    jmenu_add(file, sub);
    jmenubar_add(bar, file);
    jframe_set_jmenu_bar(frame, bar);

    JPanel *left = jpanel_new_layout(gridlayout_new(0, 1));
    int styles[] = {BorderStyle_SINGLE, BorderStyle_DOUBLE, BorderStyle_ROUNDED, BorderStyle_HEAVY};
    for (int i = 0; i < 4; i++) {
        JLabel *label = jlabel_new("box");
        jcomponent_set_border(label, borderfactory_create_styled_border(Color_INHERIT, styles[i]));
        jcontainer_add(left, label);
    }
    jcontainer_add(left, jcheckbox_new_selected("Check", true));
    jcontainer_add(left, jradiobutton_new_selected("Radio", true));
    const char *items[] = {"One", "Two"};
    jcontainer_add(left, jcombobox_new_items(items, 2));
    JSlider *slider = jslider_new(0, 10, 4);
    jslider_set_paint_ticks(slider, true);
    jslider_set_major_tick_spacing(slider, 5);
    jslider_set_minor_tick_spacing(slider, 1);
    jcontainer_add(left, slider);
    jcontainer_add(left, jspinner_new(NULL));
    JProgressBar *progress = jprogressbar_new(0, 1000);
    jprogressbar_set_value(progress, 437); /* partial blocks */
    jcontainer_add(left, progress);

    DefaultTableModel *model = defaulttablemodel_new(COLUMNS, 3, 0);
    for (int r = 0; r < 3; r++) {
        defaulttablemodel_add_row(model, ROWS + r * 3);
    }
    JTable *table = jtable_new(model);
    SortKey keys[] = {
        {.column = 1, .order = 1},
        {.column = 2, .order = -1},
    };
    jtable_set_sort_keys(table, keys, 2); /* full and hollow arrows */
    DefaultMutableTreeNode *root = defaultmutabletreenode_new("Shop");
    DefaultMutableTreeNode *tools = defaultmutabletreenode_new("Tools");
    defaultmutabletreenode_add(root, tools);
    defaultmutabletreenode_add(tools, defaultmutabletreenode_new("Hammer"));
    defaultmutabletreenode_add(root, defaultmutabletreenode_new("Paint"));
    JTree *tree = jtree_new_root(root);
    jtree_expand_all(tree);

    JDesktopPane *desktop = jdesktoppane_new();
    JInternalFrame *inner = jinternalframe_new("Inner", true, true, true);
    jinternalframe_add(inner, jlabel_new("text"));
    jinternalframe_pack(inner);
    jcontainer_add(desktop, inner);

    JTabbedPane *tabs = jtabbedpane_new();
    jtabbedpane_add_tab(tabs, "Table", jscrollpane_new(table));
    jtabbedpane_add_tab(tabs, "Tree", tree);
    JSplitPane *split = jsplitpane_new(JSplitPane_VERTICAL_SPLIT, tabs, desktop);
    jsplitpane_set_divider_location(split, 10);
    JPanel *content = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(content, left, BorderLayout_WEST);
    jcontainer_add_with_constraints(content, split, BorderLayout_CENTER);
    JPanel *bottom = jpanel_new();
    jcomponent_set_border(bottom, borderfactory_create_titled_border("Totals"));
    jcontainer_add(bottom, jlabel_new("x"));
    jcontainer_add_with_constraints(content, bottom, BorderLayout_SOUTH);
    jframe_add_with_constraints(frame, content, BorderLayout_CENTER);
    jframe_set_size(frame, 80, 30);
    jframe_set_location(frame, 0, 0);
    jframe_set_visible(frame, true);
    nswtest_flush();
    return frame;
}

static void test_full_symbols_without_console_mode(void) {
    /* the normal terminal: Unicode symbols are used (this checks that the test can fail) */
    build_everything();
    CHECK(foreign_characters(false) > 0);
}

static void test_console_symbols(void) {
    build_everything();
    CHECK_INT(foreign_characters(true), 0);
    nswtest_press("F10"); /* the menus too */
    nswtest_press("DOWN");
    nswtest_press("DOWN");
    nswtest_press("RIGHT"); /* the submenu arrow */
    CHECK_INT(foreign_characters(true), 0);
    nswtest_press("ESCAPE");
    nswtest_press("ESCAPE");
    nswtest_press("ESCAPE");
}

/* ---------------- only the keys of the Linux console ----------------
 * No mouse, and no Ctrl/Shift on arrows or F-keys: plain keys, F1-F12, Tab, Shift+Tab
 * (ESC TAB), arrows, Home/End/PgUp/PgDn, Enter, Escape, Ctrl+letter and Alt+letter. */
static int g_menu_choices;

static void on_menu_choice(ActionEvent *e, void *data) {
    (void)e;
    (void)data;
    g_menu_choices++;
}

static void choose_next_day(JFrame *dialog, void *data) {
    (void)dialog;
    (void)data;
    nswtest_press("RIGHT");
    nswtest_press("ENTER");
}

static void test_keyboard_only_sale_screen(void) {
    nswtest_set_modal_handler(choose_next_day, NULL);
    JFrame *frame = jframe_new("Shop");
    JMenuBar *bar = jmenubar_new();
    JMenu *sales = jmenu_new("Sales");
    abstractbutton_set_mnemonic(sales, 'S');
    JMenuItem *new_sale = jmenuitem_new("New sale");
    jmenuitem_add_action_listener(new_sale, on_menu_choice, NULL);
    jmenu_add(sales, new_sale);
    jmenubar_add(bar, sales);
    jframe_set_jmenu_bar(frame, bar);

    JTextField *customer = jtextfield_new(20);
    JDateChooser *delivery = jdatechooser_new(calendar_make_date(2026, 3, 2));
    DefaultTableModel *model = defaulttablemodel_new(COLUMNS, 3, 0);
    for (int r = 0; r < 3; r++) {
        defaulttablemodel_add_row(model, ROWS + r * 3);
    }
    JTable *lines = jtable_new(model);
    jtable_set_auto_create_row_sorter(lines, true);
    JPopupMenu *line_menu = jpopupmenu_new();
    JMenuItem *remove_line = jmenuitem_new("Remove line");
    jmenuitem_add_action_listener(remove_line, on_menu_choice, NULL);
    jpopupmenu_add(line_menu, remove_line);
    jcomponent_set_component_popup_menu(lines, line_menu);
    JTabbedPane *tabs = jtabbedpane_new();
    jtabbedpane_add_tab(tabs, "Lines", jscrollpane_new(lines));
    jtabbedpane_add_tab(tabs, "Notes", jlabel_new("notes page"));

    JPanel *top = jpanel_new();
    jcontainer_add(top, customer);
    jcontainer_add(top, delivery);
    jframe_add_with_constraints(frame, top, BorderLayout_NORTH);
    jframe_add_with_constraints(frame, tabs, BorderLayout_CENTER);
    jframe_set_size(frame, 70, 20);
    jframe_set_location(frame, 0, 0);
    jframe_set_visible(frame, true);
    jcomponent_request_focus(customer);
    nswtest_flush();

    nswtest_type("Ferretería Pérez");
    nswtest_press("TAB"); /* to the date field */
    nswtest_press("F4");  /* the calendar: Right + Enter in the handler */
    CHECK(jdatechooser_get_date(delivery) == calendar_make_date(2026, 3, 3));
    nswtest_press("shift TAB"); /* back: the console sends ESC TAB for it */
    CHECK(nswtest_focus_owner() == (JComponent *)customer);

    jcomponent_request_focus(lines);
    jtable_change_selection(lines, 0, 0, false, false);
    nswtest_press("RIGHT"); /* the "Shop" column */
    nswtest_press("F3");    /* sorted by it */
    SortKey keys[2];
    CHECK_INT(jtable_get_sort_keys(lines, keys, 2), 1);
    CHECK_INT(keys[0].column, 1);

    g_menu_choices = 0;
    nswtest_press("alt ENTER"); /* the context menu of the table */
    CHECK_SCREEN("Remove line");
    nswtest_press("ENTER");
    CHECK_INT(g_menu_choices, 1);

    nswtest_press("alt PAGE_DOWN"); /* the next tab */
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 1);
    nswtest_press("alt PAGE_UP");
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 0);

    nswtest_press("F10"); /* the menu bar */
    nswtest_press("ENTER");
    CHECK_INT(g_menu_choices, 2);
    nswtest_press("alt S"); /* the mnemonic of "Sales" */
    CHECK_SCREEN("New sale");
    nswtest_press("ESCAPE");
    jcomponent_destroy(line_menu);
}

/* ASCII mode: a locale that is not UTF-8 (LANG=C on a minimal server). NSWING_GLYPHS=ascii
 * forces it. Every character of the screen must be plain ASCII. */
static int non_ascii_characters(void) {
    int count = 0;
    for (int y = 0; y < 30; y++) {
        const char *line = nswtest_screen_line(y);
        for (const char *p = line; *p != '\0'; p++) {
            if ((unsigned char)*p >= 128) {
                count++;
            }
        }
        if (count > 0 && count < 5) {
            fprintf(stderr, "  not ASCII on line %d: %s\n", y, line);
        }
    }
    return count;
}

static void test_ascii_symbols(void) {
    JFrame *frame = build_everything();
    JLabel *shop = jlabel_new("Ferretería Pérez: ñ, ¿€?");
    jframe_add_with_constraints(frame, shop, BorderLayout_NORTH);
    nswtest_flush();
    CHECK_INT(non_ascii_characters(), 0);
    CHECK_SCREEN("Ferreteria Perez: n, ?E?"); /* readable, without the accents */
    nswtest_press("F10");
    nswtest_press("DOWN");
    nswtest_press("DOWN");
    nswtest_press("RIGHT");
    CHECK_INT(non_ascii_characters(), 0);
}

int main(void) {
    setenv("NSWING_GLYPHS", "full", 1);
    RUN(test_full_symbols_without_console_mode);
    setenv("NSWING_GLYPHS", "console", 1); /* what TERM=linux turns on */
    RUN(test_console_symbols);
    RUN(test_keyboard_only_sale_screen);
    setenv("NSWING_GLYPHS", "ascii", 1); /* what a locale without UTF-8 turns on */
    RUN(test_ascii_symbols);
    return TEST_REPORT();
}
