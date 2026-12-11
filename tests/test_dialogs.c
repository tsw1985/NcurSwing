/* Modal dialogs: JOptionPane (message, confirm, input, choices, options), JFileChooser
 * (open, save, folders, filters, hidden files, nested error message) and JColorChooser.
 * The modal handler (nswtest_set_modal_handler) answers each dialog like a user. */
#include "check.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

/* ---------------- a small script of answers ----------------
 * Each time a dialog opens, the handler takes the next "step": the keys to press. */
#define MAX_STEPS 8

typedef struct {
    const char *keys[MAX_STEPS][6];   /* keys of each step, ending with NULL */
    const char *must_show[MAX_STEPS]; /* text that the dialog must show (or NULL) */
    int step;
} Script;

static Script g_script;

static void script_reset(void) {
    memset(&g_script, 0, sizeof g_script);
}

/* adds one step: the text the dialog must show and up to 5 keys */
static void script_add(const char *must_show,
                       const char *key1,
                       const char *key2,
                       const char *key3,
                       const char *key4,
                       const char *key5) {
    int index = 0;
    while (index < MAX_STEPS && g_script.keys[index][0] != NULL) {
        index++;
    }
    g_script.must_show[index] = must_show;
    g_script.keys[index][0] = key1;
    g_script.keys[index][1] = key2;
    g_script.keys[index][2] = key3;
    g_script.keys[index][3] = key4;
    g_script.keys[index][4] = key5;
}

/* clicks the text "text" (first occurrence) on the screen */
static void click_text(const char *text) {
    int x;
    int y;
    if (nswtest_find_text(text, &x, &y)) {
        nswtest_click(x, y, 1, 1);
    } else {
        CHECK(false);
    }
}

/* a key is "TYPE:text" (types text), "CLICK:text" (clicks that text) or a keystroke
 * ("ENTER", "alt N", ...) */
static void do_key(const char *key) {
    if (strncmp(key, "TYPE:", 5) == 0) {
        nswtest_type(key + 5);
    } else if (strncmp(key, "CLICK:", 6) == 0) {
        click_text(key + 6);
    } else {
        nswtest_press(key);
    }
}

static void script_handler(JFrame *dialog, void *data) {
    (void)dialog;
    (void)data;
    int step = g_script.step;
    g_script.step++;
    CHECK(step < MAX_STEPS);
    if (step >= MAX_STEPS) {
        nswtest_press("ESCAPE");
        return;
    }
    if (g_script.must_show[step] != NULL) {
        CHECK_SCREEN(g_script.must_show[step]);
    }
    for (int k = 0; k < 5 && g_script.keys[step][k] != NULL; k++) {
        do_key(g_script.keys[step][k]);
    }
}

static JFrame *g_frame;

static void start(void) {
    script_reset();
    nswtest_set_modal_handler(script_handler, NULL);
    g_frame = test_frame(jlabel_new("main window"), 80, 24);
}

/* ======================= JOptionPane ======================= */

static void test_message_dialogs(void) {
    start();
    script_add("Saved correctly", "ENTER", NULL, NULL, NULL, NULL);
    joptionpane_show_message_dialog(g_frame,
                                    "Saved correctly",
                                    "Info",
                                    JOptionPane_INFORMATION_MESSAGE);
    /* every icon type, the default title and a long text that must be wrapped */
    const char *long_text = "This is a very long message that does not fit on one line of "
                            "sixty columns, so the dialog has to wrap it.\nAnd a second line.";
    script_add("Error", "ENTER", NULL, NULL, NULL, NULL);
    joptionpane_show_message_dialog(NULL, long_text, NULL, JOptionPane_ERROR_MESSAGE);
    script_add("Warning", "ESCAPE", NULL, NULL, NULL, NULL);
    joptionpane_show_message_dialog(g_frame, "careful", NULL, JOptionPane_WARNING_MESSAGE);
    script_add("Question", "ENTER", NULL, NULL, NULL, NULL);
    joptionpane_show_message_dialog(g_frame, "why?", NULL, JOptionPane_QUESTION_MESSAGE);
    script_add("Message", "ENTER", NULL, NULL, NULL, NULL);
    joptionpane_show_message_dialog(g_frame, "plain", NULL, JOptionPane_PLAIN_MESSAGE);
    CHECK_INT(g_script.step, 5);
    CHECK_SCREEN("main window"); /* every dialog is gone */
}

