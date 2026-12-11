/* 256 colors, RGB and themes (new in 0.4.0).
 * Top: the xterm palette painted with a paint callback (16 system colors, the
 * 6x6x6 cube and 24 grays) and an RGB gradient. Bottom: choose a Look & Feel or a
 * theme file (examples/themes/NAME.theme), or change one UIManager key at run time.
 * On a terminal with 8 or 16 colors every color is shown as the nearest one. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <nswing.h>

typedef struct {
    JComboBox *theme;
    JComboBox *key;
    JTextField *value;
    JLabel *status;
} App;

/* like paintComponent in Swing, a paint callback paints the whole component: the
 * border's insets must be skipped by hand */
static void paint_palette(JComponent *c, Graphics *g, void *d) {
    Insets in = jcontainer_get_insets(c);
    int y = in.top;
    int x0 = in.left;
    graphics_draw_string(g, "System 0-15:", x0, y);
    for (int i = 0; i < 16; i++) {
        graphics_set_background(g, color_index(i));
        graphics_fill_rect(g, x0 + 14 + i * 3, y, 3, 1);
    }
    y += 1;
    graphics_set_background(g, Color_INHERIT);
    for (int r = 0; r < 6; r++) {
        graphics_set_background(g, Color_DEFAULT);
        char lab[24];
        snprintf(lab, sizeof lab, "Cube r=%d:", r);
        graphics_draw_string(g, lab, x0, y + r);
        for (int gb = 0; gb < 36; gb++) {
            graphics_set_background(g, color_index(16 + r * 36 + gb));
            graphics_fill_rect(g, x0 + 14 + gb * 2, y + r, 2, 1);
        }
    }
    y += 6;
    graphics_set_background(g, Color_DEFAULT);
    graphics_draw_string(g, "Grays:", x0, y);
    for (int i = 0; i < 24; i++) {
        graphics_set_background(g, color_index(232 + i));
        graphics_fill_rect(g, x0 + 14 + i * 3, y, 3, 1);
    }
    y += 1;
    graphics_set_background(g, Color_DEFAULT);
    graphics_draw_string(g, "RGB hue:", x0, y);
    int w = jcomponent_get_width(c) - in.left - in.right - 14;
    int width = w;
    if (width < 1) {
        width = 1; /* never divide by zero */
    }
    for (int x = 0; x < w; x++) {
        double h = 6.0 * x / width;
        int k = (int)h;
        double f = h - k;
        int up = (int)(255 * f);
        int down = 255 - up;
        int r = 0;
        int gg = 0;
        int b = 0;
        switch (k % 6) {
            case 0:
                r = 255;
                gg = up;
                break;
            case 1:
                r = down;
                gg = 255;
                break;
            case 2:
                gg = 255;
                b = up;
                break;
            case 3:
                gg = down;
                b = 255;
                break;
            case 4:
                r = up;
                b = 255;
                break;
            default:
                r = 255;
                b = down;
                break;
        }
        graphics_set_background(g, Color_RGB(r, gg, b));
        graphics_fill_rect(g, x0 + 14 + x, y, 1, 1);
    }
}

static void set_status(App *a, const char *msg) {
    char buf[200];
    snprintf(buf,
             sizeof buf,
             " %s · terminal colors: %d · Look & Feel: %s",
             msg,
             color_get_terminal_colors(),
             uimanager_get_look_and_feel()->name);
    jlabel_set_text(a->status, buf);
}

static void on_theme(ActionEvent *e, void *d) {
    App *a = d;
    const char *t = jcombobox_get_selected_item(a->theme);
    if (!t) {
        return;
    }
    if (strchr(t, '.')) { /* a theme file */
        char path[256];
        snprintf(path, sizeof path, "examples/themes/%s", t);
        if (!uimanager_load_theme(path)) {
            snprintf(path, sizeof path, "themes/%s", t); /* run from examples/ */
            if (!uimanager_load_theme(path)) {
                set_status(a, "theme file not found (run from the project root)");
                return;
            }
        }
        set_status(a, "theme loaded");
    } else {
        uimanager_set_look_and_feel(t);
        set_status(a, "Look & Feel set");
    }
}

static void on_put(ActionEvent *e, void *d) {
    App *a = d;
    const char *k = jcombobox_get_selected_item(a->key);
    const char *v = jtextfield_get_text(a->value);
    char msg[160];
    if (uimanager_put(k, v)) {
        snprintf(msg, sizeof msg, "%s = %s", k, v);
    } else {
        snprintf(msg, sizeof msg, "invalid value for %s: \"%s\"", k, v);
    }
    set_status(a, msg);
}

int main(void) {
    static App a;
    JPanel *palette = jpanel_new();
    jcomponent_set_preferred_size(palette, 90, 11); /* 9 rows + the border */
    jcomponent_set_paint_callback(palette, paint_palette, NULL);
    jcomponent_set_border(palette, borderfactory_create_titled_border("xterm 256-color palette"));

    const char *themes[] = {"Metal", "Dark", "Plain", "ocean.theme", "amber.theme", "paper.theme"};
    a.theme = jcombobox_new_items(themes, 6);
    jcombobox_add_action_listener(a.theme, on_theme, &a);
    int nkeys;
    const char **keys = uimanager_get_keys(&nkeys);
    a.key = jcombobox_new_items(keys + 2, nkeys - 2); /* without "base" and "name" */
    jcombobox_set_selected_item(a.key, "button_focus_bg");
    a.value = jtextfield_new_text("#ff5f00", 12);
    JButton *put = jbutton_new("Apply");
    jbutton_add_action_listener(put, on_put, &a);
    jtextfield_add_action_listener(a.value, on_put, &a);

    JPanel *controls = jpanel_new_layout(flowlayout_new_align(FlowLayout_LEFT));
    jcomponent_set_border(controls, borderfactory_create_titled_border("Themes and UIManager.put"));
    jcontainer_add(controls, jlabel_new("Theme:"));
    jcontainer_add(controls, a.theme);
    jcontainer_add(controls, jlabel_new("  Key:"));
    jcontainer_add(controls, a.key);
    jcontainer_add(controls, jlabel_new("="));
    jcontainer_add(controls, a.value);
    jcontainer_add(controls, put);

    JPanel *sample = jpanel_new();
    jcontainer_add(sample, jbutton_new("Button"));
    jcontainer_add(sample, jtextfield_new_text("text field", 12));
    jcontainer_add(sample, jcheckbox_new_selected("check", true));
    JProgressBar *pb = jprogressbar_new(0, 100);
    jprogressbar_set_value(pb, 65);
    jprogressbar_set_string_painted(pb, true);
    jcontainer_add(sample, pb);

    a.status = jlabel_new("");
    nswing_init(); /* starts the terminal now, so color_get_terminal_colors knows its colors */
    set_status(&a, "Ready");
    JPanel *south = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(south, controls, BorderLayout_NORTH);
    jcontainer_add_with_constraints(south, sample, BorderLayout_CENTER);
    jcontainer_add_with_constraints(south, a.status, BorderLayout_SOUTH);

    JFrame *f = jframe_new("Colors: 256 / RGB / themes (0.4.0)");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
    jframe_add_with_constraints(f, palette, BorderLayout_CENTER);
    jframe_add_with_constraints(f, south, BorderLayout_SOUTH);
    jframe_pack(f);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
