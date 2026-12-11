/* Colors (256 / RGB), color pairs on screen, themes and UIManager.put. */
#include "check.h"
#include <stdlib.h>
#include <unistd.h>

static void test_color_decode(void) {
    CHECK_INT(color_decode("blue"), Color_BLUE);
    CHECK_INT(color_decode("Bright_Red"), Color_BRIGHT_RED);
    CHECK_INT(color_decode("dark-gray"), Color_DARK_GRAY);
    CHECK_INT(color_decode("default"), Color_DEFAULT);
    CHECK_INT(color_decode("208"), 208);
    CHECK_INT(color_decode("#ff8000"), Color_RGB(255, 128, 0));
    CHECK_INT(color_decode("#f80"), Color_RGB(255, 136, 0));
    CHECK_INT(color_decode("rgb(1,2,3)"), Color_RGB(1, 2, 3));
    CHECK_INT(color_decode("nonsense"), Color_INHERIT);
    CHECK_INT(color_decode("300"), Color_INHERIT);
    CHECK_INT(color_rgb(10, 20, 30), Color_RGB(10, 20, 30));
    CHECK_INT(color_index(42), 42);
}

static void test_256_colors_on_screen(void) {
    JLabel *l = jlabel_new("XYZ");
    jcomponent_set_opaque(l, true);
    jcomponent_set_foreground(l, color_index(208));
    jcomponent_set_background(l, Color_RGB(0, 0, 135)); /* exactly palette 18 */
    test_frame(l, 20, 5);
    int x;
    int y;
    CHECK(nswtest_find_text("XYZ", &x, &y));
    Color fg;
    Color bg;
    wchar_t ch;
    CHECK(nswtest_cell(x, y, &ch, &fg, &bg, NULL));
    CHECK_INT(ch, L'X');
    CHECK(color_get_terminal_colors() >= 256);
    CHECK_INT(fg, 208);
    CHECK_INT(bg, 18);
    jcomponent_set_background(l, Color_RGB(255, 0, 0)); /* an exact system color is preferred */
    nswtest_flush();
    CHECK(nswtest_cell(x, y, NULL, NULL, &bg, NULL));
    CHECK_INT(bg, Color_BRIGHT_RED);
}

static void test_uimanager_put(void) {
    CHECK(uimanager_set_look_and_feel("Metal"));
    CHECK(uimanager_put("button_bg", "#5f00af"));
    CHECK_INT(uimanager_get_look_and_feel()->button_bg, Color_RGB(95, 0, 175));
    CHECK(uimanager_put("button_focus_style", "bold|underline"));
    CHECK_INT(uimanager_get_look_and_feel()->button_focus_style, Font_BOLD | Font_UNDERLINE);
    CHECK(uimanager_put("shadows", "off"));
    CHECK(!uimanager_get_look_and_feel()->shadows);
    CHECK(uimanager_put("desktop_char", "·"));
    CHECK_INT(uimanager_get_look_and_feel()->desktop_char, L'·');
    CHECK(!uimanager_put("no_such_key", "1"));
    CHECK(!uimanager_put("button_bg", "notacolor"));
    CHECK(!uimanager_put("shadows", "maybe"));
    int n;
    const char **keys = uimanager_get_keys(&n);
    CHECK(n > 40);
    CHECK_STR(keys[0], "base");
    /* a focused button shows the new colors */
    JButton *b = jbutton_new("Go");
    test_frame(b, 20, 5);
    int x;
    int y;
    CHECK(nswtest_find_text("Go", &x, &y));
    Color bg;
    int st;
    CHECK(nswtest_cell(x, y, NULL, NULL, &bg, &st));
    CHECK_INT(bg, uimanager_get_look_and_feel()->button_focus_bg);
    CHECK(st & Font_UNDERLINE);
    uimanager_set_look_and_feel("Metal");
}

static void test_theme_file(void) {
    char path[] = "/tmp/nswing_theme_XXXXXX";
    int fd = mkstemp(path);
    CHECK(fd >= 0);
    FILE *f = fdopen(fd, "w");
    fputs("# test theme\n"
          "base = Dark\n"
          "name = Ocean\n"
          "background = #1e1e2e   # inline comment\n"
          "Selection.BG = cyan\n"
          "title_style = bold\n",
          f);
    fclose(f);
    CHECK(uimanager_load_theme(path));
    LookAndFeel *l = uimanager_get_look_and_feel();
    CHECK_STR(l->name, "Ocean");
    CHECK_INT(l->background, Color_RGB(0x1e, 0x1e, 0x2e));
    CHECK_INT(l->selection_bg, Color_CYAN);
    CHECK_INT(l->button_focus_bg, Color_MAGENTA); /* from the Dark base */
    f = fopen(path, "w");
    fputs("background = blue\nbroken line\nfield_bg = ???\n", f);
    fclose(f);
    CHECK(!uimanager_load_theme(path));                               /* errors are reported */
    CHECK_INT(uimanager_get_look_and_feel()->background, Color_BLUE); /* valid lines applied */
    unlink(path);
    CHECK(!uimanager_load_theme("/nonexistent/x.theme"));
    uimanager_set_look_and_feel("Metal");
}

int main(void) {
    RUN(test_color_decode);
    RUN(test_256_colors_on_screen);
    RUN(test_uimanager_put);
    RUN(test_theme_file);
    return TEST_REPORT();
}
