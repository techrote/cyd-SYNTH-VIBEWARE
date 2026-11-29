#include <stdlib.h>
#include <stdint.h>
#if defined(NDEBUG)
#error Assertions must not be disabled
#endif
/* Host stand-in for the SDK's nonreturning assertion sink. This checks the
 * actual pinned SDK macro, not target panic implementation or timing. */
__attribute__((noreturn)) void __assert_func(const char *, int, const char *, const char *);
#include <assert.h>
#ifndef __ASSERT_FUNC
#define __ASSERT_FUNC __func__ /* Host libc compatibility only. */
#endif
__attribute__((noreturn)) void __assert_func(const char *file, int line, const char *func, const char *expr) {
#if CONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_SILENT
    _Exit(!file && !line && !func && !expr ? 86 : 87);
#else
    _Exit(file && line > 0 && func && expr ? 86 : 87);
#endif
}
int main(int argc, char **argv) {
    (void)argv;
    volatile int n = 0;
    assert(++n == 1);
    if (n != 1) return 88;
    if (argc > 1) assert(++n == 3);
    return 0;
}
