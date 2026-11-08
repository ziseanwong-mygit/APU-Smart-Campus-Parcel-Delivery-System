// Result.hpp
// Purpose: OpResult, the return type of every business operation (no exceptions for control flow).
#pragma once

#include <string>
using namespace std;

namespace task1 {

// Outcome of an operation: ok == true on success; message explains success or the reason for failure.
struct OpResult {
    bool ok;
    string message;

    // Builds a successful result. Params: m - optional info text. Returns: OpResult with ok = true.
    static OpResult success(const string& m = "") {
        return OpResult{true, m}; 
    }

    // Builds a failed result. Params: m - reason shown to the user. Returns: OpResult with ok = false.
    static OpResult fail(const string& m) { 
        return OpResult{false, m}; 
    }
};

// Adds the message of a failed result to `errors`, one problem per line. A successful result adds
// nothing. Used to collect ALL the problems of an input before reporting them.
inline void appendError(string& errors, const OpResult& result) {
    if (result.ok) {
        return;
    }
    if (!errors.empty()) {
        errors += "\n";
    }
    errors += result.message;
}

}  // namespace task1
