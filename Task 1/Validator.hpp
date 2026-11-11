// Validator.hpp - one validation function per parcel field (DESIGN.md section 2). Each returns an OpResult with a specific
// message: blank input => "Missing information: ...", present-but-wrong => "Invalid ...". They take only the text, so they
// fit InputHelper::readValidated. Pure, no I/O.
#pragma once

#include <string>

#include "Result.hpp"
using namespace std;

namespace task1 {

// Cleaning applied before storing a value.
string normalizeParcelId(const string& s);      // trim + upper-case
string normalizeRecipientId(const string& s);   // trim + upper-case
string normalizeName(const string& s);          // trim + collapse inner spaces

// ID generation helpers: formatParcelId (7 -> P0007) and extractParcelNumber (P1001 -> 1001; false if not a Parcel ID).
string formatParcelId(long number);
bool extractParcelNumber(const string& id, long& n);

// Blank/whitespace-only value => fail("Missing information: <fieldLabel> is required"), else success.
OpResult validateRequired(const string& fieldLabel, const string& value);

OpResult validateParcelId(const string& value);       // P1001 style (lower case accepted)
OpResult validateRecipientId(const string& value);    // REC001 style (lower case accepted)
OpResult validateRecipientName(const string& value);  // 2-50 chars, letters and space ' - . / @
OpResult validateCompany(const string& value);        // 2-30 chars, letters digits space & - .

// Arrival date/time in any form normalizeDateTimeInput accepts. rejectFuture = true for typed input; loaders pass false.
// The one-argument overload is the strict form for InputHelper::readValidated.
OpResult validateArrival(const string& value, bool rejectFuture);
OpResult validateArrival(const string& value);
// A staff-written explanation that must not be blank (reasons and handling notes); same rules as remarks.
OpResult validateReason(const string& value);          // label "Reason"
OpResult validateHandlingNote(const string& value);    // label "Handling note"
OpResult validateNote(const string& value);            // label "Note"

OpResult validateRemarks(const string& value);        // optional: blank is OK, max 80 chars

}  // namespace task1