static void test_confirm_dialogs(void) {
    start();
    script_add("Delete it?", "ENTER", NULL, NULL, NULL, NULL);
    CHECK_INT(
        joptionpane_show_confirm_dialog(g_frame, "Delete it?", NULL, JOptionPane_YES_NO_OPTION),
        JOptionPane_YES_OPTION);
    script_add("Delete it?", "alt N", NULL, NULL, NULL, NULL);
    CHECK_INT(joptionpane_show_confirm_dialog(g_frame,
                                              "Delete it?",
                                              "Confirm",
                                              JOptionPane_YES_NO_OPTION),
              JOptionPane_NO_OPTION);
    script_add("Save changes?", "alt C", NULL, NULL, NULL, NULL);
    CHECK_INT(joptionpane_show_confirm_dialog(g_frame,
                                              "Save changes?",
                                              "Notepad",
                                              JOptionPane_YES_NO_CANCEL_OPTION),
              JOptionPane_CANCEL_OPTION);
    script_add("Save changes?", "ESCAPE", NULL, NULL, NULL, NULL);
    CHECK_INT(joptionpane_show_confirm_dialog(g_frame,
                                              "Save changes?",
                                              "Notepad",
                                              JOptionPane_YES_NO_CANCEL_OPTION),
              JOptionPane_CLOSED_OPTION);
    script_add("Continue?", "alt C", NULL, NULL, NULL, NULL);
    CHECK_INT(joptionpane_show_confirm_dialog_type(g_frame,
                                                   "Continue?",
                                                   "Go",
                                                   JOptionPane_OK_CANCEL_OPTION,
                                                   JOptionPane_WARNING_MESSAGE),
              JOptionPane_CANCEL_OPTION);
    script_add("Only OK", "ENTER", NULL, NULL, NULL, NULL);
    CHECK_INT(joptionpane_show_confirm_dialog_type(g_frame,
                                                   "Only OK",
                                                   "Go",
                                                   JOptionPane_DEFAULT_OPTION,
                                                   JOptionPane_PLAIN_MESSAGE),
              JOptionPane_OK_OPTION);
}

static void test_input_dialogs(void) {
    start();
    script_add("Your name:", "ctrl A", "TYPE:Ada", "ENTER", NULL, NULL);
    char *name = joptionpane_show_input_dialog(g_frame, "Your name:", NULL, "nobody");
    CHECK_STR(name, "Ada");
    free(name);

    script_add("Your name:", "ENTER", NULL, NULL, NULL, NULL); /* keeps the initial text */
    name = joptionpane_show_input_dialog(g_frame, "Your name:", "Name", "nobody");
    CHECK_STR(name, "nobody");
    free(name);

    script_add("Your name:", "TYPE:x", "ESCAPE", NULL, NULL, NULL); /* cancelled: NULL */
    name = joptionpane_show_input_dialog(g_frame, "Your name:", "Name", NULL);
    CHECK(name == NULL);

    const char *fruits[] = {"Apple", "Banana", "Cherry"};
    script_add("Choose a fruit", "DOWN", "alt O", NULL, NULL, NULL);
    CHECK_INT(joptionpane_show_input_dialog_choices(g_frame, "Choose a fruit", NULL, fruits, 3, 0),
              1);
    script_add("Choose a fruit", "ESCAPE", NULL, NULL, NULL, NULL);
    CHECK_INT(joptionpane_show_input_dialog_choices(g_frame, "Choose a fruit", "F", fruits, 3, 2),
              -1);
}

