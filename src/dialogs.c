/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* JOptionPane, JFileChooser and JColorChooser (built from the library's own components). */
#include "nsw_internal.h"
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#include <strings.h>

/* ======================= helpers ======================= */
static char *wrap_text(const char *msg, int width) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(nsw_str_or(msg, ""), &n);
    wchar_t *out = malloc(sizeof(wchar_t) * (size_t)(n * 2 + 2));
    if (!out) {
        nsw_fatal("out of memory");
    }
    int k = 0;
    int col = 0;
    int last_space = -1;
    for (int i = 0; i < n; i++) {
        wchar_t c = w[i];
        out[k] = c;
        k++;
        if (c == L'\n') {
            col = 0;
            last_space = -1;
            continue;
        }
        if (c == L' ') {
            last_space = k - 1;
        }
        col += nsw_wc_width(c);
        if (col > width && last_space >= 0) {
            out[last_space] = L'\n';
            col = 0;
            for (int j = last_space + 1; j < k; j++) {
                col += nsw_wc_width(out[j]);
            }
            last_space = -1;
        }
    }
    char *r = nsw_wcs_to_utf8(out, k);
    free(w);
    free(out);
    return r;
}

typedef struct {
    JDialog *dlg;
    int result;
    JTextField *input;
    JComboBox *combo;
} OptState;

static void opt_button(ActionEvent *e, void *data) {
    OptState *state = data;
    state->result = atoi(abstractbutton_get_action_command(e->source));
    jframe_set_visible(state->dlg, false);
}
static void opt_input_enter(ActionEvent *e, void *data) {
    (void)e;
    OptState *state = data;
    state->result = 0;
    jframe_set_visible(state->dlg, false);
}

static JLabel *message_icon(int type) {
    const char *t = NULL;
    Color c = Color_INHERIT;
    switch (type) {
        case JOptionPane_ERROR_MESSAGE:
            t = " (x) ";
            c = Color_BRIGHT_RED;
            break;
        case JOptionPane_INFORMATION_MESSAGE:
            t = " (i) ";
            c = Color_BRIGHT_CYAN;
            break;
        case JOptionPane_WARNING_MESSAGE:
            t = " (!) ";
            c = Color_BRIGHT_YELLOW;
            break;
        case JOptionPane_QUESTION_MESSAGE:
            t = " (?) ";
            c = Color_BRIGHT_GREEN;
            break;
        default:
            return NULL;
    }
    JLabel *label = jlabel_new(t);
    jcomponent_set_font_style(label, Font_BOLD);
    if (nsw_laf->background != Color_DEFAULT) {
        jcomponent_set_foreground(label, c);
    }
    jlabel_set_vertical_alignment(label, SwingConstants_TOP);
    return label;
}

static const char *default_title(int type) {
    switch (type) {
        case JOptionPane_ERROR_MESSAGE:
            return "Error";
        case JOptionPane_WARNING_MESSAGE:
            return "Warning";
        case JOptionPane_QUESTION_MESSAGE:
            return "Question";
        default:
            return "Message";
    }
}

