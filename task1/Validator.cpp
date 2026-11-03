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

// True when text[from .. from+count-1] are all digits.
bool allDigits(const string& text, size_t from, size_t count) {
    for (size_t i = from; i < from + count; ++i) {
        if (!isDigitChar(text[i])) {
            return false;
        }
    }
    return true;
}

// Shows a character in a message; control characters are described instead of printed.
string describeChar(char c) {
    if (iscntrl(static_cast<unsigned char>(c)) != 0) {
        return "a control character";
    }
    return string("'") + c + "'";
}

// Finds the first character that is neither a letter nor listed in 'extra'. Returns false if none.
bool firstBadChar(const string& text, const string& extra, bool digitsAllowed, char& bad) {
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        const bool ok = isAlphaChar(c) || (digitsAllowed && isDigitChar(c)) ||
                        extra.find(c) != string::npos;
        if (!ok) {
            bad = c;
            return true;
        }
    }
    return false;
}

}  // namespace

string normalizeParcelId(const string& s) {
    return toUpper(trim(s));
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
    // Fixed format keeps IDs easy to scan on labels and lets us reject typos early.
    const string id = normalizeParcelId(value);
    const bool shapeOk = id.size() == 9 && id[0] == PARCEL_ID_PREFIX && allDigits(id, 1, 6) &&
                         isUpperChar(id[7]) && isUpperChar(id[8]);
    if (!shapeOk) {
        return OpResult::fail("Invalid Parcel ID '" + id + "': use P + 6 digits + 2 letters, e.g. P000000AA");
    }
    return OpResult::success();
}

OpResult validateRecipientId(const string& value) {
    const OpResult required = validateRequired("Recipient ID", value);
    if (!required.ok) {
        return required;
    }
    const string id = toUpper(trim(value));
    if (!(id.size() == 7 && id[0] == RECIPIENT_ID_PREFIX && allDigits(id, 1, 6))) {
        return OpResult::fail("Invalid Recipient ID '" + id + "': use R + 6 digits, e.g. R000000");
    }
    return OpResult::success();
}

OpResult validateRecipientName(const string& value) {
    const OpResult required = validateRequired("Recipient Name", value);
    if (!required.ok) {
        return required;
    }
    const string name = normalizeName(value);
    if (static_cast<int>(name.size()) < MIN_NAME_LEN || static_cast<int>(name.size()) > MAX_NAME_LEN) {
        return OpResult::fail("Invalid Recipient Name: length must be " + to_string(MIN_NAME_LEN) +
                              " to " + to_string(MAX_NAME_LEN) + " characters");
    }
    // Letters plus a few characters real names contain (O'Brien, Anne-Marie, Jr., bin/binti, e-mail style).
    // Digits, commas and quotes are rejected: they are never part of a name and commas would break the CSV.
    char bad = '\0';
    if (firstBadChar(name, " '-./@", false, bad)) {
        return OpResult::fail("Invalid Recipient Name: " + describeChar(bad) +
                              " is not allowed (letters, space and ' - . / @ only)");
    }
    return OpResult::success();
}

OpResult validateCompany(const string& value) {
    const OpResult required = validateRequired("Delivery Company", value);
    if (!required.ok) {
        return required;
    }
    const string company = collapseSpaces(value);
    if (static_cast<int>(company.size()) < MIN_COMPANY_LEN || static_cast<int>(company.size()) > MAX_COMPANY_LEN) {
        return OpResult::fail("Invalid Delivery Company: length must be " + to_string(MIN_COMPANY_LEN) +
                              " to " + to_string(MAX_COMPANY_LEN) + " characters");
    }
    // Company names may contain digits and & (J&T Express, 7-Eleven style names).
    char bad = '\0';
    if (firstBadChar(company, " &-.", true, bad)) {
        return OpResult::fail("Invalid Delivery Company: " + describeChar(bad) +
                              " is not allowed (letters, digits, space and & - . only)");
    }
    return OpResult::success();
}

OpResult validateArrival(const string& value) {
    const OpResult required = validateRequired("Arrival Date/Time", value);
    if (!required.ok) {
        return required;
    }
    const string text = trim(value);
    if (!isValidIsoUtc(text)) {
        return OpResult::fail("Invalid Arrival Date/Time '" + text +
                              "': use a real UTC time like 2025-01-04T10:00:00Z (years 2000-2100)");
    }
    // A parcel cannot have arrived in the future; this also catches wrong-year typos.
    if (isFuture(text)) {
        return OpResult::fail("Invalid Arrival Date/Time: it cannot be in the future");
    }
    return OpResult::success();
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

}  // namespace task1