static void test_option_dialogs(void) {
    start();
    const char *options[] = {"Retry", "Ignore", "Abort"};
    /* the initial option (1) is the default button: ENTER chooses it */
    script_add("Disk error", "ENTER", NULL, NULL, NULL, NULL);
    CHECK_INT(joptionpane_show_option_dialog(g_frame,
                                             "Disk error",
                                             "Error",
                                             JOptionPane_DEFAULT_OPTION,
                                             JOptionPane_ERROR_MESSAGE,
                                             options,
                                             3,
                                             1),
              1);
    script_add("Disk error", "alt A", NULL, NULL, NULL, NULL);
    CHECK_INT(joptionpane_show_option_dialog(g_frame,
                                             "Disk error",
                                             "Error",
                                             JOptionPane_DEFAULT_OPTION,
                                             JOptionPane_ERROR_MESSAGE,
                                             options,
                                             3,
                                             0),
              2);
    /* without options it is a confirm dialog */
    script_add("Sure?", "alt N", NULL, NULL, NULL, NULL);
    CHECK_INT(joptionpane_show_option_dialog(g_frame,
                                             "Sure?",
                                             "Q",
                                             JOptionPane_YES_NO_OPTION,
                                             JOptionPane_QUESTION_MESSAGE,
                                             NULL,
                                             0,
                                             0),
              JOptionPane_NO_OPTION);
}

/* ======================= JFileChooser ======================= */

static char g_dir[64];

static void write_file(const char *name) {
    char path[256];
    snprintf(path, sizeof path, "%s/%s", g_dir, name);
    FILE *file = fopen(path, "w");
    if (file != NULL) {
        fputs("x\n", file);
        fclose(file);
    }
}

/* a temporary folder: a.txt, b.c, .hidden, sub/ and sub/inner.txt */
static void make_folder(void) {
    snprintf(g_dir, sizeof g_dir, "/tmp/nswtest-XXXXXX");
    if (mkdtemp(g_dir) == NULL) {
        CHECK(false);
        return;
    }
    write_file("a.txt");
    write_file("b.c");
    write_file(".hidden");
    char sub[128];
    snprintf(sub, sizeof sub, "%s/sub", g_dir);
    mkdir(sub, 0700);
    write_file("sub/inner.txt");
}

static void remove_folder(void) {
    const char *names[] = {"a.txt", "b.c", ".hidden", "sub/inner.txt", "sub", "new.txt"};
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
        char path[256];
        snprintf(path, sizeof path, "%s/%s", g_dir, names[i]);
        remove(path);
    }
    rmdir(g_dir);
}

static void expect_selected(JFileChooser *chooser, const char *name) {
    char expected[256];
    snprintf(expected, sizeof expected, "%s/%s", g_dir, name);
    CHECK_STR(jfilechooser_get_selected_file(chooser), expected);
}

static void test_file_chooser_open(void) {
    start();
    make_folder();
    JFileChooser *chooser = jfilechooser_new(g_dir);
    CHECK(strstr(jfilechooser_get_current_directory(chooser), "nswtest-") != NULL);

    /* type the name of an existing file */
    script_add("a.txt", "alt N", "TYPE:a.txt", "ENTER", NULL, NULL);
    CHECK_INT(jfilechooser_show_open_dialog(chooser, g_frame), JFileChooser_APPROVE_OPTION);
    expect_selected(chooser, "a.txt");

    /* a file that does not exist: an error message opens inside the chooser (nested
     * dialog), then the chooser is cancelled */
    script_add("Open", "alt N", "TYPE:missing.txt", "ENTER", "ESCAPE", NULL);
    script_add("does not exist", "ENTER", NULL, NULL, NULL, NULL);
    CHECK_INT(jfilechooser_show_open_dialog(chooser, g_frame), JFileChooser_CANCEL_OPTION);
    CHECK(jfilechooser_get_selected_file(chooser) == NULL);
    CHECK_INT(g_script.step, 3);

    /* choose with the list: the first entry is "../", then "sub/" (folders first),
     * ENTER on a folder opens it, ENTER on a file approves it */
    script_add("sub/", "DOWN", "ENTER", "DOWN", "ENTER", NULL);
    CHECK_INT(jfilechooser_show_open_dialog(chooser, NULL), JFileChooser_APPROVE_OPTION);
    expect_selected(chooser, "sub/inner.txt");
    jfilechooser_free(chooser);
    remove_folder();
}