static int run_option(void *parent,
                      const char *msg,
                      const char *title,
                      int type,
                      const char *buttons[],
                      int nb,
                      int initial,
                      int input_kind,
                      const char *initial_text,
                      const char *choices[],
                      int nchoices,
                      int initial_choice,
                      char **out_text,
                      int *out_choice) {
    OptState state = {
        .result = JOptionPane_CLOSED_OPTION,
    };
    JFrame *owner;
    if (parent) {
        owner = nsw_window_of(nsw_c(parent));
    } else {
        owner = NULL;
    }
    state.dlg = jdialog_new(owner, nsw_str_or(title, default_title(type)), true);
    jframe_set_default_close_operation(state.dlg, JFrame_HIDE_ON_CLOSE);

    JPanel *center = jpanel_new_layout(borderlayout_new_gaps(1, 0));
    jcomponent_set_border(center, borderfactory_create_empty_border(1, 1, 0, 2));
    JLabel *icon = message_icon(type);
    if (icon) {
        jcontainer_add_with_constraints(center, icon, BorderLayout_WEST);
    }
    char *wrapped = wrap_text(msg, 60);
    JPanel *body = jpanel_new();
    jcontainer_set_layout(body, boxlayout_new(body, BoxLayout_Y_AXIS));
    jcontainer_add(body, jlabel_new(wrapped));
    free(wrapped);
    if (input_kind == 1) {
        state.input = jtextfield_new_text(nsw_str_or(initial_text, ""), 30);
        jtextfield_add_action_listener(state.input, opt_input_enter, &state);
        jcontainer_add(body, box_create_vertical_strut(1));
        jcontainer_add(body, state.input);
    } else if (input_kind == 2) {
        state.combo = jcombobox_new_items(choices, nchoices);
        if (initial_choice >= 0) {
            jcombobox_set_selected_index(state.combo, initial_choice);
        }
        jcontainer_add(body, box_create_vertical_strut(1));
        jcontainer_add(body, state.combo);
    }
    jcontainer_add_with_constraints(center, body, BorderLayout_CENTER);

    JPanel *south = jpanel_new_layout(flowlayout_new_full(FlowLayout_CENTER, 2, 0));
    jcomponent_set_border(south, borderfactory_create_empty_border(1, 0, 0, 0));
    JButton *first = NULL;
    JButton *init_b = NULL;
    for (int i = 0; i < nb; i++) {
        JButton *b = jbutton_new(buttons[i]);
        char cmd[24];
        snprintf(cmd, sizeof cmd, "%d", i);
        jbutton_set_action_command(b, cmd);
        jbutton_add_action_listener(b, opt_button, &state);
        int nch;
        wchar_t *w = nsw_utf8_to_wcs(buttons[i], &nch);
        if (nch > 0) {
            jbutton_set_mnemonic(b, w[0]);
        }
        free(w);
        jcontainer_add(south, b);
        if (!first) {
            first = b;
        }
        if (i == initial) {
            init_b = b;
        }
    }
    if (!init_b) {
        init_b = first;
    }
    jframe_add_with_constraints(state.dlg, center, BorderLayout_CENTER);
    jframe_add_with_constraints(state.dlg, south, BorderLayout_SOUTH);
    jframe_set_default_button(state.dlg, init_b);
    jframe_pack(state.dlg);
    if (state.input) {
        jcomponent_request_focus(state.input);
    } else if (state.combo) {
        jcomponent_request_focus(state.combo);
    } else if (init_b) {
        jcomponent_request_focus(init_b);
    }
    if (!state.input && !state.combo && init_b) {
        state.dlg->focus_owner = (JComponent *)init_b;
    }
    if (state.input) {
        state.dlg->focus_owner = (JComponent *)state.input;
    }
    if (state.combo) {
        state.dlg->focus_owner = (JComponent *)state.combo;
    }

    jframe_set_visible(state.dlg, true); /* modal: blocks */

    if (out_text) {
        if (state.input && state.result == 0) {
            *out_text = nsw_strdup(jtextfield_get_text(state.input));
        } else {
            *out_text = NULL;
        }
    }
    if (out_choice) {
        if (state.combo && state.result == 0) {
            *out_choice = jcombobox_get_selected_index(state.combo);
        } else {
            *out_choice = -1;
        }
    }
    jframe_dispose(state.dlg);
    return state.result;
}

void joptionpane_show_message_dialog(void *parent, const char *msg, const char *title, int type) {
    const char *b[] = {"OK"};
    run_option(parent, msg, title, type, b, 1, 0, 0, NULL, NULL, 0, 0, NULL, NULL);
}

