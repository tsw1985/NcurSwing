/* Notepad: JTextArea + JScrollPane + JMenuBar + JFileChooser + JOptionPane.
 * Try: typing, selecting with Shift+arrows, Ctrl+C/X/V, Ctrl+Z/Y,
 * File > Open (Ctrl+O), Save (Ctrl+S), View > Word wrap. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <nswing.h>

typedef struct {
    JFrame *frame;
    JTextArea *area;
    JLabel *status;
    JCheckBoxMenuItem *wrap;
    char path[4096];
    bool modified;
} Notepad;

static void update_title(Notepad *n) {
    char buf[4200];
    const char *name;
    if (n->path[0]) {
        if (strrchr(n->path, '/')) {
            name = strrchr(n->path, '/') + 1;
        } else {
            name = n->path;
        }
    } else {
        name = "Untitled";
    }
    if (n->modified) {
        snprintf(buf, sizeof buf, "*%s - Notepad", name); /* "*": not saved */
    } else {
        snprintf(buf, sizeof buf, "%s - Notepad", name);
    }
    jframe_set_title(n->frame, buf);
}

static void on_caret(CaretEvent *e, void *d) {
    Notepad *n = d;
    int line = jtextarea_get_line_of_offset(n->area, e->dot);
    int col = e->dot - jtextarea_get_line_start_offset(n->area, line);
    char buf[128];
    snprintf(buf,
             sizeof buf,
             " Ln %d, Col %d   |   %d characters   |   %d lines",
             line + 1,
             col + 1,
             jtextcomponent_get_length(n->area),
             jtextarea_get_line_count(n->area));
    jlabel_set_text(n->status, buf);
}
static void on_doc(DocumentEvent *e, void *d) {
    Notepad *n = d;
    if (!n->modified) {
        n->modified = true;
        update_title(n);
    }
}

static bool load(Notepad *n, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        return false;
    }
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (len > 4 * 1024 * 1024) {
        fclose(f);
        return false;
    }
    char *buf = malloc((size_t)len + 1);
    size_t r = fread(buf, 1, (size_t)len, f);
    buf[r] = 0;
    fclose(f);
    jtextarea_set_text(n->area, buf);
    free(buf);
    jtextcomponent_set_caret_position(n->area, 0);
    snprintf(n->path, sizeof n->path, "%s", path);
    n->modified = false;
    update_title(n);
    return true;
}

static bool save_to(Notepad *n, const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) {
        joptionpane_show_message_dialog(n->frame,
                                        "Could not write the file.",
                                        "Error",
                                        JOptionPane_ERROR_MESSAGE);
        return false;
    }
    const char *t = jtextarea_get_text(n->area);
    fwrite(t, 1, strlen(t), f);
    fclose(f);
    snprintf(n->path, sizeof n->path, "%s", path);
    n->modified = false;
    update_title(n);
    return true;
}

static bool save_as(Notepad *n) {
    JFileChooser *fc = jfilechooser_new(NULL);
    jfilechooser_add_choosable_file_filter(fc, "Text (*.txt)", "txt");
    bool ok = false;
    if (jfilechooser_show_save_dialog(fc, n->frame) == JFileChooser_APPROVE_OPTION) {
        const char *path = jfilechooser_get_selected_file(fc);
        FILE *ex = fopen(path, "r");
        if (ex) {
            fclose(ex);
            if (joptionpane_show_confirm_dialog(n->frame,
                                                "The file already exists. Overwrite it?",
                                                "Save",
                                                JOptionPane_YES_NO_OPTION) !=
                JOptionPane_YES_OPTION) {
                jfilechooser_free(fc);
                return false;
            }
        }
        ok = save_to(n, path);
    }
    jfilechooser_free(fc);
    return ok;
}
static bool save(Notepad *n) {
    if (n->path[0]) {
        return save_to(n, n->path);
    } else {
        return save_as(n);
    }
}

/* returns true if we can go on (changes discarded or saved) */
static bool confirm_discard(Notepad *n) {
    if (!n->modified) {
        return true;
    }
    int r = joptionpane_show_confirm_dialog(n->frame,
                                            "There are unsaved changes. Save them?",
                                            "Notepad",
                                            JOptionPane_YES_NO_CANCEL_OPTION);
    if (r == JOptionPane_YES_OPTION) {
        return save(n);
    }
    return r == JOptionPane_NO_OPTION;
}

