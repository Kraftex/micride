#ifndef __TESTING_H__
#define __TESTING_H__

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "utils/macro_tricks.h"
#include "arena/arena.h"

/*
 * Testing options
 * */
#ifdef TESTING_HEX_FMT
#define UCHAR_FMT   "0x%02hhx"
#define USHORT_FMT  "0x%04hx"
#define UINT_FMT    "0x%08x"
#define ULONG_FMT   "0x%016lx"
#else
#define UCHAR_FMT   "%hhu"
#define USHORT_FMT  "%hu"
#define UINT_FMT    "%u"
#define ULONG_FMT   "%lu"
#endif

/*
 * Suite options
 * */
#define SUITE_REPORT        ((uint64_t)1 << 0)
#define SUITE_SILENCE       ((uint64_t)1 << 1)
#define SUITE_DISCARD       ((uint64_t)1 << 2)
#define SUITE_NO_NEED_BREAK ((uint64_t)1 << 3)
#define SUITE_SKIP_TESTS    ((uint64_t)1 << 4)
#define SUITE_END           ((uint64_t)1 << 63)

/*
 * Test options
 * */
#define TEST_ABORT_ON_FAIL    ((uint64_t)1 << 0)
#define TEST_ABORT_IF_TIMEOUT ((uint64_t)1 << 1)
#define TEST_DISCARD          ((uint64_t)1 << 2)
#define TEST_NEED_BREAK       ((uint64_t)1 << 3)
#define TEST_END              ((uint64_t)1 << 63)
#define has(options, option) (options & option)
#define has_option(test, option) has((test).options, option)
#define abort_testing(errno) do{ fflush(actual_test->output); exit(errno); } while(0)

/*
 * variables
 * */
typedef struct {
    uint32_t line; // Auto
    const char* name;
    uint64_t options;
    void (*set_up)(void);
    void (*tear_down)(void);
    FILE* output;
    uint64_t timeout; //ms
    uint32_t errors;
} TestConfig;
TestConfig* actual_test;

typedef struct {
    int argc;    // Auto
    char** argv; // Auto
    char** env;  // Auto
    char* name;
    uint64_t options;
    void (*set_up)(void);
    void (*tear_down)(void);
    FILE* test_output;
    uint32_t n_pass_tests;
    uint32_t n_skip_tests;
    uint32_t n_tests;
} SuiteConfig;
SuiteConfig* actual_suite;

//Optional test printf, can be suppress
#define oprintf(fmt, ...) do { if (!has_option(*actual_suite, SUITE_SILENCE)) tprintf(fmt, ##__VA_ARGS__); } while(0)
#define tprintf(fmt, ...) fprintf(actual_test->output, fmt, ##__VA_ARGS__)

SuiteConfig* start_suite ( SuiteConfig* config )
{
    actual_suite = config;
    // Set default values for some members
    config->n_pass_tests = 0;
    config->n_skip_tests = 0;
    config->n_tests = 0;
    if (!config->name || !config->name[0])
    {
        config->name = __FILE__;
    }
    printf("Starting suite: %s\n", config->name);
    if (has_option(*config, SUITE_DISCARD))
    {
        printf("Suite was discarded.\n\n");
        config->options |= SUITE_END;
        return config;
    }
    if (config->set_up)
    {
        config->set_up();
    }
    return config;
}

void end_suite ( SuiteConfig* config )
{
    printf("End suite with %d/%d (%.2f%%) passed tests.\n", config->n_pass_tests, config->n_tests, (double)config->n_pass_tests * 100/(config->n_tests? config->n_tests : 1));
    if (actual_suite->n_skip_tests)
        printf("%d tests were skipped.\n", actual_suite->n_skip_tests);
    config->options |= SUITE_END;
    if (config->tear_down)
    {
        config->tear_down();
    }
    printf("\n");
}

TestConfig* start_test ( TestConfig* config )
{
    actual_test = config;
    config->errors = 0;
    if (!config->name || !config->name[0])
    {
        config->name = "<Anonimous test>";
    }
    if (!config->output)
    {
        config->output = stdout;
    }
    printf("Starting test: %s (Line %d)\n", config->name, config->line);
    if (has_option(*config, TEST_DISCARD))
    {
        printf("Test was discarded.\n\n");
        actual_suite->n_skip_tests++;
        config->options |= TEST_END;
        return config;
    }
    if (config->set_up)
    {
        config->set_up();
    }
    return config;
}

