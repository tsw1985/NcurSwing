/* JTree with DefaultMutableTreeNode + DefaultTreeModel (add/delete/rename)
 * and a JTree with a custom TreeModel that browses the file system on the fly. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <nswing.h>

typedef struct {
    JTree *tree;
    JTree *fs;
    DefaultTreeModel *model;
    JLabel *status;
} App;

/* ---------- tree built from nodes ---------- */
static void on_select(TreeSelectionEvent *e, void *d) {
    App *a = d;
    char buf[200];
    DefaultMutableTreeNode *n = e->new_node;
    if (n) {
        snprintf(buf,
                 sizeof buf,
                 "Selected: %s (level %d, %d children)",
                 defaultmutabletreenode_to_string(n),
                 defaultmutabletreenode_get_level(n),
                 defaultmutabletreenode_get_child_count(n));
    } else {
        snprintf(buf, sizeof buf, "Nothing selected");
    }
    jlabel_set_text(a->status, buf);
}
static void on_expand(TreeExpansionEvent *e, void *d) {
    (void)e;
    (void)d;
}
static void on_action(ActionEvent *e, void *d) {
    App *a = d;
    char buf[200];
    snprintf(buf, sizeof buf, "Action (Enter/double click) on \"%s\"", e->action_command);
    jlabel_set_text(a->status, buf);
}
static void on_add(ActionEvent *e, void *d) {
    App *a = d;
    DefaultMutableTreeNode *p = jtree_get_selected_node(a->tree);
    if (!p) {
        p = treemodel_get_root(a->model);
    }
    char *name = joptionpane_show_input_dialog(a->tree, "Name of the new node:", "Add", "New");
    if (!name) {
        return;
    }
    DefaultMutableTreeNode *n = defaultmutabletreenode_new(name);
    free(name);
    defaulttreemodel_insert_node_into(a->model, n, p, defaultmutabletreenode_get_child_count(p));
    jtree_expand_node(a->tree, p);
    jtree_set_selected_node(a->tree, n);
    jcomponent_request_focus(a->tree);
}
static void on_delete(ActionEvent *e, void *d) {
    App *a = d;
    DefaultMutableTreeNode *n = jtree_get_selected_node(a->tree);
    if (!n || !defaultmutabletreenode_get_parent(n)) {
        return; /* never the root */
    }
    defaulttreemodel_remove_node_from_parent(a->model, n);
    defaultmutabletreenode_free(n);
    jcomponent_request_focus(a->tree);
}
static void on_rename(ActionEvent *e, void *d) {
    App *a = d;
    DefaultMutableTreeNode *n = jtree_get_selected_node(a->tree);
    if (!n) {
        return;
    }
    char *s = joptionpane_show_input_dialog(a->tree,
                                            "New name:",
                                            "Rename",
                                            defaultmutabletreenode_to_string(n));
    if (s) {
        defaultmutabletreenode_set_text(n, s);
        defaulttreemodel_node_changed(a->model, n);
        free(s);
    }
    jcomponent_request_focus(a->tree);
}
static void on_expand_all(ActionEvent *e, void *d) {
    jtree_expand_all(((App *)d)->tree);
}

static DefaultMutableTreeNode *node(DefaultMutableTreeNode *p, const char *t) {
    DefaultMutableTreeNode *n = defaultmutabletreenode_new(t);
    if (p) {
        defaultmutabletreenode_add(p, n);
    }
    return n;
}