static void a_new(ActionEvent *e, void *d) {
    Notepad *n = d;
    if (!confirm_discard(n)) {
        return;
    }
    jtextarea_set_text(n->area, "");
    n->path[0] = 0;
    n->modified = false;
    update_title(n);
}
static void a_open(ActionEvent *e, void *d) {
    Notepad *n = d;
    if (!confirm_discard(n)) {
        return;
    }
    JFileChooser *fc = jfilechooser_new(NULL);
    jfilechooser_add_choosable_file_filter(fc,
                                           "Text and code (*.txt, *.c, *.h, *.md)",
                                           "txt,c,h,md");
    if (jfilechooser_show_open_dialog(fc, n->frame) == JFileChooser_APPROVE_OPTION) {
        if (!load(n, jfilechooser_get_selected_file(fc))) {
            joptionpane_show_message_dialog(n->frame,
                                            "Could not open the file (too large?).",
                                            "Error",
                                            JOptionPane_ERROR_MESSAGE);
        }
    }
    jfilechooser_free(fc);
}
static void a_save(ActionEvent *e, void *d) {
    save(d);
}
static void a_save_as(ActionEvent *e, void *d) {
    save_as(d);
}
static void a_exit(ActionEvent *e, void *d) {
    Notepad *n = d;
    if (confirm_discard(n)) {
        nswing_exit(0);
    }
}
static void a_undo(ActionEvent *e, void *d) {
    jtextcomponent_undo(((Notepad *)d)->area);
}
static void a_redo(ActionEvent *e, void *d) {
    jtextcomponent_redo(((Notepad *)d)->area);
}
static void a_cut(ActionEvent *e, void *d) {
    jtextcomponent_cut(((Notepad *)d)->area);
}
static void a_copy(ActionEvent *e, void *d) {
    jtextcomponent_copy(((Notepad *)d)->area);
}
static void a_paste(ActionEvent *e, void *d) {
    jtextcomponent_paste(((Notepad *)d)->area);
}
static void a_select_all(ActionEvent *e, void *d) {
    jtextcomponent_select_all(((Notepad *)d)->area);
}
static void a_date(ActionEvent *e, void *d) {
    jtextcomponent_replace_selection(((Notepad *)d)->area, "[" __DATE__ " " __TIME__ "]");
}
static void a_wrap(ActionEvent *e, void *d) {
    Notepad *n = d;
    bool w = jcheckboxmenuitem_is_selected(n->wrap);
    jtextarea_set_line_wrap(n->area, w);
    jtextarea_set_wrap_style_word(n->area, true);
}
static void a_find(ActionEvent *e, void *d) {
    Notepad *n = d;
    char *q = joptionpane_show_input_dialog(n->frame, "Text to find:", "Find", NULL);
    if (!q) {
        return;
    }
    const char *t = jtextarea_get_text(n->area);
    int from = jtextcomponent_get_caret_position(n->area);
    /* positions are in characters: convert by counting UTF-8 bytes */
    int chars = 0;
    const char *p = t;
    const char *start = t;
    while (*p && chars < from) {
        if ((*p & 0xC0) != 0x80) {
            chars++;
        }
        p++;
    }
    while (*p && (*p & 0xC0) == 0x80) {
        p++;
    }
    const char *hit;
    if (*q) {
        hit = strstr(p, q);
    } else {
        hit = NULL;
    }
    if (!hit && *q) {
        hit = strstr(start, q);
    }
    if (hit) {
        int s = 0;
        int l = 0;
        for (const char *k = t; k < hit; k++) {
            if ((*k & 0xC0) != 0x80) {
                s++;
            }
        }
        for (const char *k = q; *k; k++) {
            if ((*k & 0xC0) != 0x80) {
                l++;
            }
        }
        jtextcomponent_select(n->area, s, s + l);
    } else {
        joptionpane_show_message_dialog(n->frame,
                                        "Text not found.",
                                        "Find",
                                        JOptionPane_INFORMATION_MESSAGE);
    }
    free(q);
}
static void a_about(ActionEvent *e, void *d) {
    joptionpane_show_message_dialog(((Notepad *)d)->frame,
                                    "Sample notepad\nNcurSwing: Swing for the terminal, in "
                                    "C.\n\nCtrl+O open · Ctrl+S save · Ctrl+Q quit",
                                    "About",
                                    JOptionPane_INFORMATION_MESSAGE);
}

static JMenuItem *
item(JMenu *m, const char *txt, wchar_t mn, const char *acc, ActionListener fn, Notepad *n) {
    JMenuItem *i = jmenuitem_new_mnemonic(txt, mn);
    if (acc) {
        jmenuitem_set_accelerator(i, keystroke_parse(acc));
    }
    jmenuitem_add_action_listener(i, fn, n);
    jmenu_add(m, i);
    return i;
}

static void on_closing(WindowEvent *e, void *d) {
    a_exit(NULL, d);
}