static void test_file_chooser_filters_and_hidden(void) {
    start();
    make_folder();
    JFileChooser *chooser = jfilechooser_new(g_dir);
    jfilechooser_set_dialog_title(chooser, "Pick a text");
    jfilechooser_add_choosable_file_filter(chooser, "Text (*.txt)", ".txt, TXT");
    jfilechooser_add_choosable_file_filter(chooser, "C (*.c)", "c");
    jfilechooser_set_dialog_title(chooser, "Pick a text"); /* replacing the title */
    script_add("Pick a text", "ESCAPE", NULL, NULL, NULL, NULL);
    CHECK_INT(jfilechooser_show_open_dialog(chooser, g_frame), JFileChooser_CANCEL_OPTION);

    /* the first user filter is active: a.txt is shown, b.c is not */
    script_add("a.txt", "ESCAPE", NULL, NULL, NULL, NULL);
    jfilechooser_show_open_dialog(chooser, g_frame);
    CHECK(!nswtest_screen_contains("b.c"));

    /* without "All files" the active filter must still be "Text": a.txt, not b.c */
    jfilechooser_set_file_hiding_enabled(chooser, false);
    jfilechooser_set_accept_all_file_filter_used(chooser, false);
    script_add("Text (*.txt)", "ESCAPE", NULL, NULL, NULL, NULL);
    jfilechooser_show_open_dialog(chooser, g_frame);
    CHECK(!nswtest_screen_contains("b.c"));
    jfilechooser_set_dialog_title(chooser, NULL);
    jfilechooser_free(chooser);
    remove_folder();
}

/* the dialog answered with the mouse: the filter combo, the "Show hidden" checkbox,
 * the "up" and "home" buttons and Cancel */
static void mouse_handler(JFrame *dialog, void *data) {
    (void)dialog;
    (void)data;
    CHECK_SCREEN("a.txt");
    click_text("Text (*.txt)"); /* opens the combo popup */
    click_text("All files");    /* chooses "All files": b.c appears */
    CHECK_SCREEN("b.c");
    click_text("Show hidden");
    CHECK_SCREEN(".hidden");
    click_text("Show hidden");
    CHECK(!nswtest_screen_contains(".hidden"));
    int x;
    int y;
    if (nswtest_find_text("↑", &x, &y) || nswtest_find_text(" ^ ", &x, &y)) {
        nswtest_click(x, y, 1, 1); /* up one level */
    }
    CHECK(!nswtest_screen_contains("a.txt"));
    click_text("~"); /* home folder */
    click_text("Cancel");
}

static void test_file_chooser_mouse(void) {
    start();
    make_folder();
    JFileChooser *chooser = jfilechooser_new(g_dir);
    jfilechooser_add_choosable_file_filter(chooser, "Text (*.txt)", "txt");
    nswtest_set_modal_handler(mouse_handler, NULL);
    CHECK_INT(jfilechooser_show_open_dialog(chooser, g_frame), JFileChooser_CANCEL_OPTION);
    jfilechooser_free(chooser);
    remove_folder();
}

static void test_file_chooser_save_and_folders(void) {
    start();
    make_folder();
    JFileChooser *chooser = jfilechooser_new("/this/folder/does/not/exist"); /* -> cwd */
    jfilechooser_set_current_directory(chooser, g_dir);
    jfilechooser_set_current_directory(chooser, "/does/not/exist/either"); /* ignored */
    jfilechooser_set_selected_file(chooser, "new.txt");
    jfilechooser_set_selected_file(chooser, "new.txt");  /* replacing it */
    script_add("Save", "ENTER", NULL, NULL, NULL, NULL); /* a new file can be saved */
    CHECK_INT(jfilechooser_show_save_dialog(chooser, g_frame), JFileChooser_APPROVE_OPTION);
    expect_selected(chooser, "new.txt");

    /* a folder typed in the name field is opened, not chosen */
    jfilechooser_set_selected_file(chooser, NULL);
    script_add("Save", "TYPE:sub", "ENTER", "TYPE:inner.txt", "ENTER", NULL);
    CHECK_INT(jfilechooser_show_dialog(chooser, g_frame, "Export"), JFileChooser_APPROVE_OPTION);
    expect_selected(chooser, "sub/inner.txt");
    jfilechooser_free(chooser);

    /* folders only: the selected folder is the answer; an absolute path works too */
    chooser = jfilechooser_new(g_dir);
    jfilechooser_set_file_selection_mode(chooser, JFileChooser_DIRECTORIES_ONLY);
    script_add("sub/", "DOWN", "alt N", "ENTER", NULL, NULL);
    CHECK_INT(jfilechooser_show_open_dialog(chooser, g_frame), JFileChooser_APPROVE_OPTION);
    expect_selected(chooser, "sub");
    char absolute[128];
    snprintf(absolute, sizeof absolute, "TYPE:%s/a.txt", g_dir);
    script_add(NULL, "alt N", "ctrl A", absolute, "ENTER", "ESCAPE"); /* a file: refused */
    CHECK_INT(jfilechooser_show_open_dialog(chooser, g_frame), JFileChooser_CANCEL_OPTION);
    jfilechooser_free(chooser);

    /* files and folders: an empty name chooses the current folder */
    chooser = jfilechooser_new(g_dir);
    jfilechooser_set_file_selection_mode(chooser, JFileChooser_FILES_AND_DIRECTORIES);
    script_add(NULL, "alt N", "ctrl A", "BACK_SPACE", "ENTER", NULL);
    CHECK_INT(jfilechooser_show_open_dialog(chooser, g_frame), JFileChooser_APPROVE_OPTION);
    CHECK_STR(jfilechooser_get_selected_file(chooser), g_dir);
    jfilechooser_free(chooser);
    jfilechooser_free(NULL); /* allowed, like free(NULL) */
    remove_folder();
}

