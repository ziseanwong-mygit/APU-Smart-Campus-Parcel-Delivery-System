// Validator.cpp
// Purpose: field validation rules. Each rule has a comment saying why it exists.
#include "Validator.hpp"

#include <cctype>

#include "Config.hpp"
#include "DateTimeUtil.hpp"
#include "StringUtil.hpp"
using namespace std;

namespace task1 {

namespace {

bool isDigitChar(char c) { 
    return isdigit(static_cast<unsigned char>(c)) != 0; 
}

bool isUpperChar(char c) { 
    return isupper(static_cast<unsigned char>(c)) != 0; 
}

bool isAlphaChar(char c) { 
    return isalpha(static_cast<unsigned char>(c)) != 0; 
}

// Tiny hand-written pattern matcher (no regex): true when 'id' is the prefix, then minDigits..maxDigits
// digits, then exactly 'letters' upper-case letters. Example: ("P", 4, 6, 0) matches P1001;
// ("P", 6, 6, 2) matches P000000AA. The digits are counted as one run, so P1001A fails both styles.
bool matchesIdShape(const string& id, const string& prefix, int minDigits, int maxDigits, int letters) {
    if (id.compare(0, prefix.size(), prefix) != 0) {
        return false;
    }
    size_t pos = prefix.size();
    int digits = 0;
    while (pos < id.size() && isDigitChar(id[pos])) {
        ++pos;
        ++digits;
    }
    if (digits < minDigits || digits > maxDigits || id.size() - pos != static_cast<size_t>(letters)) {
        return false;
    }
    for (; pos < id.size(); ++pos) {
        if (!isUpperChar(id[pos])) {
            return false;
        }
    }
    return true;
}

// Parcel ID in the team style (P1001) or the brief style (P000000AA). Expects an upper-case ID.
bool isTeamParcelId(const string& id) {
    return matchesIdShape(id, string(1, PARCEL_ID_PREFIX), TEAM_PARCEL_MIN_DIGITS, TEAM_PARCEL_MAX_DIGITS, 0);
}

bool isBriefParcelId(const string& id) {
    return matchesIdShape(id, string(1, PARCEL_ID_PREFIX), BRIEF_ID_DIGITS, BRIEF_ID_DIGITS, BRIEF_PARCEL_LETTERS);
}

// True when every character is a letter, a digit (only if digitsAllowed) or listed in 'extra'.
bool onlyAllowedChars(const string& text, const string& extra, bool digitsAllowed) {
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (!isAlphaChar(c) && !(digitsAllowed && isDigitChar(c)) && extra.find(c) == string::npos) {
            return false;
        }
    }
    return true;
}

// Shared by name and company: the (already cleaned) text must be minLen..maxLen characters long.
OpResult checkLength(const string& label, const string& text, int minLen, int maxLen) {
    const int length = static_cast<int>(text.size());
    if (length < minLen || length > maxLen) {
        return OpResult::fail("Invalid " + label + ": length must be " + to_string(minLen) +
                              " to " + to_string(maxLen) + " characters");
    }
    return OpResult::success();
}

}  // namespace

string normalizeParcelId(const string& s) {
    return toUpper(trim(s));
}

string normalizeRecipientId(const string& s) {
    return toUpper(trim(s));
}

string formatParcelId(long number) {
    string digits = to_string(number);
    if (static_cast<int>(digits.size()) < MIN_PARCEL_ID_DIGITS_GENERATED) {
        digits = string(MIN_PARCEL_ID_DIGITS_GENERATED - digits.size(), '0') + digits;
    }
    return string(1, PARCEL_ID_PREFIX) + digits;
}

bool extractParcelNumber(const string& id, long& n) {
    const string upper = normalizeParcelId(id);
    if (!isTeamParcelId(upper)) {
        return false;   // brief-style IDs (P000000AA) carry no counter value
    }
    n = stol(upper.substr(1));   // at most 6 digits, so stol cannot overflow or throw
    return true;
}

string normalizeName(const string& s) {
    return collapseSpaces(s);
}

OpResult validateRequired(const string& fieldLabel, const string& value) {
    if (isBlank(value)) {
        return OpResult::fail("Missing information: " + fieldLabel + " is required");
    }
    return OpResult::success();
}

OpResult validateParcelId(const string& value) {
    const OpResult required = validateRequired("Parcel ID", value);
    if (!required.ok) {
        return required;
    }
    // Two fixed styles keep IDs easy to scan on labels and reject typos such as P12, X77 or 1001.
    const string id = normalizeParcelId(value);
    if (!isTeamParcelId(id) && !isBriefParcelId(id)) {
        return OpResult::fail("Invalid Parcel ID '" + truncate(id, MAX_ECHO_LEN) +
                              "': use P + 4-6 digits (e.g. P1001) or P + 6 digits + 2 letters (e.g. P000000AA)");
    }
    return OpResult::success();
}

