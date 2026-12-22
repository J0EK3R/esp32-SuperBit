/*
 * test_main.cpp - runs every registered host test and reports the totals.
 */
#include "test_main.h"

#include <cstring>

#include "Arduino.h"

std::vector<TestCase>& testRegistry() {
  static std::vector<TestCase> tests;  // function-local: safe static init order
  return tests;
}

int g_checks = 0;
int g_failures = 0;

int main(int argc, char** argv) {
  int failedTests = 0;
  int run = 0;
  for (const TestCase& t : testRegistry()) {
    // Optional filter: ./run <substring> runs only matching tests.
    if (argc > 1 && std::strstr(t.name, argv[1]) == nullptr) continue;
    fake::reset();
    int before = g_failures;
    t.fn();
    run++;
    if (g_failures != before) {
      failedTests++;
      std::printf("[FAILED] %s\n", t.name);
    }
  }
  std::printf("%d tests, %d checks, %d failed tests, %d failed checks\n", run, g_checks,
              failedTests, g_failures);
  return g_failures == 0 ? 0 : 1;
}