int joptionpane_show_confirm_dialog_type(void *parent,
                                         const char *msg,
                                         const char *title,
                                         int opt,
                                         int type) {
    const char *yn[] = {"Yes", "No"};
    const char *ync[] = {"Yes", "No", "Cancel"};
    const char *oc[] = {"OK", "Cancel"};
    const char *ok[] = {"OK"};
    int r;
    switch (opt) {
        case JOptionPane_YES_NO_OPTION:
            r = run_option(parent, msg, title, type, yn, 2, 0, 0, NULL, NULL, 0, 0, NULL, NULL);
            break;
        case JOptionPane_OK_CANCEL_OPTION:
            r = run_option(parent, msg, title, type, oc, 2, 0, 0, NULL, NULL, 0, 0, NULL, NULL);
            if (r == 1) {
                r = JOptionPane_CANCEL_OPTION;
            }
            break;
        case JOptionPane_DEFAULT_OPTION:
            r = run_option(parent, msg, title, type, ok, 1, 0, 0, NULL, NULL, 0, 0, NULL, NULL);
            break;
        default:
            r = run_option(parent, msg, title, type, ync, 3, 0, 0, NULL, NULL, 0, 0, NULL, NULL);
            break;
    }
    return r;
}
int joptionpane_show_confirm_dialog(void *parent, const char *msg, const char *title, int opt) {
    return joptionpane_show_confirm_dialog_type(parent,
                                                msg,
                                                nsw_str_or(title, "Select an option"),
                                                opt,
                                                JOptionPane_QUESTION_MESSAGE);
}
char *joptionpane_show_input_dialog(void *parent,
                                    const char *msg,
                                    const char *title,
                                    const char *initial) {
    const char *b[] = {"OK", "Cancel"};
    char *out = NULL;
    run_option(parent,
               msg,
               nsw_str_or(title, "Input"),
               JOptionPane_QUESTION_MESSAGE,
               b,
               2,
               0,
               1,
               initial,
               NULL,
               0,
               0,
               &out,
               NULL);
    return out;
}
int joptionpane_show_input_dialog_choices(void *parent,
                                          const char *msg,
                                          const char *title,
                                          const char *choices[],
                                          int n,
                                          int initial) {
    const char *b[] = {"OK", "Cancel"};
    int ch = -1;
    run_option(parent,
               msg,
               nsw_str_or(title, "Input"),
               JOptionPane_QUESTION_MESSAGE,
               b,
               2,
               0,
               2,
               NULL,
               choices,
               n,
               initial,
               NULL,
               &ch);
    return ch;
}
int joptionpane_show_option_dialog(void *parent,
                                   const char *msg,
                                   const char *title,
                                   int opt,
                                   int type,
                                   const char *options[],
                                   int n,
                                   int initial) {
    if (!options || n <= 0) {
        return joptionpane_show_confirm_dialog_type(parent, msg, title, opt, type);
    }
    return run_option(parent,
                      msg,
                      title,
                      type,
                      options,
                      n,
                      initial,
                      0,
                      NULL,
                      NULL,
                      0,
                      0,
                      NULL,
                      NULL);
}

/* ======================= JFileChooser ======================= */
typedef struct {
    char *desc;
    char **exts;
    int nexts;
} FileFilter;

struct JFileChooser {
    char cwd[PATH_MAX];
    char selected[PATH_MAX];
    char *title;
    char *preset_name;
    int mode;
    bool accept_all;
    bool hide_hidden;
    NswList filters; /* FileFilter* */
    int cur_filter;  /* index in "filters", or -1 for "All files" */
    /* dialog state */
    JDialog *dlg;
    DefaultListModel *model;
    JList *list;
    JTextField *name;
    JLabel *path_label;
    JComboBox *filter_combo;
    JCheckBox *hidden_cb;
    NswList names; /* char* */
    NswList isdir; /* (void*)1 / NULL */
    int result;
    bool save;
};

