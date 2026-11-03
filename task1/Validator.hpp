// Validator.hpp
// Purpose: one validation function per parcel field (DESIGN.md section 2). Each returns an OpResult
// with a specific message. Convention: blank input => message starts "Missing information: ...",
// present-but-wrong input => message starts "Invalid ...", so the two cases can be told apart.
// All functions take only the text, so they fit InputHelper::readValidated. Pure, no I/O.
#pragma once

#include <string>

#include "Result.hpp"
using namespace std;

namespace task1 {

// Cleaning applied before storing a value.
string normalizeParcelId(const string& s);   // trim + upper-case
string normalizeName(const string& s);       // trim + collapse inner spaces

// Blank/whitespace-only value => fail("Missing information: <fieldLabel> is required"), else success.
OpResult validateRequired(const string& fieldLabel, const string& value);

OpResult validateParcelId(const string& value);       // P + 6 digits + 2 letters (lower case accepted)
OpResult validateRecipientId(const string& value);    // R + 6 digits (lower case accepted)
OpResult validateRecipientName(const string& value);  // 2-50 chars, letters and space ' - . / @
OpResult validateCompany(const string& value);        // 2-30 chars, letters digits space & - .
OpResult validateArrival(const string& value);        // real UTC ISO timestamp, not in the future
OpResult validateRemarks(const string& value);        // optional: blank is OK, max 80 chars

}  // namespace task1
