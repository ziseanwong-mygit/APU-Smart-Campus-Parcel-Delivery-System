// InputHelper.hpp
// Purpose: the ONLY place that reads from cin. Line-based (getline) so tests can feed
// a redirected input file. Every read function returns false when input ends (EOF) so callers
// can treat EOF as "cancel / exit" and never loop forever.
#pragma once

#include <string>

#include "Result.hpp"
using namespace std;

namespace task1 {

// Prints the prompt, reads one line, trims it (also removes a trailing CR from CRLF input).
// Returns: false on EOF or stream failure; out is then unchanged.
bool readLine(const string& prompt, string& out);

// Asks for a whole number between minV and maxV (inclusive); re-prompts on bad input.
// Returns: false on EOF.
bool readMenuChoice(const string& prompt, int minV, int maxV, int& out);

// Asks a yes/no question; accepts y, yes, n, no in any case; re-prompts otherwise.
// Returns: false on EOF; otherwise true with 'yes' set.
bool confirm(const string& prompt, bool& yes);

// Asks for text until 'validator' accepts it, printing the validator's message on each rejection.
// Cancel convention: when allowCancel is true the user can type x (or X) to give up; the function
// then returns false, exactly like EOF. 'out' receives the trimmed, validated text (not normalised -
// the caller applies normalizeParcelId / normalizeName).
bool readValidated(const string& prompt, OpResult (*validator)(const string&),
                   string& out, bool allowCancel);

// ASCII layout helpers: a "=== TITLE ===" heading and a 60-character "-----" separator line.
void printHeader(const string& title);
void printLine();

}  // namespace task1