JFileChooser *jfilechooser_new(const char *dir) {
    JFileChooser *chooser = calloc(1, sizeof *chooser);
    if (!chooser) {
        nsw_fatal("out of memory");
    }
    chooser->cur_filter = -1; /* "All files" */
    if (!dir || !realpath(dir, chooser->cwd)) {
        if (!getcwd(chooser->cwd, sizeof chooser->cwd)) {
            strcpy(chooser->cwd, "/");
        }
    }
    chooser->accept_all = true;
    chooser->hide_hidden = true;
    return chooser;
}
void jfilechooser_set_dialog_title(JFileChooser *chooser, const char *t) {
    nsw_set_string(&chooser->title, t);
}
void jfilechooser_set_file_selection_mode(JFileChooser *chooser, int m) {
    chooser->mode = m;
}
void jfilechooser_add_choosable_file_filter(JFileChooser *chooser,
                                            const char *desc,
                                            const char *exts) {
    FileFilter *filter = calloc(1, sizeof *filter);
    if (!filter) {
        nsw_fatal("out of memory");
    }
    filter->desc = nsw_strdup(desc);
    char *copy = nsw_strdup(exts);
    char *save = NULL;
    for (char *t = strtok_r(copy, ", ;", &save); t; t = strtok_r(NULL, ", ;", &save)) {
        filter->exts = nsw_realloc(filter->exts, sizeof(char *) * (size_t)(filter->nexts + 1));
        if (t[0] == '.') {
            t = t + 1; /* ".txt" and "txt" mean the same */
        }
        filter->exts[filter->nexts] = nsw_strdup(t);
        filter->nexts++;
    }
    free(copy);
    nsw_list_add(&chooser->filters, filter);
    /* the first filter added becomes the active one (later ones do not change it) */
    if (chooser->filters.n == 1) {
        chooser->cur_filter = 0;
    }
}
void jfilechooser_set_accept_all_file_filter_used(JFileChooser *chooser, bool b) {
    chooser->accept_all = b;
}
void jfilechooser_set_file_hiding_enabled(JFileChooser *chooser, bool b) {
    chooser->hide_hidden = b;
}
void jfilechooser_set_current_directory(JFileChooser *chooser, const char *d) {
    char tmp[PATH_MAX];
    if (d && realpath(d, tmp)) {
        strcpy(chooser->cwd, tmp);
    }
}
const char *jfilechooser_get_current_directory(JFileChooser *chooser) {
    return chooser->cwd;
}
void jfilechooser_set_selected_file(JFileChooser *chooser, const char *n) {
    nsw_set_string(&chooser->preset_name, n);
}
const char *jfilechooser_get_selected_file(JFileChooser *chooser) {
    if (chooser->selected[0]) {
        return chooser->selected;
    } else {
        return NULL;
    }
}
void jfilechooser_free(JFileChooser *chooser) {
    if (!chooser) {
        return;
    }
    for (int i = 0; i < chooser->filters.n; i++) {
        FileFilter *filter = chooser->filters.items[i];
        for (int k = 0; k < filter->nexts; k++) {
            free(filter->exts[k]);
        }
        free(filter->exts);
        free(filter->desc);
    }
    nsw_list_free_all(&chooser->filters);
    free(chooser->title);
    free(chooser->preset_name);
    free(chooser);
}

/* "Save" or "Open", for the title and the button */
static const char *default_action_text(JFileChooser *chooser) {
    if (chooser->save) {
        return "Save";
    }
    return "Open";
}

/* the active filter, or NULL when every file is shown */
static FileFilter *active_filter(JFileChooser *chooser) {
    int index = chooser->cur_filter;
    if (index < 0 && !chooser->accept_all && chooser->filters.n > 0) {
        index = 0; /* "All files" is not offered: the first filter is used */
    }
    if (index >= 0 && index < chooser->filters.n) {
        return chooser->filters.items[index];
    }
    return NULL;
}

/* position of the active filter in the "Type" combo box ("All files" is the first one) */
static int filter_combo_index(JFileChooser *chooser) {
    int index = chooser->cur_filter;
    if (index < 0 || index >= chooser->filters.n) {
        index = -1;
    }
    if (chooser->accept_all) {
        return index + 1;
    }
    if (index < 0) {
        return 0;
    }
    return index;
}

static bool filter_accepts(JFileChooser *chooser, const char *name) {
    FileFilter *filter = active_filter(chooser);
    if (!filter) {
        return true;
    }
    const char *dot = strrchr(name, '.');
    if (!dot) {
        return false;
    }
    for (int i = 0; i < filter->nexts; i++) {
        if (!strcasecmp(dot + 1, filter->exts[i])) {
            return true;
        }
    }
    return false;
}

static int cmp_entries(const void *a, const void *b) {
    const char *sa = *(char *const *)a;
    const char *sb = *(char *const *)b;
    bool da = sa[strlen(sa) - 1] == '/';
    bool db = sb[strlen(sb) - 1] == '/';
    if (da != db) {
        if (da) {
            return -1;
        } else {
            return 1;
        }
    }
    return strcasecmp(sa, sb);
}