/* ---------- custom TreeModel: the file system (lazy) ---------- */
typedef struct FsNode {
    char *path;
    char *name;
    bool dir;
    bool loaded;
    int n;
    struct FsNode **kids;
} FsNode;
static FsNode *fs_new(const char *path, const char *name) {
    FsNode *f = calloc(1, sizeof *f);
    f->path = strdup(path);
    f->name = strdup(name);
    struct stat st;
    f->dir = stat(path, &st) == 0 && S_ISDIR(st.st_mode);
    return f;
}
static int cmp(const void *a, const void *b) {
    const FsNode *x = *(FsNode *const *)a;
    const FsNode *y = *(FsNode *const *)b;
    if (x->dir != y->dir) {
        if (x->dir) {
            return -1;
        } else {
            return 1;
        }
    }
    return strcmp(x->name, y->name);
}
static void fs_load(FsNode *f) {
    if (f->loaded) {
        return;
    }
    f->loaded = true;
    DIR *d = opendir(f->path);
    if (!d) {
        return;
    }
    while (true) {
        struct dirent *e = readdir(d);
        if (e == NULL) {
            break; /* no more entries */
        }
        if (e->d_name[0] == '.') {
            continue;
        }
        char p[4096];
        snprintf(p, sizeof p, "%s/%s", f->path, e->d_name);
        f->kids = realloc(f->kids, sizeof(FsNode *) * (size_t)(f->n + 1));
        f->kids[f->n] = fs_new(p, e->d_name);
        f->n++;
    }
    closedir(d);
    qsort(f->kids, (size_t)f->n, sizeof(FsNode *), cmp);
}
static void fs_free(FsNode *f) {
    for (int i = 0; i < f->n; i++) {
        fs_free(f->kids[i]);
    }
    free(f->kids);
    free(f->path);
    free(f->name);
    free(f);
}
static void *fs_root(void *d) {
    return d;
}
static int fs_count(void *d, void *n) {
    FsNode *f = n;
    if (!f->dir) {
        return 0;
    }
    fs_load(f);
    return f->n;
}
static void *fs_child(void *d, void *n, int i) {
    FsNode *f = n;
    fs_load(f);
    return f->kids[i];
}
static bool fs_leaf(void *d, void *n) {
    return !((FsNode *)n)->dir;
}
static const char *fs_str(void *d, void *n) {
    return ((FsNode *)n)->name;
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JTree");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    DefaultMutableTreeNode *root = node(NULL, "Company");
    DefaultMutableTreeNode *eng = node(root, "Engineering");
    DefaultMutableTreeNode *back = node(eng, "Backend");
    node(back, "Ann");
    node(back, "George");
    node(back, "Irene");
    DefaultMutableTreeNode *front = node(eng, "Frontend");
    node(front, "Helen");
    node(front, "Ivan");
    node(eng, "QA");
    DefaultMutableTreeNode *sales = node(root, "Sales");
    node(sales, "Louis");
    node(sales, "Ray");
    node(sales, "Alba");
    DefaultMutableTreeNode *mgmt = node(root, "Management");
    node(mgmt, "Carmen");
    node(mgmt, "Julia");
    a.model = defaulttreemodel_new(root);
    a.tree = jtree_new(a.model); /* the JTree now owns the model and its nodes */
    jtree_set_shows_root_handles(a.tree, true);
    jtree_expand_node(a.tree, eng);
    jtree_add_tree_selection_listener(a.tree, on_select, &a);
    jtree_add_tree_expansion_listener(a.tree, on_expand, &a);
    jtree_add_action_listener(a.tree, on_action, &a);
    JScrollPane *sp1 = jscrollpane_new(a.tree);
    jcomponent_set_border(sp1, borderfactory_create_titled_border("DefaultTreeModel"));

    char cwd[4096];
    if (!getcwd(cwd, sizeof cwd)) {
        snprintf(cwd, sizeof cwd, ".");
    }
    FsNode *fsroot = fs_new(cwd, cwd);
    static const TreeModelFns fns = {
        .get_root = fs_root,
        .get_child_count = fs_count,
        .get_child = fs_child,
        .is_leaf = fs_leaf,
        .to_string = fs_str,
    };
    a.fs = jtree_new(treemodel_new_custom(&fns, fsroot));
    jtree_add_action_listener(a.fs, on_action, &a);
    JScrollPane *sp2 = jscrollpane_new(a.fs);
    jcomponent_set_border(sp2, borderfactory_create_titled_border("Custom TreeModel: files"));

    JSplitPane *split = jsplitpane_new(JSplitPane_HORIZONTAL_SPLIT, sp1, sp2);
    jsplitpane_set_divider_location_proportional(split, 0.5);
    jsplitpane_set_resize_weight(split, 0.5);
    jframe_add_with_constraints(f, split, BorderLayout_CENTER);

    JPanel *south = jpanel_new_layout(borderlayout_new());
    JPanel *btns = jpanel_new();
    JButton *b;
    b = jbutton_new("Add");
    jbutton_set_mnemonic(b, 'A');
    jbutton_add_action_listener(b, on_add, &a);
    jcontainer_add(btns, b);
    b = jbutton_new("Delete");
    jbutton_set_mnemonic(b, 'D');
    jbutton_add_action_listener(b, on_delete, &a);
    jcontainer_add(btns, b);
    b = jbutton_new("Rename");
    jbutton_set_mnemonic(b, 'R');
    jbutton_add_action_listener(b, on_rename, &a);
    jcontainer_add(btns, b);
    b = jbutton_new("Expand all");
    jbutton_set_mnemonic(b, 'E');
    jbutton_add_action_listener(b, on_expand_all, &a);
    jcontainer_add(btns, b);
    jcontainer_add_with_constraints(south, btns, BorderLayout_CENTER);
    a.status = jlabel_new(" Right/Left expand/collapse · Space toggles · type to search");
    jcontainer_add_with_constraints(south, a.status, BorderLayout_SOUTH);
    jframe_add_with_constraints(f, south, BorderLayout_SOUTH);

    jframe_set_size(f, 80, 24);
    jframe_set_extended_state(f, JFrame_MAXIMIZED_BOTH);
    jframe_set_visible(f, true);
    jcomponent_request_focus(a.tree);
    int r = nswing_main_loop();
    fs_free(fsroot);
    return r;
}
