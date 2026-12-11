/* Layout gallery: a CardLayout with one card per layout manager.
 * Use the buttons on the left (or F1..F5) to switch cards. */
#include <stdio.h>
#include <nswing.h>

static CardLayout *cards;
static JPanel *deck;

static JButton *btn(const char *t) {
    return jbutton_new(t);
}

static JPanel *demo_border(void) {
    JPanel *p = jpanel_new_layout(borderlayout_new_gaps(1, 0));
    jcontainer_add_with_constraints(p, btn("NORTH"), BorderLayout_NORTH);
    jcontainer_add_with_constraints(p, btn("SOUTH"), BorderLayout_SOUTH);
    jcontainer_add_with_constraints(p, btn("WEST"), BorderLayout_WEST);
    jcontainer_add_with_constraints(p, btn("EAST"), BorderLayout_EAST);
    JLabel *c = jlabel_new_align("CENTER\n(takes the rest)", SwingConstants_CENTER);
    jcomponent_set_border(c, borderfactory_create_styled_border(Color_YELLOW, BorderStyle_ROUNDED));
    jcontainer_add_with_constraints(p, c, BorderLayout_CENTER);
    return p;
}

static JPanel *demo_flow(void) {
    JPanel *p = jpanel_new_layout(borderlayout_new());
    const char *n[] = {"One",
                       "Two",
                       "Three",
                       "Four",
                       "Five",
                       "Six",
                       "Seven",
                       "Eight",
                       "Nine",
                       "Ten",
                       "Eleven",
                       "Twelve"};
    const int al[] = {FlowLayout_LEFT, FlowLayout_CENTER, FlowLayout_RIGHT};
    const char *tit[] = {"FlowLayout.LEFT", "FlowLayout.CENTER", "FlowLayout.RIGHT"};
    JPanel *col = jpanel_new_layout(gridlayout_new(3, 1));
    for (int k = 0; k < 3; k++) {
        JPanel *f = jpanel_new_layout(flowlayout_new_full(al[k], 1, 0));
        jcomponent_set_border(f, borderfactory_create_titled_border(tit[k]));
        for (int i = 0; i < 12; i++) {
            jcontainer_add(f, btn(n[i]));
        }
        jcontainer_add(col, f);
    }
    jcontainer_add_with_constraints(
        p,
        jlabel_new("Components wrap to the next line when they do not fit (resize the terminal):"),
        BorderLayout_NORTH);
    jcontainer_add(p, col);
    return p;
}

static JPanel *demo_grid(void) {
    JPanel *p = jpanel_new_layout(gridlayout_new_gaps(4, 4, 1, 1));
    const char *k = "789/456*123-0.=+";
    for (int i = 0; i < 16; i++) {
        char s[2] = {k[i], 0};
        jcontainer_add(p, btn(s));
    }
    return p;
}

static JPanel *demo_box(void) {
    JPanel *p = jpanel_new_layout(gridlayout_new_gaps(1, 2, 2, 0));
    Box *v = box_create_vertical_box();
    jcomponent_set_border(v, borderfactory_create_titled_border("Vertical Box"));
    jcontainer_add(v, jlabel_new("Top"));
    jcontainer_add(v, box_create_vertical_strut(1));
    jcontainer_add(v, jcheckbox_new("Option A"));
    jcontainer_add(v, jcheckbox_new("Option B"));
    jcontainer_add(v, box_create_vertical_glue());
    jcontainer_add(v, jlabel_new("Bottom (after glue)"));
    Box *h = box_create_horizontal_box();
    jcomponent_set_border(h, borderfactory_create_titled_border("Horizontal Box"));
    jcontainer_add(h, btn("Left"));
    jcontainer_add(h, box_create_horizontal_glue());
    jcontainer_add(h, btn("Right"));
    JPanel *wrap = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(wrap, h, BorderLayout_NORTH);
    JTextField *tf = jtextfield_new_text("A JTextField grows horizontally", 10);
    JPanel *bx = jpanel_new();
    jcontainer_set_layout(bx, boxlayout_new(bx, BoxLayout_Y_AXIS));
    jcomponent_set_border(bx, borderfactory_create_titled_border("BoxLayout(Y_AXIS)"));
    jcontainer_add(bx, tf);
    jcontainer_add(bx, jseparator_new());
    jcontainer_add(bx, jlabel_new("JSeparator above"));
    jcontainer_add_with_constraints(wrap, bx, BorderLayout_CENTER);
    jcontainer_add(p, v);
    jcontainer_add(p, wrap);
    return p;
}