/* ======================= JColorChooser ======================= */

static void test_color_chooser(void) {
    start();
    /* the initial color is selected; TAB moves to the next color, SPACE selects it */
    script_add("Choose a color", "TAB", "SPACE", "CLICK:OK", NULL, NULL);
    CHECK_INT(jcolorchooser_show_dialog(g_frame, NULL, Color_RED), Color_GREEN);
    script_add("Background", "ESCAPE", NULL, NULL, NULL, NULL); /* cancelled */
    CHECK_INT(jcolorchooser_show_dialog(g_frame, "Background", Color_BLUE), Color_INHERIT);
    script_add(NULL, "CLICK:OK", NULL, NULL, NULL, NULL); /* an invalid initial color: white */
    CHECK_INT(jcolorchooser_show_dialog(NULL, NULL, 99), Color_WHITE);
    script_add(NULL, "ctrl Q", NULL, NULL, NULL, NULL); /* closed with Ctrl+Q */
    CHECK_INT(jcolorchooser_show_dialog(g_frame, NULL, Color_BLACK), Color_INHERIT);
}

/* ======================= modal JDialog ======================= */

typedef struct {
    JDialog *dialog;
    int clicks;
} DialogState;

static void on_dialog_button(ActionEvent *e, void *data) {
    (void)e;
    DialogState *state = data;
    state->clicks++;
    jframe_set_visible(state->dialog, false);
}

static void test_custom_modal_dialog(void) {
    start();
    DialogState state = {0};
    state.dialog = jdialog_new(g_frame, "Custom", true);
    JButton *button = jbutton_new("Close me");
    jbutton_add_action_listener(button, on_dialog_button, &state);
    jframe_add_with_constraints(state.dialog, button, BorderLayout_CENTER);
    jframe_set_default_button(state.dialog, button);
    jframe_pack(state.dialog);
    script_add("Close me", "ENTER", NULL, NULL, NULL, NULL);
    jframe_set_visible(state.dialog, true); /* returns when the handler closes it */
    CHECK_INT(state.clicks, 1);
    script_add("Close me", "ENTER", NULL, NULL, NULL, NULL); /* shown a second time */
    jframe_set_visible(state.dialog, true);
    CHECK_INT(state.clicks, 2);
    jframe_dispose(state.dialog);
    nswtest_flush();
}

int main(void) {
    RUN(test_message_dialogs);
    RUN(test_confirm_dialogs);
    RUN(test_input_dialogs);
    RUN(test_option_dialogs);
    RUN(test_file_chooser_open);
    RUN(test_file_chooser_filters_and_hidden);
    RUN(test_file_chooser_mouse);
    RUN(test_file_chooser_save_and_folders);
    RUN(test_color_chooser);
    RUN(test_custom_modal_dialog);
    return TEST_REPORT();
}
