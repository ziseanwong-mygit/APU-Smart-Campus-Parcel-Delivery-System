// InputHelper.hpp - the ONLY place that reads cin. Line-based (getline) so tests can redirect input; every read
// returns false at EOF, so callers treat it as cancel/exit and never loop forever.
#pragma once

#include <string>

#include "Result.hpp"
using namespace std;

namespace task1 {

// Prints the prompt, reads one line and trims it (also drops a trailing CR). False on EOF; out is then unchanged.
bool readLine(const string& prompt, string& out);

// Asks for a whole number between minV and maxV; re-prompts on bad input. False on EOF.
bool readMenuChoice(const string& prompt, int minV, int maxV, int& out);

// Asks a yes/no question (y, yes, n, no in any case). False on EOF.
bool confirm(const string& prompt, bool& yes);

// Asks for text until validator accepts it. With allowCancel the user can type x to give up (returns false, like EOF).
// out receives the trimmed text; the caller normalises it.
bool readValidated(const string& prompt, OpResult (*validator)(const string&),
                   string& out, bool allowCancel);

// Prints a "=== TITLE ===" heading.
void printHeader(const string& title);

}  // namespace task1