static void fc_reload(JFileChooser *chooser) {
    nsw_list_free_all(&chooser->names);
    DIR *d = opendir(chooser->cwd);
    NswList tmp = {0};
    if (strcmp(chooser->cwd, "/") != 0) {
        nsw_list_add(&tmp, nsw_strdup("../"));
    }
    if (d) {
        while (true) {
            struct dirent *e = readdir(d);
            if (e == NULL) {
                break; /* no more entries */
            }
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) {
                continue;
            }
            if (chooser->hide_hidden && e->d_name[0] == '.') {
                continue;
            }
            char full[PATH_MAX * 2];
            snprintf(full, sizeof full, "%s/%s", chooser->cwd, e->d_name);
            struct stat st;
            bool dir = stat(full, &st) == 0 && S_ISDIR(st.st_mode);
            if (!dir && (chooser->mode == JFileChooser_DIRECTORIES_ONLY ||
                         !filter_accepts(chooser, e->d_name))) {
                continue;
            }
            char *n = malloc(strlen(e->d_name) + 2);
            if (!n) {
                nsw_fatal("out of memory");
            }
            if (dir) {
                sprintf(n, "%s/", e->d_name);
            } else {
                sprintf(n, "%s", e->d_name);
            }
            nsw_list_add(&tmp, n);
        }
        closedir(d);
    }
    int start;
    if (tmp.n > 0 && !strcmp(tmp.items[0], "../")) {
        start = 1;
    } else {
        start = 0;
    }
    qsort(tmp.items + start, (size_t)(tmp.n - start), sizeof(char *), cmp_entries);
    chooser->names = tmp;
    defaultlistmodel_clear(chooser->model);
    for (int i = 0; i < chooser->names.n; i++) {
        const char *n = chooser->names.items[i];
        char shown[PATH_MAX + 8];
        bool dir = n[strlen(n) - 1] == '/';
        const char *mark = " ";
        if (dir) {
            mark = nsw_glyph_str("▸", "+");
        }
        snprintf(shown, sizeof shown, "%s %s", mark, n);
        defaultlistmodel_add_element(chooser->model, shown);
    }
    jlabel_set_text(chooser->path_label, chooser->cwd);
    if (chooser->names.n) {
        jlist_set_selected_index(chooser->list, 0);
    }
}

static void fc_chdir(JFileChooser *chooser, const char *sub) {
    char tmp[PATH_MAX * 2];
    char res[PATH_MAX];
    if (sub[0] == '/') {
        snprintf(tmp, sizeof tmp, "%s", sub);
    } else {
        snprintf(tmp, sizeof tmp, "%s/%s", chooser->cwd, sub);
    }
    if (realpath(tmp, res)) {
        struct stat st;
        if (stat(res, &st) == 0 && S_ISDIR(st.st_mode)) {
            strcpy(chooser->cwd, res);
            fc_reload(chooser);
            if (chooser->mode != JFileChooser_DIRECTORIES_ONLY) {
                jtextfield_set_text(chooser->name, "");
            }
            return;
        }
    }
    beep();
}

static void fc_approve(JFileChooser *chooser) {
    const char *name = jtextfield_get_text(chooser->name);
    char full[PATH_MAX * 2];
    if (!*name) {
        if (chooser->mode == JFileChooser_FILES_ONLY) {
            beep();
            return;
        }
        snprintf(full, sizeof full, "%s", chooser->cwd);
    } else if (name[0] == '/') {
        snprintf(full, sizeof full, "%s", name);
    } else {
        snprintf(full, sizeof full, "%s/%s", chooser->cwd, name);
    }
    struct stat st;
    bool exists = stat(full, &st) == 0;
    bool dir = exists && S_ISDIR(st.st_mode);
    if (dir && chooser->mode == JFileChooser_FILES_ONLY) {
        fc_chdir(chooser, full);
        return;
    }
    if (!chooser->save && !exists) {
        joptionpane_show_message_dialog(chooser->dlg,
                                        "The file does not exist.",
                                        "Open",
                                        JOptionPane_ERROR_MESSAGE);
        return;
    }
    if (!dir && chooser->mode == JFileChooser_DIRECTORIES_ONLY) {
        beep();
        return;
    }
    snprintf(chooser->selected,
             sizeof chooser->selected,
             "%.*s",
             (int)sizeof chooser->selected - 1,
             full);
    chooser->result = JFileChooser_APPROVE_OPTION;
    jframe_set_visible(chooser->dlg, false);
}

