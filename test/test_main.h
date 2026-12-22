/*
 * test_main.h - a tiny assert runner for the host tests (no framework needed).
 *
 *   TEST(name) { CHECK(cond); CHECK_EQ(a, b); }
 *
 * Every test is registered by a static object; test_main.cpp runs all of them,
 * calling fake::reset() first, and prints a summary. Exit code 0 = all passed.
 */
#ifndef SUPERBIT_TEST_MAIN_H
#define SUPERBIT_TEST_MAIN_H

#include <cstdio>
#include <vector>

/** Registry entry of one test case. */
struct TestCase {
  const char* name;
  void (*fn)();
};

/** The list of all registered tests (defined in test_main.cpp). */
std::vector<TestCase>& testRegistry();

/** Counters of the running test (defined in test_main.cpp). */
extern int g_checks;
extern int g_failures;

/** Registers a test function at static-initialisation time. */
struct TestRegistrar {
  TestRegistrar(const char* n, void (*f)()) { testRegistry().push_back({n, f}); }
};

#define TEST(name)                                  \
  static void test_##name();                        \
  static TestRegistrar registrar_##name(#name, test_##name); \
  static void test_##name()

/** Boolean check; a failure prints file:line and goes on. */
#define CHECK(cond)                                                       \
  do {                                                                    \
    g_checks++;                                                           \
    if (!(cond)) {                                                        \
      g_failures++;                                                       \
      std::printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
    }                                                                     \
  } while (0)

/** Equality check for integral values; prints both values on failure. */
#define CHECK_EQ(actual, expected)                                        \
  do {                                                                    \
    long long a_ = (long long)(actual), e_ = (long long)(expected);       \
    g_checks++;                                                           \
    if (a_ != e_) {                                                       \
      g_failures++;                                                       \
      std::printf("  FAIL %s:%d: %s == %s (got %lld, expected %lld)\n",   \
                  __FILE__, __LINE__, #actual, #expected, a_, e_);        \
    }                                                                     \
  } while (0)

#endif