static void on_null_click(ActionEvent *e, void *data) {
    JButton *b = e->source;
    int x = jcomponent_get_x(b) + 7;
    int y = jcomponent_get_y(b) + 1;
    JComponent *parent = jcomponent_get_parent(b);
    if (x + jcomponent_get_width(b) > jcomponent_get_width(parent)) {
        x = 1;
    }
    if (y + 1 > jcomponent_get_height(parent)) {
        y = 1;
    }
    jcomponent_set_location(b, x, y);
}

static JPanel *demo_null(void) {
    JPanel *p = jpanel_new_layout(NULL); /* absolute positioning */
    JLabel *l = jlabel_new("Null layout: setBounds() by hand");
    jcomponent_set_bounds(l, 1, 0, 40, 1);
    jcontainer_add(p, l);
    JButton *b = jbutton_new("Move me!");
    jcomponent_set_bounds(b, 1, 2, 13, 1);
    jbutton_add_action_listener(b, on_null_click, NULL);
    jcontainer_add(p, b);
    return p;
}

static void show_card(ActionEvent *e, void *data) {
    cardlayout_show(cards, deck, e->action_command);
}
static void on_next(ActionEvent *e, void *data) {
    cardlayout_next(cards, deck);
}

static void on_fkey(KeyEvent *e, void *data) {
    static const char *names[] = {"Border", "Flow", "Grid", "Box", "Null"};
    if (e->key_code >= VK_F1 && e->key_code <= VK_F5) {
        cardlayout_show(cards, deck, names[e->key_code - VK_F1]);
        e->consumed = true;
    }
}

int main(void) {
    JFrame *frame = jframe_new("Layout gallery");
    jframe_set_default_close_operation(frame, JFrame_EXIT_ON_CLOSE);

    cards = cardlayout_new();
    deck = jpanel_new_layout(cards);
    jcomponent_set_border(
        deck,
        borderfactory_create_compound_border(borderfactory_create_line_border(Color_INHERIT),
                                             borderfactory_create_empty_border(0, 1, 0, 1)));
    jcontainer_add_with_constraints(deck, demo_border(), "Border");
    jcontainer_add_with_constraints(deck, demo_flow(), "Flow");
    jcontainer_add_with_constraints(deck, demo_grid(), "Grid");
    jcontainer_add_with_constraints(deck, demo_box(), "Box");
    jcontainer_add_with_constraints(deck, demo_null(), "Null");

    Box *menu = box_create_vertical_box();
    const char *names[] = {"Border", "Flow", "Grid", "Box", "Null"};
    for (int i = 0; i < 5; i++) {
        JButton *b = jbutton_new(names[i]);
        jcomponent_set_maximum_size(b, NSW_INFINITE, 1); /* so all of them have the same width */
        jbutton_add_action_listener(b, show_card, NULL);
        jcontainer_add(menu, b);
        jcontainer_add(menu, box_create_vertical_strut(1));
    }
    jcontainer_add(menu, box_create_vertical_glue());
    JButton *next = jbutton_new("Next »");
    jcomponent_set_maximum_size(next, NSW_INFINITE, 1);
    jbutton_add_action_listener(next, on_next, NULL);
    jcontainer_add(menu, next);

    jframe_add_with_constraints(frame, menu, BorderLayout_WEST);
    jframe_add_with_constraints(frame, deck, BorderLayout_CENTER);
    jframe_add_with_constraints(
        frame,
        jlabel_new_align(
            "Tab/arrows: move focus · Enter/Space: press · F1-F5: cards · Ctrl+Q: exit",
            SwingConstants_CENTER),
        BorderLayout_SOUTH);
    /* Unconsumed keys bubble up the hierarchy: a KeyListener on the content pane
       works like a WHEN_ANCESTOR_OF_FOCUSED_COMPONENT key binding */
    KeyListener function_keys = {
        .key_pressed = on_fkey,
    };
    jcomponent_add_key_listener(jframe_get_content_pane(frame), &function_keys);

    jframe_set_visible(frame, true); /* no setSize: maximized */
    return nswing_main_loop();
}
