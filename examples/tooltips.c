/* Tooltips, MouseListener, MouseMotionListener, KeyListener and Look & Feel.
 * Keep the mouse still over a component (or press F1) to see its tooltip.
 * The canvas on the right draws with the mouse (drag) using Graphics. */
#include <stdio.h>
#include <string.h>
#include <nswing.h>

#define CW 40
#define CH 12
typedef struct {
    JComponent *canvas;
    char pix[CH][CW];
    JLabel *pos;
    JLabel *key;
} App;

static void paint(JComponent *c, Graphics *g, void *d) {
    App *a = d;
    for (int y = 0; y < CH; y++) {
        for (int x = 0; x < CW; x++) {
            if (a->pix[y][x]) {
                graphics_set_color(g, a->pix[y][x]);
                graphics_draw_char(g, L'█', x, y);
            }
        }
    }
}
static void plot(App *a, MouseEvent *e) {
    if (e->x >= 0 && e->y >= 0 && e->x < CW && e->y < CH) {
        if (e->button == 3) {
            a->pix[e->y][e->x] = 0;
        } else {
            a->pix[e->y][e->x] = (char)(1 + (e->x / 5) % 14);
        }
    }
    jcomponent_repaint(a->canvas);
}
static void m_pressed(MouseEvent *e, void *d) {
    plot(d, e);
}
static void m_dragged(MouseEvent *e, void *d) {
    plot(d, e);
}
static void m_moved(MouseEvent *e, void *d) {
    App *a = d;
    char buf[64];
    snprintf(buf, sizeof buf, "Mouse at (%d, %d)", e->x, e->y);
    jlabel_set_text(a->pos, buf);
}
static void m_exited(MouseEvent *e, void *d) {
    jlabel_set_text(((App *)d)->pos, "Mouse outside the canvas");
}
static void k_pressed(KeyEvent *e, void *d) {
    App *a = d;
    char buf[96];
    wint_t shown_char = L'-'; /* keys without a character (arrows, F1...) */
    if (e->key_char != KeyEvent_CHAR_UNDEFINED) {
        shown_char = (wint_t)e->key_char;
    }
    snprintf(buf,
             sizeof buf,
             "KeyListener: code %d, char %lc, modifiers %d",
             e->key_code,
             shown_char,
             e->modifiers);
    jlabel_set_text(a->key, buf);
}
static void on_clear(ActionEvent *e, void *d) {
    App *a = d;
    memset(a->pix, 0, sizeof a->pix);
    jcomponent_repaint(a->canvas);
}
static void on_laf(ActionEvent *e, void *d) {
    uimanager_set_look_and_feel(e->action_command);
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("Tooltips, mouse, keyboard and Look & Feel");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
    tooltipmanager_set_initial_delay(500);

    JPanel *left = jpanel_new();
    jcontainer_set_layout(left, boxlayout_new(left, BoxLayout_Y_AXIS));
    jcomponent_set_border(left, borderfactory_create_titled_border("Hover / F1"));
    JButton *b1 = jbutton_new("Save");
    jcomponent_set_tool_tip_text(b1, "Saves the current document to disk");
    JTextField *tf = jtextfield_new(16);
    jcomponent_set_tool_tip_text(tf, "Type here: the KeyListener shows every key");
    {
        KeyListener kl = {
            .key_pressed = k_pressed,
            .user_data = &a,
        };
        jcomponent_add_key_listener(tf, &kl);
    }
    JCheckBox *cb = jcheckbox_new("Option with help");
    jcomponent_set_tool_tip_text(
        cb,
        "A long tooltip that explains in detail what this check box is for");
    JButton *clear = jbutton_new("Clear canvas");
    jcomponent_set_tool_tip_text(clear, "Wipes the drawing");
    jbutton_add_action_listener(clear, on_clear, &a);
    jcontainer_add(left, b1);
    jcontainer_add(left, tf);
    jcontainer_add(left, cb);
    jcontainer_add(left, clear);
    jcontainer_add(left, box_create_vertical_strut(1));
    jcontainer_add(left, jlabel_new("Look & Feel:"));
    ButtonGroup *g = buttongroup_new();
    const char *lafs[] = {"Metal", "Dark", "Plain"};
    for (int i = 0; i < 3; i++) {
        JRadioButton *r = jradiobutton_new_selected(lafs[i], i == 0);
        jradiobutton_set_action_command(r, lafs[i]);
        jradiobutton_add_action_listener(r, on_laf, NULL);
        jcomponent_set_tool_tip_text(r, "Changes the theme of the whole application");
        buttongroup_add(g, r);
        jcontainer_add(left, r);
    }
    jcontainer_add(left, box_create_vertical_glue());
    jframe_add_with_constraints(f, left, BorderLayout_WEST);

    a.canvas = jpanel_new();
    jcomponent_set_preferred_size(a.canvas, CW, CH);
    jcomponent_set_paint_callback(a.canvas, paint, &a);
    jcomponent_set_tool_tip_text(a.canvas,
                                 "Drag with the left button to paint; right button to erase");
    MouseListener ml = {
        .mouse_pressed = m_pressed,
        .mouse_exited = m_exited,
        .user_data = &a,
    };
    jcomponent_add_mouse_listener(a.canvas, &ml);
    MouseMotionListener mm = {
        .mouse_dragged = m_dragged,
        .mouse_moved = m_moved,
        .user_data = &a,
    };
    jcomponent_add_mouse_motion_listener(a.canvas, &mm);
    JPanel *right = jpanel_new_layout(borderlayout_new());
    jcomponent_set_border(
        right,
        borderfactory_create_titled_border("Canvas (Graphics + MouseMotionListener)"));
    jcontainer_add_with_constraints(right, a.canvas, BorderLayout_CENTER);
    jframe_add_with_constraints(f, right, BorderLayout_CENTER);

    JPanel *south = jpanel_new_layout(gridlayout_new(2, 1));
    a.pos = jlabel_new("Mouse outside the canvas");
    a.key = jlabel_new("KeyListener: (type in the text field)");
    jcontainer_add(south, a.pos);
    jcontainer_add(south, a.key);
    jframe_add_with_constraints(f, south, BorderLayout_SOUTH);

    jframe_pack(f);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    int r = nswing_main_loop();
    buttongroup_free(g);
    return r;
}