void end_test ( TestConfig* config )
{
    printf("End test with %u errors.\n\n", config->errors);
    config->options |= TEST_END;
    if (config->tear_down)
    {
        config->tear_down();
    }
    actual_suite->n_tests++;
    if (!actual_test->errors)
    {
        actual_suite->n_pass_tests++;
        if (has_option(*config, TEST_ABORT_ON_FAIL))
        {
            actual_suite->options |= SUITE_SKIP_TESTS;
            printf("Abort suite");
        }
    }
}

// New macros
#define SUITE_MAIN_ARGS int argc, char* argv[], char* env[]
#define suite_main(...) int main ( SUITE_MAIN_ARGS ) { suite(__VA_ARGS__)
#define suite(...)                                                                                  \
for( SuiteConfig* suite_config = start_suite(&(SuiteConfig){argc, argv, .env = env, ##__VA_ARGS__});\
!has_option(*suite_config, SUITE_END);                                                              \
end_suite(suite_config) )
#define test(...)                                                                           \
for( TestConfig* test_config = start_test(&(TestConfig){ .line = __LINE__, ##__VA_ARGS__}); \
!has_option(*test_config, TEST_END);                                                        \
end_test(test_config) )

/*
 * miscellaneous
 * */
#define _def_cmp(x, y) (x == y)
#define _str_cmp(x, y) (strcmp(x, y) == 0)
#define _null_check(x) (x == NULL)
#define _nnull_check(x) (x != NULL)
#define _true_check(x) (x)
#define _false_check(x) !(x)
#define track(...) tprintf("Statement '%s' at %s:%d\n", #__VA_ARGS__, __FILE__, __LINE__); __VA_ARGS__

/*
 * assert_expr
 * */
#define _assert_expr(suffix, type, check, msg_exp)                                                              \
static void _assert_##suffix(type value, const char* expr_str, const char* message)                             \
{                                                                                                               \
    if (check(value)) return;                                                                                   \
    actual_test->errors++;                                                                                      \
    if (message) tprintf("Fail %s: %s\nExpression: %s\nExpected: " msg_exp "\n", __func__, expr_str, message);  \
    else tprintf("Fail %s\nExpression: %s\nExpected: " msg_exp "\n", __func__, expr_str);                       \
}
_assert_expr(null, const void*, _null_check, "To be NULL.")
_assert_expr(nnull, const void*, _nnull_check, "To be NOT NULL.")
_assert_expr(true, bool, _true_check, "To be true.")
_assert_expr(false, bool, _false_check, "To be false.")
#define assert_null(expr, message) _assert_null(expr, #expr, message)
#define assert_nnull(expr, message) _assert_nnull(expr, #expr, message)
#define assert_false(expr, message) _assert_false(expr, #expr, message)
#define assert_true(expr, message) _assert_true(expr, #expr, message)
#undef _assert_expr

/*
 * assert_equals
 * */
#define create_assert_equals(...) NFUNC(create_assert_equals, __VA_ARGS__)
#define create_assert_equals4(suffix, type, str, cmp) _create_assert_equals(suffix, type, str, cmp, true)
#define create_assert_equals5(suffix, type, str, cmp, need_free) _create_assert_equals(suffix, type, str, cmp, need_free)
#define _create_assert_equals(suffix, type, str, cmp, need_free)                                                                \
static void assert_equals_##suffix(type expected, type actual, const char* message)                                             \
{                                                                                                                               \
    if (cmp(expected, actual)) { return; }                                                                                      \
    actual_test->errors++;                                                                                                      \
    char* expected_str = str(expected);                                                                                         \
    char* actual_str = str(actual);                                                                                             \
    if (message) tprintf("Fail %s: %s\nExpected value: %s\n  Actual value: %s\n", __func__, message, expected_str, actual_str); \
    else tprintf("Fail %s\nExpected value: %s\n  Actual value: %s\n", __func__, expected_str, actual_str);                      \
    if (need_free) free(expected_str);                                                                                          \
    if (need_free) free(actual_str);                                                                                            \
}
#define _assert_equals(suffix, type, fmt, cmp)                                                                                      \
static void assert_equals_##suffix(type expected, type actual, const char* message)                                                 \
{                                                                                                                                   \
    if (cmp(expected, actual)) return;                                                                                              \
    actual_test->errors++;                                                                                                          \
    if (message) tprintf("Fail %s: %s\nExpected value: " fmt "\n  Actual value: " fmt "\n", __func__, message, expected, actual);   \
    else tprintf("Fail %s\nExpected value: " fmt "\n  Actual value: " fmt "\n", __func__, expected, actual);                        \
}

#ifndef CUSTOM_ASSERT_EQUALS
#define _CUSTOM_ASSERT_EQUALS 
#else
#define _CUSTOM_ASSERT_EQUALS CUSTOM_ASSERT_EQUALS,
#endif

#define assert_equals(expected, actual, message)\
    _Generic((expected),                        \
        char: assert_equals_char,               \
        unsigned char: assert_equals_uchar,     \
        short: assert_equals_short,             \
        unsigned short: assert_equals_ushort,   \
        int: assert_equals_int,                 \
        unsigned int: assert_equals_uint,       \
        long: assert_equals_long,               \
        unsigned long: assert_equals_ulong,     \
        float: assert_equals_float,             \
        double: assert_equals_double,           \
        char*: assert_equals_str,               \
        _CUSTOM_ASSERT_EQUALS                   \
        void*: assert_equals_ptr                \
    )(expected, actual, message)
_assert_equals(char, const char, "%c", _def_cmp)
_assert_equals(uchar, const unsigned char, UCHAR_FMT, _def_cmp)
_assert_equals(short, const short, "%hd", _def_cmp)
_assert_equals(ushort, const unsigned short, USHORT_FMT, _def_cmp)
_assert_equals(int, const int, "%d", _def_cmp)
_assert_equals(uint, const unsigned int, UINT_FMT, _def_cmp)
_assert_equals(long, const long, "%ld", _def_cmp)
_assert_equals(ulong, const unsigned long, ULONG_FMT, _def_cmp)
_assert_equals(float, const float, "%f", _def_cmp)
_assert_equals(double, const double, "%lf", _def_cmp)
_assert_equals(str, const char*, "%s", _str_cmp)
_assert_equals(ptr, const void*, "%p", _def_cmp)
#undef _assert_equals

/*
 * assert_nequals
 * */
#define create_assert_nequals(...) NFUNC(create_assert_equals, __VA_ARGS__)
#define create_assert_nequals4(suffix, type, str, cmp) _create_assert_equals(suffix, type, str, cmp, true)
#define create_assert_nequals5(suffix, type, str, cmp, need_free) _create_assert_equals(suffix, type, str, cmp, need_free)
#define _create_assert_nequals(suffix, type, str, cmp, need_free)                                       \
static void assert_nequals_##suffix(type unexpected, type actual, const char* message)                  \
{                                                                                                       \
    if (!cmp(unexpected, actual)) return;                                                               \
    actual_test->errors++;                                                                              \
    char* unexpected_str = str(unexpected);                                                             \
    if (message) tprintf("Fail %s: %s\nNot expected value: %s\n", __func__, message, unexpected_str);   \
    else tprintf("Fail %s\nNot expected value: %s\n", __func__, unexpected_str);                        \
    if (need_free) free(unexpected_str);                                                                \
}
#define _assert_nequals(suffix, type, fmt, cmp)                                                         \
static void assert_nequals_##suffix(type unexpected, type actual, const char* message)                  \
{                                                                                                       \
    if (!cmp(unexpected, actual)) return;                                                               \
    actual_test->errors++;                                                                              \
    if (message) tprintf("Fail %s: %s\nNot expected value: " fmt "\n", __func__, message, unexpected);  \
    else tprintf("Fail %s\nNot expected value: " fmt "\n", __func__, unexpected);                       \
}

#ifndef CUSTOM_ASSERT_NEQUALS
#define _CUSTOM_ASSERT_NEQUALS 
#else
#define _CUSTOM_ASSERT_NEQUALS CUSTOM_ASSERT_NEQUALS,
#endif

#define assert_nequals(unexpected, actual, message) \
    _Generic((unexpected),                          \
        char: assert_nequals_char,                  \
        unsigned char: assert_nequals_uchar,        \
        short: assert_nequals_short,                \
        unsigned short: assert_nequals_ushort,      \
        int: assert_nequals_int,                    \
        unsigned int: assert_nequals_uint,          \
        long: assert_nequals_long,                  \
        unsigned long: assert_nequals_ulong,        \
        float: assert_nequals_float,                \
        double: assert_nequals_double,              \
        char*: assert_nequals_str,                  \
        _CUSTOM_ASSERT_EQUALS                       \
        void*: assert_nequals_ptr                   \
    )(unexpected, actual, message)
_assert_nequals(char, const char, "%c", _def_cmp)
_assert_nequals(uchar, const unsigned char, UCHAR_FMT, _def_cmp)
_assert_nequals(short, const short, "%hd", _def_cmp)
_assert_nequals(ushort, const unsigned short, USHORT_FMT, _def_cmp)
_assert_nequals(int, const int, "%d", _def_cmp)
_assert_nequals(uint, const unsigned int, UINT_FMT, _def_cmp)
_assert_nequals(long, const long, "%ld", _def_cmp)
_assert_nequals(ulong, const unsigned long, ULONG_FMT, _def_cmp)
_assert_nequals(float, const float, "%f", _def_cmp)
_assert_nequals(double, const double, "%lf", _def_cmp)
_assert_nequals(str, const char*, "%s", _str_cmp)
_assert_nequals(ptr, const void*, "%p", _def_cmp)
#undef _assert_nequals

/*
 * assert_equals_array
 * */
#define create_assert_array_equals(...) NFUNC(create_assert_equals, __VA_ARGS__)
#define create_assert_array_equals4(suffix, type, str, cmp) _create_assert_equals(suffix, type, str, cmp, true)
#define create_assert_array_equals5(suffix, type, str, cmp, need_free) _create_assert_equals(suffix, type, str, cmp, need_free)
#define _create_assert_array_equals(suffix, type, str, cmp, need_free)                                                                                      \
static void assert_array_equals_##suffix(size_t size, type* expected, type* actual, const char* message)                                                    \
{                                                                                                                                                           \
    type* iter_exp = expected;                                                                                                                              \
    type* iter_act = actual;                                                                                                                                \
    for (size_t i = 0; i < size; i++)                                                                                                                       \
    {                                                                                                                                                       \
        if (!(cmp(*iter_exp, *iter_act)))                                                                                                                   \
        {                                                                                                                                                   \
            actual_test->errors++;                                                                                                                          \
            char* expected_str = str(*iter_exp);                                                                                                            \
            char* actual_str = str(*iter_act);                                                                                                              \
            if (message) tprintf("Fail %s: %s\nAt index[%ld]\nExpected value: %s\n  Actual value: %s\n", __func__, message, i, expected_str, actual_str);   \
            else tprintf("Fail %s\nAt index[%ld]\nExpected value: %s\n  Actual value: %s\n", __func__, i, expected_str, actual_str);                        \
            if (need_free) free(expected_str);                                                                                                              \
            if (need_free) free(actual_str);                                                                                                                \
            if (!has_option(*actual_suite, SUITE_NO_NEED_BREAK) || has_option(*actual_test, TEST_NEED_BREAK)) break;                                          \
        }                                                                                                                                                   \
        iter_exp++;                                                                                                                                         \
        iter_act++;                                                                                                                                         \
    }                                                                                                                                                       \
}
#define _assert_array_equals(suffix, type, fmt, cmp)                                                                                                            \
static void assert_array_equals_##suffix(size_t size, type* expected, type* actual, const char* message)                                                        \
{                                                                                                                                                               \
    type* iter_exp = expected;                                                                                                                                  \
    type* iter_act = actual;                                                                                                                                    \
    for (size_t i = 0; i < size; i++)                                                                                                                           \
    {                                                                                                                                                           \
        if (!(cmp(*iter_exp, *iter_act)))                                                                                                                       \
        {                                                                                                                                                       \
            actual_test->errors++;                                                                                                                              \
            if (message) tprintf("Fail %s: %s\nAt index[%ld]\nExpected value: " fmt "\n  Actual value: " fmt "\n", __func__, message, i, *iter_exp, *iter_act); \
            else tprintf("Fail %s\nAt index[%ld]\nExpected value: " fmt "\n  Actual value: " fmt "\n", __func__, i, *iter_exp, *iter_act);                      \
            if (!has_option(*actual_suite, SUITE_NO_NEED_BREAK) || has_option(*actual_test, TEST_NEED_BREAK)) break;                                            \
        }                                                                                                                                                       \
        iter_exp++;                                                                                                                                             \
        iter_act++;                                                                                                                                             \
    }                                                                                                                                                           \
}

#ifndef CUSTOM_ASSERT_ARRAY_EQUALS
#define _CUSTOM_ASSERT_ARRAY_EQUALS 
#else
#define _CUSTOM_ASSERT_ARRAY_EQUALS CUSTOM_ASSERT_ARRAY_EQUALS,
#endif

#define assert_array_equals(size, expected, actual, message)\
    _Generic(*(expected),                                   \
        char: assert_array_equals_char,                     \
        unsigned char: assert_array_equals_uchar,           \
        short: assert_array_equals_short,                   \
        unsigned short: assert_array_equals_ushort,         \
        int: assert_array_equals_int,                       \
        unsigned int: assert_array_equals_uint,             \
        long: assert_array_equals_long,                     \
        unsigned long: assert_array_equals_ulong,           \
        float: assert_array_equals_float,                   \
        double: assert_array_equals_double,                 \
        char*: assert_array_equals_str,                     \
        _CUSTOM_ASSERT_ARRAY_EQUALS                         \
        void*: assert_array_equals_ptr                      \
    )(size, expected, actual, message)
_assert_array_equals(char, const char, "%c", _def_cmp)
_assert_array_equals(uchar, const unsigned char, UCHAR_FMT, _def_cmp)
_assert_array_equals(short, const short, "%hd", _def_cmp)
_assert_array_equals(ushort, const unsigned short, USHORT_FMT, _def_cmp)
_assert_array_equals(int, const int, "%d", _def_cmp)
_assert_array_equals(uint, const unsigned int, UINT_FMT, _def_cmp)
_assert_array_equals(long, const long, "%ld", _def_cmp)
_assert_array_equals(ulong, const unsigned long, ULONG_FMT, _def_cmp)
_assert_array_equals(float, const float, "%f", _def_cmp)
_assert_array_equals(double, const double, "%lf", _def_cmp)
_assert_array_equals(str, const char*, "%s", _str_cmp)
_assert_array_equals(ptr, const void*, "%p", _def_cmp)
#define assert_array_lit_equals(expected, actual, message) assert_array_equals(sizeof(expected)/sizeof(*expected), expected, actual, message)

/*
 * assert_nequals_array
 * */
#define create_assert_array_nequals(...) NFUNC(create_assert_equals, __VA_ARGS__)
#define create_assert_array_nequals4(suffix, type, str, cmp) _create_assert_equals(suffix, type, str, cmp, true)
#define create_assert_array_nequals5(suffix, type, str, cmp, need_free) _create_assert_equals(suffix, type, str, cmp, need_free)
#define _create_assert_array_nequals(suffix, type, str, cmp, need_free)                                                         \
static void assert_array_nequals_##suffix(size_t size, type* unexpected, type* actual, const char* message)                     \
{                                                                                                                               \
    type* iter_exp = unexpected;                                                                                                \
    type* iter_act = actual;                                                                                                    \
    for (size_t i = 0; i < size; i++)                                                                                           \
    {                                                                                                                           \
        if (!(cmp(*iter_exp, *iter_act)))                                                                                       \
        {                                                                                                                       \
            actual_test->errors++;                                                                                              \
            char* unexpected_str = str(*iter_exp);                                                                              \
            if (message) tprintf("Fail %s: %s\nAt index[%ld]\nNot expected value: %s\n", __func__, message, i, unexpected_str); \
            else tprintf("Fail %s\nAt index[%ld]\nNot expected value: %s\n", __func__, i, unexpected_str);                      \
            if (need_free) free(unexpected_str);                                                                                \
            if (!has_option(*actual_suite, SUITE_NO_NEED_BREAK) || has_option(*actual_test, TEST_NEED_BREAK)) break;            \
        }                                                                                                                       \
        iter_exp++;                                                                                                             \
        iter_act++;                                                                                                             \
    }                                                                                                                           \
}
#define _assert_array_nequals(suffix, type, fmt, cmp)                                                                               \
static void assert_array_nequals_##suffix(size_t size, type* unexpected, type* actual, const char* message)                         \
{                                                                                                                                   \
    type* iter_uexp = unexpected;                                                                                                   \
    type* iter_act = actual;                                                                                                        \
    for (size_t i = 0; i < size; i++)                                                                                               \
    {                                                                                                                               \
        if (!(cmp(*iter_uexp, *iter_act)))                                                                                          \
        {                                                                                                                           \
            actual_test->errors++;                                                                                                  \
            if (message) tprintf("Fail %s: %s\nAt index[%ld]\nNot expected value: " fmt "\n", __func__, message, i, *iter_uexp);    \
            else tprintf("Fail %s\nAt index[%ld]\nNot expected value: " fmt "\n", __func__, i, *iter_uexp);                         \
            if (!has_option(*actual_suite, SUITE_NO_NEED_BREAK) || has_option(*actual_test, TEST_NEED_BREAK)) break;                  \
        }                                                                                                                           \
        iter_uexp++;                                                                                                                \
        iter_act++;                                                                                                                 \
    }                                                                                                                               \
}

#ifndef CUSTOM_ASSERT_ARRAY_NEQUALS
#define _CUSTOM_ASSERT_ARRAY_NEQUALS 
#else
#define _CUSTOM_ASSERT_ARRAY_NEQUALS CUSTOM_ASSERT_ARRAY_NEQUALS,
#endif

#define assert_array_nequals(size, unexpected, actual, message) \
    _Generic(*(unexpected),                                     \
        char: assert_array_nequals_char,                        \
        unsigned char: assert_array_nequals_uchar,              \
        short: assert_array_nequals_short,                      \
        unsigned short: assert_array_nequals_ushort,            \
        int: assert_array_nequals_int,                          \
        unsigned int: assert_array_nequals_uint,                \
        long: assert_array_nequals_long,                        \
        unsigned long: assert_array_nequals_ulong,              \
        float: assert_array_nequals_float,                      \
        double: assert_array_nequals_double,                    \
        char*: assert_array_nequals_str,                        \
        _CUSTOM_ASSERT_ARRAY_EQUALS                             \
        void*: assert_array_nequals_ptr                         \
    )(size, unexpected, actual, message)
_assert_array_nequals(char, const char, "%c", _def_cmp)
_assert_array_nequals(uchar, const unsigned char, UCHAR_FMT, _def_cmp)
_assert_array_nequals(short, const short, "%hd", _def_cmp)
_assert_array_nequals(ushort, const unsigned short, USHORT_FMT, _def_cmp)
_assert_array_nequals(int, const int, "%d", _def_cmp)
_assert_array_nequals(uint, const unsigned int, UINT_FMT, _def_cmp)
_assert_array_nequals(long, const long, "%ld", _def_cmp)
_assert_array_nequals(ulong, const unsigned long, ULONG_FMT, _def_cmp)
_assert_array_nequals(float, const float, "%f", _def_cmp)
_assert_array_nequals(double, const double, "%lf", _def_cmp)
_assert_array_nequals(str, const char*, "%s", _str_cmp)
_assert_array_nequals(ptr, const void*, "%p", _def_cmp)
#define assert_array_lit_nequals(unexpected, actual, message) assert_array_nequals(sizeof(unexpected)/sizeof(*unexpected), unexpected, actual, message)

#define fail(message) do { if(message) tprintf("Fail: %s\n", message); else tprintf("Fail\n"); } while(0)

#undef _def_cmp
#undef _str_cmp
#undef _null_check
#undef _nnull_check
#undef _true_check
#undef _false_check
#undef UCHAR_FMT
#undef USHORT_FMT
#undef UINT_FMT
#undef ULONG_FMT

#endif/*__TESTING_H__*/