int main(int argc, char **argv) {
    static Notepad n;
    n.frame = jframe_new("Notepad");
    jframe_set_default_close_operation(n.frame, JFrame_DO_NOTHING_ON_CLOSE);
    WindowListener wl = {
        .window_closing = on_closing,
        .user_data = &n,
    };
    jframe_add_window_listener(n.frame, &wl);

    JMenuBar *bar = jmenubar_new();
    JMenu *file = jmenu_new("File");
    abstractbutton_set_mnemonic(file, 'F');
    item(file, "New", 'N', "ctrl N", a_new, &n);
    item(file, "Open...", 'O', "ctrl O", a_open, &n);
    item(file, "Save", 'S', "ctrl S", a_save, &n);
    item(file, "Save as...", 'A', NULL, a_save_as, &n);
    jmenu_add_separator(file);
    item(file, "Exit", 'x', "ctrl Q", a_exit, &n);
    JMenu *edit = jmenu_new("Edit");
    abstractbutton_set_mnemonic(edit, 'E');
    item(edit, "Undo", 'U', "ctrl Z", a_undo, &n);
    item(edit, "Redo", 'R', "ctrl Y", a_redo, &n);
    jmenu_add_separator(edit);
    item(edit, "Cut", 't', "ctrl X", a_cut, &n);
    item(edit, "Copy", 'C', "ctrl C", a_copy, &n);
    item(edit, "Paste", 'P', "ctrl V", a_paste, &n);
    jmenu_add_separator(edit);
    item(edit, "Find...", 'F', "ctrl F", a_find, &n);
    item(edit, "Select all", 'A', "ctrl A", a_select_all, &n);
    item(edit, "Date and time", 'D', "F5", a_date, &n);
    JMenu *view = jmenu_new("View");
    abstractbutton_set_mnemonic(view, 'V');
    n.wrap = jcheckboxmenuitem_new("Word wrap", false);
    jcheckboxmenuitem_set_mnemonic(n.wrap, 'W');
    jcheckboxmenuitem_add_action_listener(n.wrap, a_wrap, &n);
    jmenu_add(view, n.wrap);
    JMenu *help = jmenu_new("Help");
    abstractbutton_set_mnemonic(help, 'H');
    item(help, "About...", 'A', NULL, a_about, &n);
    jmenubar_add(bar, file);
    jmenubar_add(bar, edit);
    jmenubar_add(bar, view);
    jmenubar_add(bar, help);
    jframe_set_jmenu_bar(n.frame, bar);

    n.area = jtextarea_new(20, 70);
    jtextarea_set_tab_inserts(n.area, true); /* like an editor: Tab inserts a tab character */
    jtextcomponent_add_caret_listener(n.area, on_caret, &n);
    DocumentListener dl = {
        .insert_update = on_doc,
        .remove_update = on_doc,
        .user_data = &n,
    };
    jtextcomponent_add_document_listener(n.area, &dl);
    jframe_add_with_constraints(n.frame, jscrollpane_new(n.area), BorderLayout_CENTER);

    /* context menu of the text area */
    JPopupMenu *pm = jpopupmenu_new();
    JMenuItem *pi;
    pi = jmenuitem_new("Cut");
    jmenuitem_add_action_listener(pi, a_cut, &n);
    jpopupmenu_add(pm, pi);
    pi = jmenuitem_new("Copy");
    jmenuitem_add_action_listener(pi, a_copy, &n);
    jpopupmenu_add(pm, pi);
    pi = jmenuitem_new("Paste");
    jmenuitem_add_action_listener(pi, a_paste, &n);
    jpopupmenu_add(pm, pi);
    jpopupmenu_add_separator(pm);
    pi = jmenuitem_new("Select all");
    jmenuitem_add_action_listener(pi, a_select_all, &n);
    jpopupmenu_add(pm, pi);
    jcomponent_set_component_popup_menu(n.area, pm);

    n.status = jlabel_new(" Ln 1, Col 1");
    jcomponent_set_opaque(n.status, true);
    jcomponent_set_background(n.status, uimanager_get_look_and_feel()->menu_bg);
    jcomponent_set_foreground(n.status, uimanager_get_look_and_feel()->menu_fg);
    jframe_add_with_constraints(n.frame, n.status, BorderLayout_SOUTH);

    if (argc > 1) {
        load(&n, argv[1]);
    } else {
        jtextarea_set_text(n.area,
                           "Welcome to the NcurSwing notepad.\n\n"
                           "Try typing, selecting with Shift+arrows or the mouse,\n"
                           "copy and paste (Ctrl+C / Ctrl+V), undo (Ctrl+Z)...\n"
                           "F10 opens the menu. Right click: context menu.\n");
    }
    n.modified = false;
    update_title(&n);
    jframe_set_size(n.frame, 80, 24);
    jframe_set_extended_state(n.frame, JFrame_MAXIMIZED_BOTH);
    jframe_set_visible(n.frame, true);
    return nswing_main_loop();
}