static void fc_list_action(ActionEvent *e, void *data) {
    (void)e;
    JFileChooser *chooser = data;
    int i = jlist_get_selected_index(chooser->list);
    if (i < 0) {
        return;
    }
    const char *n = chooser->names.items[i];
    if (n[strlen(n) - 1] == '/') {
        char sub[PATH_MAX];
        snprintf(sub, sizeof sub, "%s", n);
        sub[strlen(sub) - 1] = 0;
        fc_chdir(chooser, sub);
    } else {
        fc_approve(chooser);
    }
}
static void fc_list_sel(ListSelectionEvent *e, void *data) {
    (void)e;
    JFileChooser *chooser = data;
    int i = jlist_get_selected_index(chooser->list);
    if (i < 0 || i >= chooser->names.n) {
        return;
    }
    const char *n = chooser->names.items[i];
    bool dir = n[strlen(n) - 1] == '/';
    if (!dir || chooser->mode != JFileChooser_FILES_ONLY) {
        char tmp[PATH_MAX];
        snprintf(tmp, sizeof tmp, "%s", n);
        if (dir) {
            tmp[strlen(tmp) - 1] = 0;
        }
        if (strcmp(tmp, "..") != 0) {
            jtextfield_set_text(chooser->name, tmp);
        }
    }
}
static void fc_name_enter(ActionEvent *e, void *data) {
    (void)e;
    fc_approve(data);
}
static void fc_ok(ActionEvent *e, void *data) {
    (void)e;
    fc_approve(data);
}
static void fc_cancel(ActionEvent *e, void *data) {
    (void)e;
    JFileChooser *chooser = data;
    chooser->result = JFileChooser_CANCEL_OPTION;
    jframe_set_visible(chooser->dlg, false);
}
static void fc_up(ActionEvent *e, void *data) {
    (void)e;
    fc_chdir(data, "..");
}
static void fc_home(ActionEvent *e, void *data) {
    (void)e;
    const char *h = getenv("HOME");
    fc_chdir(data, nsw_str_or(h, "/"));
}
static void fc_filter(ActionEvent *e, void *data) {
    (void)e;
    JFileChooser *chooser = data;
    int combo_index = jcombobox_get_selected_index(chooser->filter_combo);
    if (chooser->accept_all) {
        chooser->cur_filter = combo_index - 1; /* entry 0 is "All files" */
    } else {
        chooser->cur_filter = combo_index;
    }
    fc_reload(chooser);
}
static void fc_hidden(ItemEvent *e, void *data) {
    JFileChooser *chooser = data;
    chooser->hide_hidden = e->state_change != ItemEvent_SELECTED;
    fc_reload(chooser);
}

