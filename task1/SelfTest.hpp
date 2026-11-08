// SelfTest.hpp
// Purpose: minimal self-test framework (run the exe with --selftest; exit code 0 = all pass).
#pragma once

#define T1_CHECK(cond) ::task1::recordCheck(static_cast<bool>(cond), #cond, __FILE__, __LINE__, nullptr)
namespace task1 {

// Records one check. Params: passed - result of the condition; expr - its text; file/line - location;
// msg - optional extra text (may be nullptr). Prints "FAIL file:line expr" when passed is false.
void recordCheck(bool passed, const char* expr, const char* file, int line, const char* msg);

// Starts a named group of checks (printed as a heading). Params: name - suite title.
void beginSuite(const char* name);

// Runs every registered suite and prints a summary. Returns: 0 if all checks pass, 1 otherwise.
// reportLeaks = true (the --selftest run) also prints the MSVC debug-heap leak report at the end; the menu
// passes false because the running program legitimately still holds its own data.
// stress = true (--selftest --stress) adds the "Stress" suite: 5,000 parcels, timing, and a 20,000-step fuzz run.
int runSelfTests(bool reportLeaks = true, bool stress = false);

}  // namespace task1
#define T1_CHECK_MSG(cond, msg) ::task1::recordCheck(static_cast<bool>(cond), #cond, __FILE__, __LINE__, (msg))