OpResult validateRecipientId(const string& value) {
    const OpResult required = validateRequired("Recipient ID", value);
    if (!required.ok) {
        return required;
    }
    const string id = normalizeRecipientId(value);
    const bool teamStyle = matchesIdShape(id, RECIPIENT_ID_TEAM_PREFIX, TEAM_RECIPIENT_MIN_DIGITS,
                                          TEAM_RECIPIENT_MAX_DIGITS, 0);
    const bool briefStyle = matchesIdShape(id, string(1, RECIPIENT_ID_PREFIX), BRIEF_ID_DIGITS, BRIEF_ID_DIGITS, 0);
    if (!teamStyle && !briefStyle) {
        return OpResult::fail("Invalid Recipient ID '" + truncate(id, MAX_ECHO_LEN) +
                              "': use REC + 3-6 digits (e.g. REC001) or R + 6 digits (e.g. R000000)");
    }
    return OpResult::success();
}

OpResult validateRecipientName(const string& value) {
    const OpResult required = validateRequired("Recipient Name", value);
    if (!required.ok) {
        return required;
    }
    const string name = normalizeName(value);
    const OpResult length = checkLength("Recipient Name", name, MIN_NAME_LEN, MAX_NAME_LEN);
    if (!length.ok) {
        return length;
    }
    // Letters plus a few characters real names contain (O'Brien, Anne-Marie, Jr., bin/binti, e-mail style).
    // Digits, commas and quotes are rejected: they are never part of a name and commas would break the CSV.
    if (!onlyAllowedChars(name, " '-./@", false)) {
        return OpResult::fail("Invalid Recipient Name: only letters, space and ' - . / @ are allowed");
    }
    return OpResult::success();
}

OpResult validateCompany(const string& value) {
    const OpResult required = validateRequired("Delivery Company", value);
    if (!required.ok) {
        return required;
    }
    const string company = collapseSpaces(value);
    const OpResult length = checkLength("Delivery Company", company, MIN_COMPANY_LEN, MAX_COMPANY_LEN);
    if (!length.ok) {
        return length;
    }
    // Company names may contain digits and & (J&T Express, 7-Eleven style names).
    if (!onlyAllowedChars(company, " &-.", true)) {
        return OpResult::fail("Invalid Delivery Company: only letters, digits, space and & - . are allowed");
    }
    return OpResult::success();
}

OpResult validateArrival(const string& value, bool rejectFuture) {
    const OpResult required = validateRequired("Arrival Date/Time", value);
    if (!required.ok) {
        return required;
    }
    string iso;
    if (!normalizeDateTimeInput(value, iso)) {
        return OpResult::fail("Invalid Arrival Date/Time '" + truncate(trim(value), MAX_ECHO_LEN) +
                              "': use 2025-01-04 10:00 or 2025-01-04T10:00:00Z (real UTC time, years 2000-2100)");
    }
    // Typed input cannot be in the future (catches wrong-year typos). Loaders pass rejectFuture = false:
    // restoring saved data must not fail because the machine clock is behind.
    if (rejectFuture && isFuture(iso)) {
        return OpResult::fail("Invalid Arrival Date/Time: it cannot be in the future");
    }
    return OpResult::success();
}

OpResult validateArrival(const string& value) {
    return validateArrival(value, true);   // the one-argument form fits InputHelper::readValidated
}

OpResult validateRemarks(const string& value) {
    // Remarks are optional, so blank is fine.
    const string remarks = trim(value);
    if (static_cast<int>(remarks.size()) > MAX_REMARKS_LEN) {
        return OpResult::fail("Invalid Remarks: at most " + to_string(MAX_REMARKS_LEN) + " characters");
    }
    if (hasForbiddenChars(remarks)) {
        return OpResult::fail("Invalid Remarks: commas, double quotes and control characters are not allowed");
    }
    return OpResult::success();
}

namespace {

// Required (not blank) AND valid as a remark (length, no commas/quotes/control characters).
OpResult validateRequiredRemark(const string& label, const string& value) {
    const OpResult required = validateRequired(label, value);
    if (!required.ok) {
        return required;
    }
    return validateRemarks(value);
}

}  // namespace

OpResult validateReason(const string& value) {
    return validateRequiredRemark("Reason", value);
}

OpResult validateHandlingNote(const string& value) {
    return validateRequiredRemark("Handling note", value);
}

OpResult validateNote(const string& value) {
    return validateRequiredRemark("Note", value);
}

}  // namespace task1
