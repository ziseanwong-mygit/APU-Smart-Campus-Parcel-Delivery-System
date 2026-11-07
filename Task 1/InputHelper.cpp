// InputHelper.cpp
// Purpose: safe console input and simple ASCII layout helpers.

#include <iostream>

#include "InputHelper.hpp"
#include "StringUtil.hpp"
using namespace std;

namespace task1 {

namespace {
constexpr int LINE_WIDTH = 60;   // width of printLine()
}  // namespace

bool readLine(const string& prompt, string& out) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        return false;   // EOF or broken stream
    }
    out = trim(line);   // trim also drops the '\r' of Windows line endings
    return true;
}

bool readMenuChoice(const string& prompt, int minV, int maxV, int& out) {
    string line;
    while (readLine(prompt, line)) {
        int value = 0;
        if (parseInt(line, value) && value >= minV && value <= maxV) {
            out = value;
            return true;
        }
        cout << "Please enter a number from " << minV << " to " << maxV << ".\n";
    }
    return false;
}

bool confirm(const string& prompt, bool& yes) {
    string line;
    while (readLine(prompt + " (y/n): ", line)) {
        if (equalsIgnoreCase(line, "y") || equalsIgnoreCase(line, "yes")) {
            yes = true;
            return true;
        }
        if (equalsIgnoreCase(line, "n") || equalsIgnoreCase(line, "no")) {
            yes = false;
            return true;
        }
        cout << "Please answer y or n.\n";
    }
    return false;
}

bool readValidated(const string& prompt, OpResult (*validator)(const string&),
                   string& out, bool allowCancel) {
    string line;
    while (readLine(prompt, line)) {
        if (allowCancel && equalsIgnoreCase(line, "x")) {
            return false;   // user cancelled
        }
        const OpResult check = validator(line);
        if (check.ok) {
            out = line;
            return true;
        }
        cout << "  " << check.message << (allowCancel ? "  (type x to cancel)" : "") << "\n";
    }
    return false;
}

void printHeader(const string& title) {
    cout << "\n=== " << title << " ===\n";
}

void printLine() {
    cout << string(LINE_WIDTH, '-') << "\n";
}

}  // namespace task1