int jfilechooser_show_dialog(JFileChooser *chooser, void *parent, const char *approve) {
    JFrame *owner;
    if (parent) {
        owner = nsw_window_of(nsw_c(parent));
    } else {
        owner = NULL;
    }
    chooser->result = JFileChooser_CANCEL_OPTION;
    chooser->selected[0] = 0;
    chooser->dlg =
        jdialog_new(owner, nsw_str_or(chooser->title, default_action_text(chooser)), true);
    jframe_set_default_close_operation(chooser->dlg, JFrame_HIDE_ON_CLOSE);

    JPanel *north = jpanel_new_layout(borderlayout_new_gaps(1, 0));
    jcontainer_add_with_constraints(north, jlabel_new("Look in:"), BorderLayout_WEST);
    chooser->path_label = jlabel_new(chooser->cwd);
    jcomponent_set_font_style(chooser->path_label, Font_BOLD);
    jcontainer_add_with_constraints(north, chooser->path_label, BorderLayout_CENTER);
    JPanel *nav = jpanel_new_layout(flowlayout_new_full(FlowLayout_RIGHT, 1, 0));
    JButton *up = jbutton_new(nsw_glyph_str("↑", "^"));
    jcomponent_set_tool_tip_text(up, "Up one level");
    jbutton_add_action_listener(up, fc_up, chooser);
    JButton *home = jbutton_new("~");
    jcomponent_set_tool_tip_text(home, "Home folder");
    jbutton_add_action_listener(home, fc_home, chooser);
    jcontainer_add(nav, up);
    jcontainer_add(nav, home);
    jcontainer_add_with_constraints(north, nav, BorderLayout_EAST);

    chooser->list = jlist_new(NULL); /* the JList owns its model */
    chooser->model = jlist_get_model(chooser->list);
    jlist_set_selection_mode(chooser->list, ListSelectionModel_SINGLE_SELECTION);
    jlist_set_visible_row_count(chooser->list, 14);
    jlist_set_fixed_cell_width(chooser->list, 56);
    jlist_add_action_listener(chooser->list, fc_list_action, chooser);
    jlist_add_list_selection_listener(chooser->list, fc_list_sel, chooser);
    JScrollPane *scroll_pane = jscrollpane_new(chooser->list);

    chooser->name = jtextfield_new(30);
    jtextfield_add_action_listener(chooser->name, fc_name_enter, chooser);
    if (chooser->preset_name) {
        jtextfield_set_text(chooser->name, chooser->preset_name);
    }
    int nf = chooser->filters.n;
    if (chooser->accept_all) {
        nf = nf + 1;
    }
    const char **descs = nsw_malloc(sizeof(char *) * (size_t)(nf + 1));
    int k = 0;
    if (chooser->accept_all) {
        descs[k] = "All files";
        k++;
    }
    for (int i = 0; i < chooser->filters.n; i++) {
        descs[k] = ((FileFilter *)chooser->filters.items[i])->desc;
        k++;
    }
    chooser->filter_combo = jcombobox_new_items(descs, nf);
    free(descs);
    jcombobox_set_selected_index(chooser->filter_combo, filter_combo_index(chooser));
    jcombobox_add_action_listener(chooser->filter_combo, fc_filter, chooser);
    chooser->hidden_cb = jcheckbox_new_selected("Show hidden", !chooser->hide_hidden);
    jcheckbox_add_item_listener(chooser->hidden_cb, fc_hidden, chooser);

    JPanel *form = jpanel_new_layout(gridbaglayout_new());
    jcomponent_set_border(form, borderfactory_create_empty_border(0, 1, 0, 1));
    GridBagConstraints gl = gridbagconstraints_default();
    GridBagConstraints gf = gridbagconstraints_default();
    gl.anchor = GridBagConstraints_EAST;
    gl.insets.right = 1;
    gf.fill = GridBagConstraints_HORIZONTAL;
    gf.weightx = 1;
    gf.gridwidth = GridBagConstraints_REMAINDER;
    JLabel *label = jlabel_new_align("Name:", SwingConstants_RIGHT);
    jlabel_set_label_for(label, chooser->name);
    jlabel_set_displayed_mnemonic(label, 'N');
    jcontainer_add_with_constraints(form, label, &gl);
    jcontainer_add_with_constraints(form, chooser->name, &gf);
    jcontainer_add_with_constraints(form, jlabel_new_align("Type:", SwingConstants_RIGHT), &gl);
    jcontainer_add_with_constraints(form, chooser->filter_combo, &gf);
    JPanel *btns = jpanel_new_layout(flowlayout_new_full(FlowLayout_RIGHT, 2, 0));
    JButton *ok = jbutton_new(nsw_str_or(approve, default_action_text(chooser)));
    jbutton_add_action_listener(ok, fc_ok, chooser);
    JButton *cancel = jbutton_new("Cancel");
    jbutton_add_action_listener(cancel, fc_cancel, chooser);
    jcontainer_add(btns, chooser->hidden_cb);
    jcontainer_add(btns, ok);
    jcontainer_add(btns, cancel);
    JPanel *south = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(south, form, BorderLayout_CENTER);
    jcontainer_add_with_constraints(south, btns, BorderLayout_SOUTH);

    jframe_add_with_constraints(chooser->dlg, north, BorderLayout_NORTH);
    jframe_add_with_constraints(chooser->dlg, scroll_pane, BorderLayout_CENTER);
    jframe_add_with_constraints(chooser->dlg, south, BorderLayout_SOUTH);
    fc_reload(chooser);
    jframe_pack(chooser->dlg);
    if (chooser->save) {
        chooser->dlg->focus_owner = (JComponent *)chooser->name;
    } else {
        chooser->dlg->focus_owner = (JComponent *)chooser->list;
    }
    jframe_set_visible(chooser->dlg, true);
    jframe_dispose(chooser->dlg);
    chooser->dlg = NULL;
    chooser->model = NULL;
    nsw_list_free_all(&chooser->names);
    return chooser->result;
}
int jfilechooser_show_open_dialog(JFileChooser *chooser, void *parent) {
    chooser->save = false;
    return jfilechooser_show_dialog(chooser, parent, NULL);
}
int jfilechooser_show_save_dialog(JFileChooser *chooser, void *parent) {
    chooser->save = true;
    return jfilechooser_show_dialog(chooser, parent, NULL);
}

