/* Minimal test framework for NcurSwing (headless, see include/nswing_test.h). */
#ifndef NSW_CHECK_H
#define NSW_CHECK_H
#include <stdio.h>
#include <string.h>
#include <nswing.h>
#include <nswing_test.h>

static int g_checks;
static int g_failures;
static const char *g_test_name;

/* the text, or "(null)" for a NULL pointer (printf must never receive NULL) */
static inline const char *text_or_null(const char *text) {
    if (text == NULL) {
        return "(null)";
    }
    return text;
}

#define CHECK(cond)                                                                             \
    do {                                                                                        \
        g_checks++;                                                                             \
        if (!(cond)) {                                                                          \
            g_failures++;                                                                       \
            fprintf(stderr, "  FAIL %s:%d [%s]: %s\n", __FILE__, __LINE__, g_test_name, #cond); \
        }                                                                                       \
    } while (0)
#define CHECK_INT(a, b)                                             \
    do {                                                            \
        long _a = (long)(a);                                        \
        long _b = (long)(b);                                        \
        g_checks++;                                                 \
        if (_a != _b) {                                             \
            g_failures++;                                           \
            fprintf(stderr,                                         \
                    "  FAIL %s:%d [%s]: %s == %ld, expected %ld\n", \
                    __FILE__,                                       \
                    __LINE__,                                       \
                    g_test_name,                                    \
                    #a,                                             \
                    _a,                                             \
                    _b);                                            \
        }                                                           \
    } while (0)
#define CHECK_STR(a, b)                                                   \
    do {                                                                  \
        const char *_a = (a);                                             \
        const char *_b = (b);                                             \
        g_checks++;                                                       \
        if (!_a || !_b || strcmp(_a, _b) != 0) {                          \
            g_failures++;                                                 \
            fprintf(stderr,                                               \
                    "  FAIL %s:%d [%s]: %s == \"%s\", expected \"%s\"\n", \
                    __FILE__,                                             \
                    __LINE__,                                             \
                    g_test_name,                                          \
                    #a,                                                   \
                    text_or_null(_a),                                     \
                    text_or_null(_b));                                    \
        }                                                                 \
    } while (0)
#define CHECK_SCREEN(text)                                                 \
    do {                                                                   \
        g_checks++;                                                        \
        if (!nswtest_screen_contains(text)) {                              \
            g_failures++;                                                  \
            fprintf(stderr,                                                \
                    "  FAIL %s:%d [%s]: screen does not contain \"%s\"\n", \
                    __FILE__,                                              \
                    __LINE__,                                              \
                    g_test_name,                                           \
                    text);                                                 \
            nswtest_dump(stderr);                                          \
        }                                                                  \
    } while (0)

/* each test runs on a fresh 80x24 virtual screen */
static inline void run_test(const char *name, void (*test)(void)) {
    g_test_name = name;
    int failures_before = g_failures;
    nswtest_init(80, 24);
    test();
    nswtest_shutdown();
    if (g_failures == failures_before) {
        fprintf(stderr, "  %-40s ok\n", name);
    } else {
        fprintf(stderr, "  %-40s FAILED\n", name);
    }
}
#define RUN(fn) run_test(#fn, fn)

/* prints the summary; returns the exit code for main(): 0 = all passed */
static inline int test_report(const char *file) {
    fprintf(stderr, "%s: %d checks, %d failures\n", file, g_checks, g_failures);
    if (g_failures > 0) {
        return 1;
    }
    return 0;
}
#define TEST_REPORT() test_report(__FILE__)

/* a visible frame with the given content (BorderLayout CENTER) */
static inline JFrame *test_frame(void *content, int w, int h) {
    JFrame *f = jframe_new("Test");
    if (content) {
        jframe_add_with_constraints(f, content, BorderLayout_CENTER);
    }
    jframe_set_size(f, w, h);
    jframe_set_location(f, 0, 0);
    jframe_set_visible(f, true);
    nswtest_flush();
    return f;
}
#endif
