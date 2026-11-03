// SelfTest.cpp
// Purpose: implements the CHECK counters and the self-test runner. Each phase adds its own suite
// function below and calls it from runSelfTests().
#include "SelfTest.hpp"

#include <iostream>
#include <string>

#include "DateTimeUtil.hpp"
#include "Parcel.hpp"
#include "StatusRules.hpp"
#include "StringUtil.hpp"
#include "Validator.hpp"

namespace task1 {

namespace {
int g_checks = 0;     // total checks executed
int g_failures = 0;   // checks that failed
}  // namespace

void recordCheck(bool passed, const char* expr, const char* file, int line, const char* msg) {
    ++g_checks;
    if (passed) {
        return;
    }
    ++g_failures;
    std::cout << "FAIL " << file << ":" << line << " " << expr;
    if (msg != nullptr) {
        std::cout << " (" << msg << ")";
    }
    std::cout << "\n";
}

void beginSuite(const char* name) {
    std::cout << "--- " << name << " ---\n";
}

namespace {

// ---------------------------------------------------------------- enums
void testEnumTokens() {
    for (int i = 0; i < PARCEL_TYPE_COUNT; ++i) {
        const ParcelType t = static_cast<ParcelType>(i);
        ParcelType back = ParcelType::Standard;
        CHECK(fromToken(toToken(t), back) && back == t);
    }
    for (int i = 0; i < PARCEL_STATUS_COUNT; ++i) {
        const ParcelStatus s = static_cast<ParcelStatus>(i);
        ParcelStatus back = ParcelStatus::Received;
        CHECK(fromToken(toToken(s), back) && back == s);
    }
    for (int i = 0; i < ROUTE_COUNT; ++i) {
        const Route r = static_cast<Route>(i);
        Route back = Route::None;
        CHECK(fromToken(toToken(r), back) && back == r);
    }
    ParcelStatus st = ParcelStatus::Received;
    CHECK(fromToken("  ready_for_collection ", st) && st == ParcelStatus::ReadyForCollection);
    CHECK(!fromToken("NOPE", st) && st == ParcelStatus::ReadyForCollection);   // unchanged on failure
    CHECK(!fromToken("", st));
    CHECK(toDisplay(ParcelStatus::ReadyForCollection) == "Ready for Collection");
    CHECK(toDisplay(ParcelStatus::OnHold) == "On Hold");
    CHECK(toDisplay(ParcelType::SpecialHandling) == "Special-Handling Parcel");
    CHECK(toDisplay(Route::ReturnToSender) == "Return to Sender");
    CHECK(toToken(ParcelType::SpecialHandling) == "SPECIAL_HANDLING");
}

// ---------------------------------------------------------------- status rules
struct Pair {
    ParcelStatus from;
    ParcelStatus to;
};

// The allowed transitions, written out independently of StatusRules.cpp (DESIGN.md section 3).
const Pair EXPECTED_ALLOWED[] = {
    {ParcelStatus::Received, ParcelStatus::Pending},
    {ParcelStatus::Received, ParcelStatus::OnHold},
    {ParcelStatus::Received, ParcelStatus::Cancelled},
    {ParcelStatus::Received, ParcelStatus::Missing},
    {ParcelStatus::Pending, ParcelStatus::Processing},
    {ParcelStatus::Pending, ParcelStatus::OnHold},
    {ParcelStatus::Pending, ParcelStatus::Cancelled},
    {ParcelStatus::Pending, ParcelStatus::Missing},
    {ParcelStatus::Processing, ParcelStatus::ReadyForCollection},
    {ParcelStatus::Processing, ParcelStatus::OutForDelivery},
    {ParcelStatus::Processing, ParcelStatus::Returned},
    {ParcelStatus::Processing, ParcelStatus::OnHold},
    {ParcelStatus::Processing, ParcelStatus::Cancelled},
    {ParcelStatus::Processing, ParcelStatus::Missing},
    {ParcelStatus::OnHold, ParcelStatus::Pending},
    {ParcelStatus::OnHold, ParcelStatus::Returned},
    {ParcelStatus::OnHold, ParcelStatus::Cancelled},
    {ParcelStatus::OnHold, ParcelStatus::Missing},
    {ParcelStatus::ReadyForCollection, ParcelStatus::Collected},
    {ParcelStatus::ReadyForCollection, ParcelStatus::Returned},
    {ParcelStatus::ReadyForCollection, ParcelStatus::Cancelled},
    {ParcelStatus::ReadyForCollection, ParcelStatus::Missing},
    {ParcelStatus::OutForDelivery, ParcelStatus::Collected},
    {ParcelStatus::OutForDelivery, ParcelStatus::Returned},
    {ParcelStatus::OutForDelivery, ParcelStatus::Cancelled},
    {ParcelStatus::OutForDelivery, ParcelStatus::Missing}};
const int EXPECTED_ALLOWED_COUNT = static_cast<int>(sizeof(EXPECTED_ALLOWED) / sizeof(EXPECTED_ALLOWED[0]));

bool inExpectedList(ParcelStatus from, ParcelStatus to) {
    for (int i = 0; i < EXPECTED_ALLOWED_COUNT; ++i) {
        if (EXPECTED_ALLOWED[i].from == from && EXPECTED_ALLOWED[i].to == to) {
            return true;
        }
    }
    return false;
}

void testStatusRules() {
    // One assertion per allowed pair.
    for (int i = 0; i < EXPECTED_ALLOWED_COUNT; ++i) {
        CHECK(isTransitionAllowed(EXPECTED_ALLOWED[i].from, EXPECTED_ALLOWED[i].to));
    }
    // All 10 x 10 pairs: allowed exactly when listed (so nothing extra is allowed).
    int allowedCount = 0;
    for (int f = 0; f < PARCEL_STATUS_COUNT; ++f) {
        for (int t = 0; t < PARCEL_STATUS_COUNT; ++t) {
            const ParcelStatus from = static_cast<ParcelStatus>(f);
            const ParcelStatus to = static_cast<ParcelStatus>(t);
            const bool actual = isTransitionAllowed(from, to);
            CHECK(actual == inExpectedList(from, to));
            if (actual) {
                ++allowedCount;
            }
        }
    }
    CHECK(allowedCount == EXPECTED_ALLOWED_COUNT);
    CHECK(EXPECTED_ALLOWED_COUNT == 26);

    // Terminal statuses allow nothing and are reported terminal; the others are not terminal.
    for (int f = 0; f < PARCEL_STATUS_COUNT; ++f) {
        const ParcelStatus from = static_cast<ParcelStatus>(f);
        const bool terminal = from == ParcelStatus::Collected || from == ParcelStatus::Returned ||
                              from == ParcelStatus::Missing || from == ParcelStatus::Cancelled;
        CHECK(isTerminal(from) == terminal);
        if (terminal) {
            for (int t = 0; t < PARCEL_STATUS_COUNT; ++t) {
                CHECK(!isTransitionAllowed(from, static_cast<ParcelStatus>(t)));
            }
            CHECK(allowedTargetsText(from) == "none (terminal)");
        }
    }
    CHECK(allowedTargetsText(ParcelStatus::Received) == "Pending, On Hold, Cancelled, Missing");
    CHECK(allowedTargetsText(ParcelStatus::OnHold) == "Pending, Returned, Cancelled, Missing");
}

// ---------------------------------------------------------------- strings
void testStringUtil() {
    CHECK(trim("") == "");
    CHECK(trim("   ") == "");
    CHECK(trim("  a b \t\r\n") == "a b");
    CHECK(collapseSpaces("  Lim   Shu \t Ye ") == "Lim Shu Ye");
    CHECK(collapseSpaces("") == "");
    CHECK(toUpper("p00a-b") == "P00A-B");
    CHECK(toLower("AbC") == "abc");
    CHECK(equalsIgnoreCase("DHL", "dhl"));
    CHECK(!equalsIgnoreCase("DHL", "dhls"));
    CHECK(containsIgnoreCase("Lim Shu Ye", "shu"));
    CHECK(containsIgnoreCase("abc", ""));
    CHECK(!containsIgnoreCase("abc", "abcd"));
    CHECK(isBlank("") && isBlank(" \t") && !isBlank(" a "));

    int n = 77;
    CHECK(parseInt("0", n) && n == 0);
    CHECK(parseInt("42", n) && n == 42);
    CHECK(parseInt("-5", n) && n == -5);
    CHECK(parseInt("2147483647", n) && n == 2147483647);
    CHECK(parseInt("-2147483648", n));
    n = 77;
    CHECK(!parseInt("", n) && n == 77);
    CHECK(!parseInt("-", n));
    CHECK(!parseInt("12a", n));
    CHECK(!parseInt("1 2", n));
    CHECK(!parseInt("+5", n));
    CHECK(!parseInt("2147483648", n));
    CHECK(!parseInt("-2147483649", n));
    CHECK(!parseInt("99999999999999999999999", n));
    CHECK(n == 77);

    CHECK(!hasForbiddenChars("Hello world-1."));
    CHECK(hasForbiddenChars("a,b"));
    CHECK(hasForbiddenChars("say \"hi\""));
    CHECK(hasForbiddenChars("tab\there"));

    CHECK(padRight("ab", 5) == "ab   ");
    CHECK(padRight("abcdef", 3) == "abcdef");
    CHECK(truncate("abcdefghij", 8) == "abcde...");
    CHECK(truncate("abc", 8) == "abc");
    CHECK(truncate("abcdef", 3) == "abc");
}

// ---------------------------------------------------------------- dates
void testDateTime() {
    CHECK(isValidIsoUtc("2025-01-04T10:00:00Z"));
    CHECK(isValidIsoUtc("2024-02-29T00:00:00Z"));      // leap year
    CHECK(isValidIsoUtc("2000-02-29T23:59:59Z"));      // divisible by 400
    CHECK(!isValidIsoUtc("2023-02-29T00:00:00Z"));     // not a leap year
    CHECK(!isValidIsoUtc("2100-02-29T00:00:00Z"));     // divisible by 100 but not 400
    CHECK(!isValidIsoUtc("2025-13-01T00:00:00Z"));
    CHECK(!isValidIsoUtc("2025-00-10T00:00:00Z"));
    CHECK(!isValidIsoUtc("2025-04-31T00:00:00Z"));
    CHECK(!isValidIsoUtc("2025-01-04T10:00:00"));      // no Z
    CHECK(!isValidIsoUtc("2025-01-04t10:00:00Z"));     // lower-case t
    CHECK(!isValidIsoUtc("2025-01-04T24:00:00Z"));
    CHECK(!isValidIsoUtc("2025-01-04T10:60:00Z"));
    CHECK(!isValidIsoUtc("2025-01-04T10:00:60Z"));
    CHECK(!isValidIsoUtc("1999-12-31T23:59:59Z"));     // before 2000
    CHECK(!isValidIsoUtc("2101-01-01T00:00:00Z"));     // after 2100
    CHECK(!isValidIsoUtc("2025-01-0aT10:00:00Z"));
    CHECK(!isValidIsoUtc(""));

    CHECK(isValidIsoUtc(nowUtcIso()));
    CHECK(isFuture("2100-01-01T00:00:00Z"));
    CHECK(!isFuture("2000-01-01T00:00:00Z"));
    CHECK(!isFuture("garbage"));

    CHECK(compareIso("2025-01-04T10:00:00Z", "2025-01-04T10:00:01Z") == -1);
    CHECK(compareIso("2025-01-04T10:00:00Z", "2025-01-04T10:00:00Z") == 0);
    CHECK(compareIso("2026-01-01T00:00:00Z", "2025-12-31T23:59:59Z") == 1);

    CHECK(daysBetween("2025-01-01T00:00:00Z", "2025-01-04T23:00:00Z") == 3);
    CHECK(daysBetween("2025-01-04T00:00:00Z", "2025-01-01T00:00:00Z") == -3);
    CHECK(daysBetween("2024-02-28T00:00:00Z", "2024-03-01T00:00:00Z") == 2);   // leap year
    CHECK(daysBetween("2023-02-28T00:00:00Z", "2023-03-01T00:00:00Z") == 1);
    CHECK(daysBetween("2000-01-01T00:00:00Z", "2001-01-01T00:00:00Z") == 366);
    CHECK(daysBetween("2025-01-01T00:00:00Z", "2026-01-01T00:00:00Z") == 365);
    CHECK(daysBetween("2025-05-05T05:05:05Z", "2025-05-05T05:05:05Z") == 0);
    CHECK(daysBetween("bad", "2025-01-01T00:00:00Z") == 0);
}

// ---------------------------------------------------------------- validators
bool failsAsMissing(const OpResult& r) {
    return !r.ok && containsIgnoreCase(r.message, "Missing information");
}

bool failsAsInvalid(const OpResult& r) {
    return !r.ok && containsIgnoreCase(r.message, "Invalid") && !containsIgnoreCase(r.message, "Missing information");
}

void testValidator() {
    CHECK(validateRequired("Name", "x").ok);
    CHECK(failsAsMissing(validateRequired("Name", "   ")));
    CHECK(containsIgnoreCase(validateRequired("Name", "").message, "Name is required"));

    CHECK(normalizeParcelId("  p000000aa ") == "P000000AA");
    CHECK(normalizeName("  Lim   Shu  Ye ") == "Lim Shu Ye");

    // Parcel ID
    CHECK(validateParcelId("P000000AA").ok);
    CHECK(validateParcelId(" p123456zz ").ok);
    CHECK(failsAsMissing(validateParcelId("")));
    CHECK(failsAsInvalid(validateParcelId("P12345AA")));
    CHECK(failsAsInvalid(validateParcelId("X000000AA")));
    CHECK(failsAsInvalid(validateParcelId("P000000A1")));
    CHECK(failsAsInvalid(validateParcelId("P0000000AA")));

    // Recipient ID
    CHECK(validateRecipientId("R000000").ok);
    CHECK(validateRecipientId("r123456").ok);
    CHECK(failsAsMissing(validateRecipientId("  ")));
    CHECK(failsAsInvalid(validateRecipientId("R12345")));
    CHECK(failsAsInvalid(validateRecipientId("S123456")));
    CHECK(failsAsInvalid(validateRecipientId("R12345A")));

    // Recipient name
    CHECK(validateRecipientName("Lim Shu Ye").ok);
    CHECK(validateRecipientName("  O'Brien-Lee   Jr. ").ok);
    CHECK(validateRecipientName("Ali bin/Abu").ok);
    CHECK(failsAsMissing(validateRecipientName("")));
    CHECK(failsAsInvalid(validateRecipientName("J0hn")));
    CHECK(failsAsInvalid(validateRecipientName("Lim, Shu")));
    CHECK(failsAsInvalid(validateRecipientName("A")));
    CHECK(failsAsInvalid(validateRecipientName(std::string(51, 'a'))));
    CHECK(failsAsInvalid(validateRecipientName("Say \"hi\"")));

    // Company
    CHECK(validateCompany("DHL").ok);
    CHECK(validateCompany("J&T Express").ok);
    CHECK(validateCompany("City-Link").ok);
    CHECK(failsAsMissing(validateCompany("")));
    CHECK(failsAsInvalid(validateCompany("D")));
    CHECK(failsAsInvalid(validateCompany("DH,L")));
    CHECK(failsAsInvalid(validateCompany(std::string(31, 'a'))));

    // Arrival
    CHECK(validateArrival("2025-01-04T10:00:00Z").ok);
    CHECK(failsAsMissing(validateArrival("")));
    CHECK(failsAsInvalid(validateArrival("2025-13-01T10:00:00Z")));
    CHECK(failsAsInvalid(validateArrival("yesterday")));
    CHECK(failsAsInvalid(validateArrival("2100-01-01T00:00:00Z")));   // in the future

    // Remarks (optional)
    CHECK(validateRemarks("").ok);
    CHECK(validateRemarks("Box is dented").ok);
    CHECK(failsAsInvalid(validateRemarks("a,b")));
    CHECK(failsAsInvalid(validateRemarks(std::string(81, 'a'))));
    CHECK(validateRemarks(std::string(80, 'a')).ok);
}

// ---------------------------------------------------------------- ParcelList
void testParcelList() {
    {
        ParcelList empty(0);
        CHECK(empty.count == 0);
        CHECK(empty.items == nullptr);
        CHECK(empty.at(0) == nullptr);
    }
    {
        ParcelList negative(-3);
        CHECK(negative.count == 0 && negative.items == nullptr);
    }
    {
        Parcel parcels[5];
        ParcelList list(5);
        CHECK(list.count == 5);
        CHECK(list.at(0) == nullptr);   // starts as nullptr
        for (int i = 0; i < 5; ++i) {
            list.items[i] = &parcels[i];
        }
        CHECK(list.at(0) == &parcels[0]);
        CHECK(list.at(4) == &parcels[4]);
        CHECK(list.at(5) == nullptr);
        CHECK(list.at(-1) == nullptr);
    }   // list destructor frees the array only; 'parcels' are destroyed normally by the block
    Parcel p;   // defaults
    CHECK(p.status == ParcelStatus::Received && p.route == Route::None && p.type == ParcelType::Standard);
}

}  // namespace

int runSelfTests() {
    g_checks = 0;
    g_failures = 0;

    beginSuite("Domain & utilities");
    testEnumTokens();
    testStatusRules();
    testStringUtil();
    testDateTime();
    testValidator();
    testParcelList();

    std::cout << g_checks << " checks, " << g_failures << " failures\n";
    return g_failures == 0 ? 0 : 1;
}

}  // namespace task1