/* ======================= JColorChooser ======================= */
typedef struct {
    JDialog *dlg;
    Color color;
    bool ok;
    JLabel *preview;
} ColorState;
static const char *g_color_names[16] = {"Black",
                                        "Red",
                                        "Green",
                                        "Yellow",
                                        "Blue",
                                        "Magenta",
                                        "Cyan",
                                        "Light gray",
                                        "Gray",
                                        "Light red",
                                        "Light green",
                                        "Light yellow",
                                        "Light blue",
                                        "Light magenta",
                                        "Light cyan",
                                        "White"};
static void color_pick(ActionEvent *e, void *data) {
    ColorState *state = data;
    state->color = atoi(abstractbutton_get_action_command(e->source));
    char buf[64];
    snprintf(buf, sizeof buf, "  Preview: %s  ", g_color_names[state->color]);
    jlabel_set_text(state->preview, buf);
    jcomponent_set_background(state->preview, state->color);
    bool dark =
        state->color == Color_BLACK || state->color == Color_BLUE || state->color == Color_GRAY;
    if (dark) {
        jcomponent_set_foreground(state->preview, Color_BRIGHT_WHITE);
    } else {
        jcomponent_set_foreground(state->preview, Color_BLACK);
    }
}
static void color_ok(ActionEvent *e, void *data) {
    (void)e;
    ColorState *state = data;
    state->ok = true;
    jframe_set_visible(state->dlg, false);
}
static void color_cancel(ActionEvent *e, void *data) {
    (void)e;
    ColorState *state = data;
    jframe_set_visible(state->dlg, false);
}

Color jcolorchooser_show_dialog(void *parent, const char *title, Color initial) {
    ColorState state = {0};
    state.color = Color_WHITE;
    if (initial >= 0 && initial < 16) {
        state.color = initial;
    }
    JFrame *owner;
    if (parent) {
        owner = nsw_window_of(nsw_c(parent));
    } else {
        owner = NULL;
    }
    state.dlg = jdialog_new(owner, nsw_str_or(title, "Choose a color"), true);
    JPanel *grid = jpanel_new_layout(gridlayout_new_gaps(2, 8, 1, 0));
    jcomponent_set_border(grid, borderfactory_create_titled_border("Colors"));
    ButtonGroup *group = buttongroup_new();
    JToggleButton *init = NULL;
    for (int i = 0; i < 16; i++) {
        JToggleButton *b = jtogglebutton_new("    ");
        jcomponent_set_background(b, i);
        jcomponent_set_tool_tip_text(b, g_color_names[i]);
        char cmd[16];
        snprintf(cmd, sizeof cmd, "%d", i);
        jtogglebutton_set_action_command(b, cmd);
        jtogglebutton_add_action_listener(b, color_pick, &state);
        buttongroup_add(group, b);
        jcontainer_add(grid, b);
        if (i == state.color) {
            init = b;
        }
    }
    state.preview = jlabel_new_align("", SwingConstants_CENTER);
    jcomponent_set_opaque(state.preview, true);
    jcomponent_set_preferred_size(state.preview, 30, 3);
    JPanel *btns = jpanel_new_layout(flowlayout_new_full(FlowLayout_CENTER, 2, 0));
    JButton *ok = jbutton_new("OK");
    jbutton_add_action_listener(ok, color_ok, &state);
    JButton *cancel = jbutton_new("Cancel");
    jbutton_add_action_listener(cancel, color_cancel, &state);
    jcontainer_add(btns, ok);
    jcontainer_add(btns, cancel);
    jframe_add_with_constraints(state.dlg, grid, BorderLayout_NORTH);
    jframe_add_with_constraints(state.dlg, state.preview, BorderLayout_CENTER);
    jframe_add_with_constraints(state.dlg, btns, BorderLayout_SOUTH);
    jframe_set_default_button(state.dlg, ok);
    if (init) {
        abstractbutton_do_click(init);
        state.dlg->focus_owner = (JComponent *)init;
    }
    jframe_pack(state.dlg);
    jframe_set_visible(state.dlg, true);
    jframe_dispose(state.dlg);
    buttongroup_free(group);
    if (state.ok) {
        return state.color;
    } else {
        return Color_INHERIT;
    }
}
