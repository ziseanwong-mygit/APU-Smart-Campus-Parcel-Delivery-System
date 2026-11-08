// SelfTest.cpp
// Purpose: implements the CHECK counters and the self-test runner. Each phase adds its own suite
// function below and calls it from runSelfTests().
#include "SelfTest.hpp"

#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>   // MSVC debug heap: used only to REPORT leaks at the end of runSelfTests()
#endif

#include "CircularQueue.hpp"
#include "Config.hpp"
#include "DateTimeUtil.hpp"
#include "LinkedQueue.hpp"
#include "LinkedStack.hpp"
#include "PriorityQueue.hpp"
#include "Parcel.hpp"
#include "ParcelImporter.hpp"
#include "ParcelRegistry.hpp"
#include "ParcelRules.hpp"
#include "ParcelService.hpp"
#include "ParcelSort.hpp"
#include "ParcelStorage.hpp"
#include "RecipientDirectory.hpp"
#include "Sorting.hpp"
#include "StatusRules.hpp"
#include "StringUtil.hpp"
#include "Task1ApiInternal.hpp"
#include "Validator.hpp"
using namespace std;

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
    cout << "FAIL " << file << ":" << line << " " << expr;
    if (msg != nullptr) {
        cout << " (" << msg << ")";
    }
    cout << "\n";
}

void beginSuite(const char* name) {
    cout << "--- " << name << " ---\n";
}

namespace {

// ---------------------------------------------------------------- enums
void testEnumTokens() {
    for (int i = 0; i < PARCEL_TYPE_COUNT; ++i) {
        const ParcelType t = static_cast<ParcelType>(i);
        ParcelType back = ParcelType::Standard;
        T1_CHECK(fromToken(toToken(t), back) && back == t);
    }
    for (int i = 0; i < PARCEL_STATUS_COUNT; ++i) {
        const ParcelStatus s = static_cast<ParcelStatus>(i);
        ParcelStatus back = ParcelStatus::Received;
        T1_CHECK(fromToken(toToken(s), back) && back == s);
    }
    for (int i = 0; i < ROUTE_COUNT; ++i) {
        const Route r = static_cast<Route>(i);
        Route back = Route::None;
        T1_CHECK(fromToken(toToken(r), back) && back == r);
    }
    ParcelStatus st = ParcelStatus::Received;
    T1_CHECK(fromToken("  ready_for_collection ", st) && st == ParcelStatus::ReadyForCollection);
    T1_CHECK(!fromToken("NOPE", st) && st == ParcelStatus::ReadyForCollection);   // unchanged on failure
    T1_CHECK(!fromToken("", st));
    T1_CHECK(toDisplay(ParcelStatus::ReadyForCollection) == "Ready for Collection");
    T1_CHECK(toDisplay(ParcelStatus::OnHold) == "On Hold");
    T1_CHECK(toDisplay(ParcelType::SpecialHandling) == "Special-Handling Parcel");
    T1_CHECK(toDisplay(Route::ReturnToSender) == "Return to Sender");
    T1_CHECK(toToken(ParcelType::SpecialHandling) == "SPECIAL_HANDLING");

    // fromDisplay: every display name parses back to its own value (the importer relies on this).
    for (int i = 0; i < PARCEL_TYPE_COUNT; ++i) {
        const ParcelType t = static_cast<ParcelType>(i);
        ParcelType back = ParcelType::Standard;
        T1_CHECK(fromDisplay(toDisplay(t), back) && back == t);
    }
    for (int i = 0; i < PARCEL_STATUS_COUNT; ++i) {
        const ParcelStatus status = static_cast<ParcelStatus>(i);
        ParcelStatus back = ParcelStatus::Received;
        T1_CHECK(fromDisplay(toDisplay(status), back) && back == status);
    }
    ParcelType type = ParcelType::Large;
    T1_CHECK(fromDisplay("  special-handling parcel ", type) && type == ParcelType::SpecialHandling);
    T1_CHECK(!fromDisplay("ON_HOLD", st));                              // token style is not display style
    T1_CHECK(fromDisplay("on hold", st) && st == ParcelStatus::OnHold);
    T1_CHECK(!fromDisplay("Parcel", type) && type == ParcelType::SpecialHandling);   // unchanged on failure
    T1_CHECK(!fromDisplay("", st));

    // Category IDs of the workbook: both directions, all five types.
    T1_CHECK(string(categoryIdFor(ParcelType::Standard)) == "CAT001");
    T1_CHECK(string(categoryIdFor(ParcelType::SpecialHandling)) == "CAT005");
    for (int i = 0; i < PARCEL_TYPE_COUNT; ++i) {
        const ParcelType t = static_cast<ParcelType>(i);
        ParcelType back = ParcelType::Standard;
        T1_CHECK(typeFromCategoryId(categoryIdFor(t), back) && back == t);
    }
    T1_CHECK(typeFromCategoryId(" cat003 ", type) && type == ParcelType::Fragile);
    T1_CHECK(!typeFromCategoryId("CAT006", type) && !typeFromCategoryId("", type));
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
    // All 10 x 10 pairs: a move is allowed exactly when it is in the list above. This covers
    // every legal pair, every illegal pair, and "terminal statuses allow nothing" (none is a source).
    T1_CHECK(EXPECTED_ALLOWED_COUNT == 26);
    for (int f = 0; f < PARCEL_STATUS_COUNT; ++f) {
        for (int t = 0; t < PARCEL_STATUS_COUNT; ++t) {
            const ParcelStatus from = static_cast<ParcelStatus>(f);
            const ParcelStatus to = static_cast<ParcelStatus>(t);
            T1_CHECK(isTransitionAllowed(from, to) == inExpectedList(from, to));
        }
    }

    // Terminal statuses are reported terminal and have no targets; the others are not terminal.
    for (int f = 0; f < PARCEL_STATUS_COUNT; ++f) {
        const ParcelStatus from = static_cast<ParcelStatus>(f);
        const bool terminal = from == ParcelStatus::Collected || from == ParcelStatus::Returned ||
                              from == ParcelStatus::Missing || from == ParcelStatus::Cancelled;
        T1_CHECK(isTerminal(from) == terminal);
        T1_CHECK((allowedTargetsText(from) == "none (terminal)") == terminal);
    }
    T1_CHECK(allowedTargetsText(ParcelStatus::Received) == "Pending, On Hold, Cancelled, Missing");
    T1_CHECK(allowedTargetsText(ParcelStatus::OnHold) == "Pending, Returned, Cancelled, Missing");
}

// ---------------------------------------------------------------- strings
void testStringUtil() {
    T1_CHECK(trim("") == "");
    T1_CHECK(trim("   ") == "");
    T1_CHECK(trim("  a b \t\r\n") == "a b");
    T1_CHECK(collapseSpaces("  Lim   Shu \t Ye ") == "Lim Shu Ye");
    T1_CHECK(collapseSpaces("") == "");
    T1_CHECK(toUpper("p00a-b") == "P00A-B");
    T1_CHECK(toLower("AbC") == "abc");
    T1_CHECK(equalsIgnoreCase("DHL", "dhl"));
    T1_CHECK(!equalsIgnoreCase("DHL", "dhls"));
    T1_CHECK(containsIgnoreCase("Lim Shu Ye", "shu"));
    T1_CHECK(containsIgnoreCase("abc", ""));
    T1_CHECK(!containsIgnoreCase("abc", "abcd"));
    T1_CHECK(isBlank("") && isBlank(" \t") && !isBlank(" a "));

    int n = 77;
    T1_CHECK(parseInt("0", n) && n == 0);
    T1_CHECK(parseInt("42", n) && n == 42);
    T1_CHECK(parseInt("-5", n) && n == -5);
    T1_CHECK(parseInt("2147483647", n) && n == 2147483647);
    T1_CHECK(parseInt("-2147483648", n));
    n = 77;
    T1_CHECK(!parseInt("", n) && n == 77);
    T1_CHECK(!parseInt("-", n));
    T1_CHECK(!parseInt("12a", n));
    T1_CHECK(!parseInt("1 2", n));
    T1_CHECK(!parseInt("+5", n));
    T1_CHECK(!parseInt("2147483648", n));
    T1_CHECK(!parseInt("-2147483649", n));
    T1_CHECK(!parseInt("99999999999999999999999", n));
    T1_CHECK(n == 77);

    T1_CHECK(!hasForbiddenChars("Hello world-1."));
    T1_CHECK(hasForbiddenChars("a,b"));
    T1_CHECK(hasForbiddenChars("say \"hi\""));
    T1_CHECK(hasForbiddenChars("tab\there"));

    string parts[5];
    T1_CHECK(splitOnComma("a,b,c", parts, 5) == 3 && parts[0] == "a" && parts[2] == "c");
    T1_CHECK(splitOnComma("a,,c,", parts, 5) == 4 && parts[1] == "" && parts[3] == "");
    T1_CHECK(splitOnComma("", parts, 5) == 1 && parts[0] == "");
    T1_CHECK(splitOnComma("1,2,3,4,5,6,7", parts, 5) == 7 && parts[4] == "5");   // true count, array not overrun

    T1_CHECK(padRight("ab", 5) == "ab   ");
    T1_CHECK(padRight("abcdef", 3) == "abcdef");
    T1_CHECK(truncate("abcdefghij", 8) == "abcde...");
    T1_CHECK(truncate("abc", 8) == "abc");
    T1_CHECK(truncate("abcdef", 3) == "abc");
}

// ---------------------------------------------------------------- dates
void testDateTime() {
    T1_CHECK(isValidIsoUtc("2025-01-04T10:00:00Z"));
    T1_CHECK(isValidIsoUtc("2024-02-29T00:00:00Z"));      // leap year
    T1_CHECK(isValidIsoUtc("2000-02-29T23:59:59Z"));      // divisible by 400
    T1_CHECK(!isValidIsoUtc("2023-02-29T00:00:00Z"));     // not a leap year
    T1_CHECK(!isValidIsoUtc("2100-02-29T00:00:00Z"));     // divisible by 100 but not 400
    T1_CHECK(!isValidIsoUtc("2025-13-01T00:00:00Z"));
    T1_CHECK(!isValidIsoUtc("2025-00-10T00:00:00Z"));
    T1_CHECK(!isValidIsoUtc("2025-04-31T00:00:00Z"));
    T1_CHECK(!isValidIsoUtc("2025-01-04T10:00:00"));      // no Z
    T1_CHECK(!isValidIsoUtc("2025-01-04t10:00:00Z"));     // lower-case t
    T1_CHECK(!isValidIsoUtc("2025-01-04T24:00:00Z"));
    T1_CHECK(!isValidIsoUtc("2025-01-04T10:60:00Z"));
    T1_CHECK(!isValidIsoUtc("2025-01-04T10:00:60Z"));
    T1_CHECK(!isValidIsoUtc("1999-12-31T23:59:59Z"));     // before 2000
    T1_CHECK(!isValidIsoUtc("2101-01-01T00:00:00Z"));     // after 2100
    T1_CHECK(!isValidIsoUtc("2025-01-0aT10:00:00Z"));
    T1_CHECK(!isValidIsoUtc(""));

    T1_CHECK(isValidIsoUtc(nowUtcIso()));
    T1_CHECK(isFuture("2100-01-01T00:00:00Z"));
    T1_CHECK(!isFuture("2000-01-01T00:00:00Z"));
    T1_CHECK(!isFuture("garbage"));

    T1_CHECK(compareIso("2025-01-04T10:00:00Z", "2025-01-04T10:00:01Z") == -1);
    T1_CHECK(compareIso("2025-01-04T10:00:00Z", "2025-01-04T10:00:00Z") == 0);
    T1_CHECK(compareIso("2026-01-01T00:00:00Z", "2025-12-31T23:59:59Z") == 1);

    // normalizeDateTimeInput: three accepted forms, always canonical output.
    string iso = "unchanged";
    T1_CHECK(normalizeDateTimeInput("2026-11-06 09:15", iso) && iso == "2026-11-06T09:15:00Z");
    T1_CHECK(normalizeDateTimeInput("2026-11-06 09:15:30", iso) && iso == "2026-11-06T09:15:30Z");
    T1_CHECK(normalizeDateTimeInput("2026-11-06T09:15:00Z", iso) && iso == "2026-11-06T09:15:00Z");
    T1_CHECK(normalizeDateTimeInput("  2026-11-06 09:15  ", iso) && iso == "2026-11-06T09:15:00Z");
    iso = "unchanged";
    T1_CHECK(!normalizeDateTimeInput("2026/11/06 09:15", iso));
    T1_CHECK(!normalizeDateTimeInput("2026-11-06 24:00", iso));
    T1_CHECK(!normalizeDateTimeInput("2026-11-06 9:15", iso));       // missing leading zero
    T1_CHECK(!normalizeDateTimeInput("2026-02-30 10:00", iso));      // not a real date
    T1_CHECK(!normalizeDateTimeInput("2026-11-06T09:15", iso));      // 'T' form without seconds and Z
    T1_CHECK(!normalizeDateTimeInput("", iso));
    T1_CHECK(iso == "unchanged");                                    // untouched on every failure
}

// ---------------------------------------------------------------- validators
bool failsAsMissing(const OpResult& r) {
    return !r.ok && containsIgnoreCase(r.message, "Missing information");
}

bool failsAsInvalid(const OpResult& r) {
    return !r.ok && containsIgnoreCase(r.message, "Invalid") && !containsIgnoreCase(r.message, "Missing information");
}

void testValidator() {
    T1_CHECK(validateRequired("Name", "x").ok);
    T1_CHECK(failsAsMissing(validateRequired("Name", "   ")));
    T1_CHECK(containsIgnoreCase(validateRequired("Name", "").message, "Name is required"));

    T1_CHECK(normalizeParcelId("  p000000aa ") == "P000000AA");
    T1_CHECK(normalizeName("  Lim   Shu  Ye ") == "Lim Shu Ye");

    // Parcel ID: team style (P + 4-6 digits) and brief style (P + 6 digits + 2 letters)
    T1_CHECK(validateParcelId("P1001").ok);
    T1_CHECK(validateParcelId("P000000AA").ok);
    T1_CHECK(validateParcelId(" p123456zz ").ok);
    T1_CHECK(validateParcelId("P123456").ok);
    T1_CHECK(failsAsMissing(validateParcelId("")));
    T1_CHECK(failsAsInvalid(validateParcelId("P12")));
    T1_CHECK(failsAsInvalid(validateParcelId("X77")));
    T1_CHECK(failsAsInvalid(validateParcelId("1001")));
    T1_CHECK(failsAsInvalid(validateParcelId("P1001A")));
    T1_CHECK(failsAsInvalid(validateParcelId("P1234567")));
    T1_CHECK(failsAsInvalid(validateParcelId("P12345AA")));
    T1_CHECK(failsAsInvalid(validateParcelId("X000000AA")));
    T1_CHECK(failsAsInvalid(validateParcelId("P000000A1")));
    T1_CHECK(failsAsInvalid(validateParcelId("P0000000AA")));
    T1_CHECK(containsIgnoreCase(validateParcelId("X77").message, "P1001") &&
             containsIgnoreCase(validateParcelId("X77").message, "P000000AA"));   // message shows both styles

    // Recipient ID: team style (REC + 3-6 digits) and brief style (R + 6 digits)
    T1_CHECK(validateRecipientId("REC001").ok);
    T1_CHECK(validateRecipientId("rec123456").ok);
    T1_CHECK(validateRecipientId("R000000").ok);
    T1_CHECK(validateRecipientId("r123456").ok);
    T1_CHECK(failsAsMissing(validateRecipientId("  ")));
    T1_CHECK(failsAsInvalid(validateRecipientId("R123")));
    T1_CHECK(failsAsInvalid(validateRecipientId("REC")));
    T1_CHECK(failsAsInvalid(validateRecipientId("REC12")));
    T1_CHECK(failsAsInvalid(validateRecipientId("RE001")));
    T1_CHECK(failsAsInvalid(validateRecipientId("R12345")));
    T1_CHECK(failsAsInvalid(validateRecipientId("S123456")));
    T1_CHECK(failsAsInvalid(validateRecipientId("R12345A")));
    T1_CHECK(failsAsInvalid(validateRecipientId("REC1234567")));

    // Both ID styles survive normalisation unchanged apart from case/spaces.
    T1_CHECK(normalizeParcelId(" p1001 ") == "P1001");
    T1_CHECK(normalizeRecipientId(" rec001 ") == "REC001");
    T1_CHECK(normalizeRecipientId("r000000") == "R000000");

    // ID generation helpers
    T1_CHECK(formatParcelId(7) == "P0007");
    T1_CHECK(formatParcelId(1061) == "P1061");
    T1_CHECK(formatParcelId(123456) == "P123456");
    long number = -1;
    T1_CHECK(extractParcelNumber("P1001", number) && number == 1001);
    T1_CHECK(extractParcelNumber("p0007", number) && number == 7);
    T1_CHECK(extractParcelNumber(formatParcelId(1061), number) && number == 1061);
    number = -1;
    T1_CHECK(!extractParcelNumber("P1001AA", number));   // brief style has no counter value
    T1_CHECK(!extractParcelNumber("P000000AA", number));
    T1_CHECK(!extractParcelNumber("X77", number) && number == -1);

    // Recipient name
    T1_CHECK(validateRecipientName("Lim Shu Ye").ok);
    T1_CHECK(validateRecipientName("  O'Brien-Lee   Jr. ").ok);
    T1_CHECK(validateRecipientName("Ali bin/Abu").ok);
    T1_CHECK(failsAsMissing(validateRecipientName("")));
    T1_CHECK(failsAsInvalid(validateRecipientName("J0hn")));
    T1_CHECK(failsAsInvalid(validateRecipientName("Lim, Shu")));
    T1_CHECK(failsAsInvalid(validateRecipientName("A")));
    T1_CHECK(failsAsInvalid(validateRecipientName(string(51, 'a'))));
    T1_CHECK(failsAsInvalid(validateRecipientName("Say \"hi\"")));

    // Company
    T1_CHECK(validateCompany("DHL").ok);
    T1_CHECK(validateCompany("J&T Express").ok);
    T1_CHECK(validateCompany("City-Link").ok);
    T1_CHECK(failsAsMissing(validateCompany("")));
    T1_CHECK(failsAsInvalid(validateCompany("D")));
    T1_CHECK(failsAsInvalid(validateCompany("DH,L")));
    T1_CHECK(failsAsInvalid(validateCompany(string(31, 'a'))));
    T1_CHECK(validateCompany("SPX").ok);                  // not in the menu list, typed under "Other"
    T1_CHECK(KNOWN_COMPANY_COUNT == 10);
    for (int i = 0; i < KNOWN_COMPANY_COUNT; ++i) {
        T1_CHECK(validateCompany(KNOWN_COMPANIES[i]).ok);   // every menu company passes its own rule
    }

    // Arrival
    T1_CHECK(validateArrival("2025-01-04T10:00:00Z").ok);
    T1_CHECK(failsAsMissing(validateArrival("")));
    T1_CHECK(failsAsInvalid(validateArrival("2025-13-01T10:00:00Z")));
    T1_CHECK(failsAsInvalid(validateArrival("yesterday")));
    T1_CHECK(failsAsInvalid(validateArrival("2100-01-01T00:00:00Z")));   // in the future
    T1_CHECK(validateArrival("2026-11-06 09:15").ok);                    // workbook style, normalised on use
    T1_CHECK(validateArrival("2026-11-06 09:15:30").ok);
    T1_CHECK(failsAsInvalid(validateArrival("2026/11/06 09:15")));
    T1_CHECK(failsAsInvalid(validateArrival("2026-11-06 24:00")));
    T1_CHECK(failsAsInvalid(validateArrival("2026-11-06 9:15")));
    T1_CHECK(failsAsInvalid(validateArrival("2026-02-30 10:00")));
    T1_CHECK(failsAsInvalid(validateArrival("2100-01-01 00:00", true)));     // future rejected
    T1_CHECK(validateArrival("2100-01-01 00:00", false).ok);                 // loaders skip the future check
    T1_CHECK(failsAsInvalid(validateArrival("2100-13-01 00:00", false)));    // still must be a real date
    T1_CHECK(failsAsMissing(validateArrival("", false)));

    // Remarks (optional)
    T1_CHECK(validateRemarks("").ok);
    T1_CHECK(validateRemarks("Box is dented").ok);
    T1_CHECK(failsAsInvalid(validateRemarks("a,b")));
    T1_CHECK(failsAsInvalid(validateRemarks(string(81, 'a'))));
    T1_CHECK(validateRemarks(string(80, 'a')).ok);
}

// ---------------------------------------------------------------- ParcelList
ParcelList makeTwoItemList(Parcel* a, Parcel* b) {
    ParcelList list(2);
    list.items[0] = a;
    list.items[1] = b;
    return list;
}

void testParcelList() {
    {
        ParcelList empty(0);
        T1_CHECK(empty.count == 0);
        T1_CHECK(empty.items == nullptr);
        T1_CHECK(empty.at(0) == nullptr);
    }
    {
        ParcelList negative(-3);
        T1_CHECK(negative.count == 0 && negative.items == nullptr);
    }
    {
        Parcel parcels[5];
        ParcelList list(5);
        T1_CHECK(list.count == 5);
        T1_CHECK(list.at(0) == nullptr);   // starts as nullptr
        for (int i = 0; i < 5; ++i) {
            list.items[i] = &parcels[i];
        }
        T1_CHECK(list.at(0) == &parcels[0]);
        T1_CHECK(list.at(4) == &parcels[4]);
        T1_CHECK(list.at(5) == nullptr);
        T1_CHECK(list.at(-1) == nullptr);
    }   // list destructor frees the array only; 'parcels' are destroyed normally by the block
    {
        // A list returned from a function is handed over (moved), not copied: the pointer array is
        // freed exactly once, by the final owner.
        Parcel first;
        Parcel second;
        ParcelList returned = makeTwoItemList(&first, &second);
        T1_CHECK(returned.count == 2 && returned.at(0) == &first && returned.at(1) == &second);
    }
    Parcel p;   // defaults
    T1_CHECK(p.status == ParcelStatus::Received && p.route == Route::None && p.type == ParcelType::Standard);
}

// ---------------------------------------------------------------- LinkedQueue
void fillQueue(LinkedQueue<int>& q, int from, int to) {
    for (int i = from; i <= to; ++i) {
        q.enqueue(i);
    }
}

// Empties the queue and checks that it held exactly expected[0..n-1] in that order.
bool drainEquals(LinkedQueue<int>& q, const int* expected, int n) {
    int out = 0;
    for (int i = 0; i < n; ++i) {
        if (!q.dequeue(out) || out != expected[i]) {
            return false;
        }
    }
    return q.isEmpty() && q.size() == 0;
}

void testLinkedQueue() {
    LinkedQueue<int> q;
    int out = -7;
    T1_CHECK(q.isEmpty() && q.size() == 0);
    T1_CHECK(!q.dequeue(out) && !q.peek(out) && out == -7);   // empty: false and out untouched

    for (int i = 0; i < 100; ++i) {
        T1_CHECK(q.enqueue(i) && q.size() == i + 1);
    }
    T1_CHECK(q.peek(out) && out == 0 && q.size() == 100);     // peek does not remove
    for (int i = 0; i < 100; ++i) {                           // FIFO order
        T1_CHECK(q.dequeue(out) && out == i && q.size() == 99 - i);
    }
    T1_CHECK(q.isEmpty() && !q.dequeue(out));
    T1_CHECK(q.enqueue(5) && q.peek(out) && out == 5 && q.dequeue(out) && q.isEmpty());   // tail was reset

    // remove: head, tail, middle, only element, missing value, duplicates
    const int noHead[] = {2, 3, 4, 5};
    fillQueue(q, 1, 5);
    T1_CHECK(q.remove(1) && q.size() == 4 && drainEquals(q, noHead, 4));
    const int noTail[] = {1, 2, 3, 4, 9};
    fillQueue(q, 1, 5);
    T1_CHECK(q.remove(5) && q.enqueue(9) && drainEquals(q, noTail, 5));   // enqueue after removing the tail
    const int noMiddle[] = {1, 2, 4, 5};
    fillQueue(q, 1, 5);
    T1_CHECK(q.remove(3) && drainEquals(q, noMiddle, 4));
    q.enqueue(7);
    T1_CHECK(q.remove(7) && q.isEmpty() && q.size() == 0 && !q.peek(out));
    T1_CHECK(q.enqueue(8) && q.dequeue(out) && out == 8);                  // works after removing the only element
    fillQueue(q, 1, 3);
    T1_CHECK(!q.remove(99) && q.size() == 3);                              // missing value: nothing changes
    T1_CHECK(q.contains(2) && !q.contains(99));
    q.clear();
    T1_CHECK(q.isEmpty() && !q.contains(1));
    const int firstDuplicate[] = {2, 1};
    q.enqueue(1);
    q.enqueue(2);
    q.enqueue(1);
    T1_CHECK(q.remove(1) && drainEquals(q, firstDuplicate, 2));            // only the FIRST match goes

    // forEach: front-to-back order, queue unchanged
    int seen[5];
    int count = 0;
    fillQueue(q, 10, 14);
    q.forEach([&](const int& v) { seen[count++] = v; });
    T1_CHECK(count == 5 && seen[0] == 10 && seen[4] == 14 && q.size() == 5);
    q.clear();

    LinkedQueue<string> words;   // a non-trivial element type
    string word;
    words.enqueue("first");
    words.enqueue("second");
    T1_CHECK(words.remove("first") && words.dequeue(word) && word == "second" && words.isEmpty());
}

// ---------------------------------------------------------------- LinkedStack
void testLinkedStack() {
    LinkedStack<int> s;
    int out = -7;
    T1_CHECK(s.isEmpty() && s.size() == 0);
    T1_CHECK(!s.pop(out) && !s.peek(out) && out == -7);       // empty: false and out untouched

    for (int i = 0; i < 100; ++i) {
        T1_CHECK(s.push(i) && s.size() == i + 1);
    }
    T1_CHECK(s.peek(out) && out == 99 && s.size() == 100);    // peek does not remove
    for (int i = 99; i >= 0; --i) {                           // LIFO order
        T1_CHECK(s.pop(out) && out == i && s.size() == i);
    }
    T1_CHECK(s.isEmpty() && !s.pop(out));

    // forEachTopDown: visits top first, then restores the original order
    int seen[5];
    int count = 0;
    for (int i = 1; i <= 5; ++i) {
        s.push(i);
    }
    forEachTopDown(s, [&](const int& v) { seen[count++] = v; });
    T1_CHECK(count == 5 && seen[0] == 5 && seen[1] == 4 && seen[4] == 1);
    T1_CHECK(s.size() == 5 && s.peek(out) && out == 5);
    for (int expected = 5; expected >= 1; --expected) {       // pop order unchanged by the traversal
        T1_CHECK(s.pop(out) && out == expected);
    }
    count = 0;
    forEachTopDown(s, [&](const int&) { ++count; });          // empty stack: fn never called
    T1_CHECK(count == 0 && s.isEmpty());

    s.push(1);
    s.push(2);
    s.clear();
    T1_CHECK(s.isEmpty() && s.size() == 0 && !s.pop(out));

    LinkedStack<string> words;
    string word;
    words.push("a");
    words.push("b");
    T1_CHECK(words.peek(word) && word == "b" && words.pop(word) && words.pop(word) && word == "a");
}

// ---------------------------------------------------------------- CircularQueue
void testCircularQueue() {
    CircularQueue<int> c(4);
    int out = -7;
    T1_CHECK(c.capacity() == 4 && c.size() == 0 && c.isEmpty() && !c.isFull());
    T1_CHECK(!c.dequeue(out) && !c.peek(out) && !c.getAt(0, out) && out == -7);

    for (int i = 1; i <= 4; ++i) {
        T1_CHECK(c.enqueue(i) && c.size() == i);
    }
    T1_CHECK(c.isFull() && !c.enqueue(5) && c.size() == 4);   // full: rejected, nothing changed
    T1_CHECK(c.peek(out) && out == 1);
    T1_CHECK(c.dequeue(out) && out == 1 && c.dequeue(out) && out == 2);
    T1_CHECK(c.enqueue(5) && c.enqueue(6) && c.isFull());     // these two wrap around the end of the array
    const int expectedOrder[] = {3, 4, 5, 6};
    for (int i = 0; i < 4; ++i) {
        T1_CHECK(c.getAt(i, out) && out == expectedOrder[i]);
    }
    T1_CHECK(!c.getAt(4, out) && !c.getAt(-1, out));
    for (int i = 0; i < 4; ++i) {
        T1_CHECK(c.dequeue(out) && out == expectedOrder[i]);
    }
    T1_CHECK(c.isEmpty() && c.size() == 0);

    // enqueueOverwrite keeps the newest N
    CircularQueue<int> recent(3);
    for (int i = 1; i <= 5; ++i) {
        recent.enqueueOverwrite(i);
    }
    T1_CHECK(recent.size() == 3 && recent.isFull());
    T1_CHECK(recent.getAt(0, out) && out == 3 && recent.getAt(1, out) && out == 4 && recent.getAt(2, out) && out == 5);

    // capacity 1 (also the clamp for capacity < 1)
    CircularQueue<int> one(1);
    one.enqueueOverwrite(1);
    one.enqueueOverwrite(2);
    T1_CHECK(one.size() == 1 && one.peek(out) && out == 2);
    T1_CHECK(one.dequeue(out) && out == 2 && one.isEmpty() && one.enqueue(3) && !one.enqueue(4));
    CircularQueue<int> clamped(0);
    T1_CHECK(clamped.capacity() == 1);

    // 10,000 enqueue/dequeue cycles: the indexes wrap many times and the order never drifts
    CircularQueue<int> ring(5);
    int nextIn = 0;
    int nextOut = 0;
    bool ok = true;
    for (int i = 0; i < 3; ++i) {
        ring.enqueue(nextIn++);
    }
    for (int cycle = 0; cycle < 10000; ++cycle) {
        ring.enqueue(nextIn++);
        if (!ring.dequeue(out) || out != nextOut++ || ring.size() != 3) {
            ok = false;
        }
    }
    T1_CHECK(ok);

    ring.clear();
    T1_CHECK(ring.isEmpty() && ring.enqueue(42) && ring.peek(out) && out == 42);   // reusable after clear

    CircularQueue<string> words(2);
    string word;
    words.enqueueOverwrite("a");
    words.enqueueOverwrite("b");
    words.enqueueOverwrite("c");
    T1_CHECK(words.getAt(0, word) && word == "b" && words.getAt(1, word) && word == "c");
}

// ---------------------------------------------------------------- PriorityQueue
// Tiny pseudo-random generator (fixed seed => the same numbers on every run and every compiler).
class Lcg {
public:
    explicit Lcg(unsigned seed) : m_state(seed) {}
    int next(int range) {
        m_state = m_state * 1664525u + 1013904223u;
        return static_cast<int>((m_state >> 8) % static_cast<unsigned>(range));
    }

private:
    unsigned m_state;
};

bool smallerFirst(const int& a, const int& b) { return a < b; }
bool largerFirst(const int& a, const int& b) { return a > b; }

struct Job {
    int level;
    int seq;
};
bool operator==(const Job& a, const Job& b) { return a.level == b.level && a.seq == b.seq; }
// Lower level first; inside a level, lower seq first (a total order, like the parcel comparator).
bool jobHigher(const Job& a, const Job& b) {
    return a.level != b.level ? a.level < b.level : a.seq < b.seq;
}

// Extracts everything and checks the values come out in non-decreasing (or non-increasing) order.
bool extractsInOrder(PriorityQueue<int>& pq, bool ascending, int expectedCount) {
    int previous = 0;
    int value = 0;
    int count = 0;
    while (pq.extractTop(value)) {
        if (count > 0 && (ascending ? value < previous : value > previous)) {
            return false;
        }
        previous = value;
        ++count;
    }
    return count == expectedCount && pq.isEmpty();
}

// Empties the queue and checks that it held exactly expected[0..n-1] in that order.
bool drainEquals(PriorityQueue<int>& pq, const int* expected, int n) {
    int value = 0;
    for (int i = 0; i < n; ++i) {
        if (!pq.extractTop(value) || value != expected[i]) {
            return false;
        }
    }
    return pq.isEmpty();
}

void fillSeven(PriorityQueue<int>& pq) {
    const int values[] = {5, 3, 8, 1, 9, 2, 7};
    for (int i = 0; i < 7; ++i) {
        pq.insert(values[i]);
    }
}

void testPriorityQueue() {
    Lcg random(12345);
    int out = -7;

    // 1000 random values come out sorted, with and without many duplicates.
    PriorityQueue<int> pq(smallerFirst);
    for (int i = 0; i < 1000; ++i) {
        T1_CHECK(pq.insert(random.next(100000)));
    }
    T1_CHECK(pq.size() == 1000 && !pq.isEmpty());
    T1_CHECK(extractsInOrder(pq, true, 1000));
    for (int i = 0; i < 1000; ++i) {
        pq.insert(random.next(10));
    }
    T1_CHECK(extractsInOrder(pq, true, 1000));

    // The comparator really drives the order: larger-first gives the reverse.
    PriorityQueue<int> maxFirst(largerFirst);
    for (int i = 0; i < 500; ++i) {
        maxFirst.insert(random.next(1000));
    }
    T1_CHECK(extractsInOrder(maxFirst, false, 500));

    // A struct with a two-part comparator: equal levels come out in seq order.
    PriorityQueue<Job> jobs(jobHigher);
    for (int seq = 0; seq < 60; ++seq) {
        const Job job = {random.next(3), seq};
        jobs.insert(job);
    }
    Job previousJob = {-1, -1};
    Job job = {0, 0};
    bool jobsOrdered = true;
    int jobCount = 0;
    while (jobs.extractTop(job)) {
        if (jobCount > 0 && !jobHigher(previousJob, job)) {
            jobsOrdered = false;   // each job must be strictly after the previous one
        }
        previousJob = job;
        ++jobCount;
    }
    T1_CHECK(jobsOrdered && jobCount == 60);

    // peekTop does not remove; extractTop and peekTop on an empty queue fail without touching out.
    PriorityQueue<int> small(smallerFirst, 2);   // initial capacity 2: growth is exercised below
    out = -7;
    T1_CHECK(!small.extractTop(out) && !small.peekTop(out) && out == -7);
    small.insert(4);
    small.insert(2);
    T1_CHECK(small.peekTop(out) && out == 2 && small.size() == 2);
    for (int i = 0; i < 50; ++i) {
        T1_CHECK(small.insert(random.next(1000)));   // grows from 2 to 64 slots
    }
    T1_CHECK(small.size() == 52 && extractsInOrder(small, true, 52));

    // clear then reuse
    small.insert(1);
    small.insert(2);
    small.clear();
    T1_CHECK(small.isEmpty() && small.size() == 0 && !small.peekTop(out));
    small.insert(9);
    small.insert(3);
    T1_CHECK(small.peekTop(out) && out == 3 && small.size() == 2);

    // remove: top, a middle element, the largest, the only element, a missing value
    PriorityQueue<int> r(smallerFirst);
    const int withoutTop[] = {2, 3, 5, 7, 8, 9};
    fillSeven(r);
    T1_CHECK(r.remove(1) && r.size() == 6 && drainEquals(r, withoutTop, 6));
    const int withoutMiddle[] = {1, 2, 3, 7, 8, 9};
    fillSeven(r);
    T1_CHECK(r.remove(5) && drainEquals(r, withoutMiddle, 6));
    const int withoutLargest[] = {1, 2, 3, 5, 7, 8};
    fillSeven(r);
    T1_CHECK(r.remove(9) && drainEquals(r, withoutLargest, 6));
    r.insert(42);
    T1_CHECK(r.remove(42) && r.isEmpty() && !r.peekTop(out));
    T1_CHECK(r.insert(6) && r.peekTop(out) && out == 6);                    // still works afterwards
    r.clear();
    fillSeven(r);
    T1_CHECK(!r.remove(99) && r.size() == 7 && r.contains(8) && !r.contains(99));
    r.clear();

    // A removal that REQUIRES the sift-up repair. Inserting 1,4,2,5,6,7,3 gives the heap array
    // [1,4,2,5,6,7,3]. Removing 5 moves the last element (3) into 5's slot, under the parent 4; since
    // 3 < 4 it must move UP. Without the sift-up the order would come out as 1,2,4,3,6,7.
    const int siftUpInput[] = {1, 4, 2, 5, 6, 7, 3};
    const int afterSiftUpRemove[] = {1, 2, 3, 4, 6, 7};
    for (int i = 0; i < 7; ++i) {
        r.insert(siftUpInput[i]);
    }
    T1_CHECK(r.remove(5) && drainEquals(r, afterSiftUpRemove, 6));

    // Many removals: every second value is removed (this exercises both sift-up and sift-down repairs);
    // the rest must still come out in order and the removed ones must be gone.
    PriorityQueue<int> many(smallerFirst);
    for (int i = 0; i < 200; ++i) {
        many.insert((i * 7919) % 10007);   // 200 distinct values in scrambled order
    }
    bool removedOk = true;
    for (int i = 0; i < 200; i += 2) {
        const int value = (i * 7919) % 10007;
        removedOk = removedOk && many.remove(value) && !many.contains(value);
    }
    T1_CHECK(removedOk && many.size() == 100 && extractsInOrder(many, true, 100));

    // toSortedArray: right order, and the queue itself is unchanged
    PriorityQueue<int> t(smallerFirst);
    fillSeven(t);
    int count = 0;
    int* sorted = t.toSortedArray(count);
    const int expectedAll[] = {1, 2, 3, 5, 7, 8, 9};
    bool sameArray = sorted != nullptr && count == 7;
    for (int i = 0; sameArray && i < 7; ++i) {
        sameArray = sorted[i] == expectedAll[i];
    }
    T1_CHECK(sameArray);
    delete[] sorted;
    T1_CHECK(t.size() == 7 && t.peekTop(out) && out == 1);
    T1_CHECK(drainEquals(t, expectedAll, 7));                                // same extraction order as before
    count = 99;
    T1_CHECK(t.toSortedArray(count) == nullptr && count == 0);               // empty queue
}

// ---------------------------------------------------------------- MergeSort
struct KeyedItem {
    int key;
    int originalIndex;
};
bool lessByKey(const KeyedItem& a, const KeyedItem& b) { return a.key < b.key; }

void testMergeSort() {
    Lcg random(777);
    int sample[5] = {3, 1, 2, 5, 4};

    // empty and single-element inputs, nullptr
    mergeSort<int>(nullptr, 0, smallerFirst);
    mergeSort<int>(nullptr, 5, smallerFirst);
    mergeSort(sample, 0, smallerFirst);
    mergeSort(sample, 1, smallerFirst);
    T1_CHECK(sample[0] == 3 && sample[1] == 1);   // untouched
    T1_CHECK(isSorted(sample, 0, smallerFirst) && isSorted(sample, 1, smallerFirst));
    T1_CHECK(!isSorted(sample, 5, smallerFirst));

    mergeSort(sample, 5, smallerFirst);
    T1_CHECK(isSorted(sample, 5, smallerFirst) && sample[0] == 1 && sample[4] == 5);

    int sortedInput[10];
    int reversed[10];
    int allEqual[10];
    for (int i = 0; i < 10; ++i) {
        sortedInput[i] = i;
        reversed[i] = 9 - i;
        allEqual[i] = 7;
    }
    mergeSort(sortedInput, 10, smallerFirst);
    mergeSort(reversed, 10, smallerFirst);
    mergeSort(allEqual, 10, smallerFirst);
    bool expected = true;
    for (int i = 0; i < 10; ++i) {
        expected = expected && sortedInput[i] == i && reversed[i] == i && allEqual[i] == 7;
    }
    T1_CHECK(expected);

    // 500 random values: sorted, and the same values (compare sums) - nothing lost or invented
    int randomValues[500];
    long sumBefore = 0;
    for (int i = 0; i < 500; ++i) {
        randomValues[i] = random.next(1000);
        sumBefore += randomValues[i];
    }
    mergeSort(randomValues, 500, smallerFirst);
    long sumAfter = 0;
    for (int i = 0; i < 500; ++i) {
        sumAfter += randomValues[i];
    }
    T1_CHECK(isSorted(randomValues, 500, smallerFirst) && sumBefore == sumAfter);

    int descending[6] = {4, 9, 1, 7, 3, 8};
    mergeSort(descending, 6, largerFirst);
    T1_CHECK(isSorted(descending, 6, largerFirst) && descending[0] == 9 && descending[5] == 1);

    // Stability: sort by key only; items with equal keys must keep their original index order.
    KeyedItem items[300];
    for (int i = 0; i < 300; ++i) {
        items[i].key = random.next(5);
        items[i].originalIndex = i;
    }
    mergeSort(items, 300, lessByKey);
    bool stable = isSorted(items, 300, lessByKey);
    for (int i = 1; i < 300; ++i) {
        if (items[i].key == items[i - 1].key && items[i].originalIndex < items[i - 1].originalIndex) {
            stable = false;
        }
    }
    T1_CHECK(stable);
}

// ---------------------------------------------------------------- ParcelRegistry
Parcel* makeParcel(const string& id) {
    Parcel* p = new Parcel();
    p->parcelId = id;
    return p;
}

bool isPrimeNumber(int n) {
    if (n < 2) {
        return false;
    }
    for (int divisor = 2; divisor * divisor <= n; ++divisor) {
        if (n % divisor == 0) {
            return false;
        }
    }
    return true;
}

bool lessParcelId(Parcel* const& a, Parcel* const& b) { return a->parcelId < b->parcelId; }

void testParcelRegistry() {
    // Empty registry
    {
        ParcelRegistry empty;
        ParcelList none = empty.snapshot();
        T1_CHECK(empty.isEmpty() && empty.size() == 0);
        T1_CHECK(empty.find("P1001") == nullptr && !empty.remove("P1001") && !empty.insert(nullptr));
        T1_CHECK(none.count == 0 && none.items == nullptr);
        T1_CHECK(empty.bucketCount() == 31 && empty.usedBuckets() == 0 && empty.longestChain() == 0);
        T1_CHECK(empty.loadFactor() == 0.0);
    }

    // Insert / find / remove a handful, duplicates, case-insensitivity
    {
        ParcelRegistry reg;
        Parcel* stored[5];
        for (int i = 0; i < 5; ++i) {
            stored[i] = makeParcel(formatParcelId(1001 + i));
            T1_CHECK(reg.insert(stored[i]));
        }
        T1_CHECK(reg.size() == 5 && !reg.isEmpty());
        for (int i = 0; i < 5; ++i) {
            T1_CHECK(reg.find(formatParcelId(1001 + i)) == stored[i]);
        }
        T1_CHECK(reg.find("p1001") == stored[0]);     // lookups ignore case
        T1_CHECK(reg.find("P9999") == nullptr);

        // A rejected insert leaves the parcel with the caller, who must delete it. (If a bug made the
        // registry accept it, the test must NOT delete it: the registry would own it and free it too.)
        Parcel* duplicate = makeParcel("P1003");
        const bool duplicateRejected = !reg.insert(duplicate);
        T1_CHECK(duplicateRejected && reg.size() == 5 && reg.find("P1003") == stored[2]);
        if (duplicateRejected) {
            duplicate->remarks = "still mine";         // still ours, so writing to it is safe
            T1_CHECK(duplicate->remarks == "still mine");
            delete duplicate;
        }
        Parcel* lowerCaseDuplicate = makeParcel("p1002");
        const bool lowerCaseRejected = !reg.insert(lowerCaseDuplicate);   // another case is still a duplicate
        T1_CHECK(lowerCaseRejected);
        if (lowerCaseRejected) {
            delete lowerCaseDuplicate;
        }

        T1_CHECK(reg.remove("P1002") && reg.size() == 4 && reg.find("P1002") == nullptr);
        T1_CHECK(!reg.remove("P1002"));                // already gone
        T1_CHECK(reg.remove("p1001") && reg.size() == 3);   // remove ignores case too
        Parcel* lower = makeParcel("p7777");
        T1_CHECK(reg.insert(lower) && reg.find("P7777") == lower);
    }   // the destructor deletes every parcel still stored (the leak report would show a miss)

    // 500 generated IDs: growth keeps the load factor low and loses nothing
    {
        ParcelRegistry reg;
        bool allInserted = true;
        for (int i = 0; i < 500; ++i) {
            allInserted = allInserted && reg.insert(makeParcel(formatParcelId(1001 + i)));
        }
        T1_CHECK(allInserted && reg.size() == 500);
        bool allFound = true;
        for (int i = 0; i < 500; ++i) {
            const string id = formatParcelId(1001 + i);
            const Parcel* found = reg.find(id);
            allFound = allFound && found != nullptr && found->parcelId == id;
        }
        T1_CHECK(allFound);
        T1_CHECK(reg.loadFactor() <= HASH_MAX_LOAD);
        T1_CHECK(reg.bucketCount() > HASH_INITIAL_BUCKETS && isPrimeNumber(reg.bucketCount()));
        T1_CHECK(reg.longestChain() >= 1 && reg.longestChain() <= 12);   // a sane hash spreads the IDs
        T1_CHECK(reg.usedBuckets() >= 1 && reg.usedBuckets() <= 500);

        ParcelList all = reg.snapshot();                 // no duplicates: sort the pointers, compare neighbours
        T1_CHECK(all.count == 500);
        mergeSort(all.items, all.count, lessParcelId);
        bool distinct = true;
        for (int i = 1; i < all.count; ++i) {
            distinct = distinct && all.at(i)->parcelId != all.at(i - 1)->parcelId;
        }
        T1_CHECK(distinct);

        bool allRemoved = true;                          // remove everything: empty again, then reusable
        for (int i = 0; i < 500; ++i) {
            allRemoved = allRemoved && reg.remove(formatParcelId(1001 + i));
        }
        T1_CHECK(allRemoved && reg.isEmpty() && reg.snapshot().count == 0 && reg.usedBuckets() == 0);
        T1_CHECK(reg.insert(makeParcel("P1001")) && reg.find("P1001") != nullptr && reg.size() == 1);
    }

    // Collisions: four IDs that really share one bucket (found with bucketIndexOf, no rehash needed)
    {
        ParcelRegistry probe;
        const int target = probe.bucketIndexOf("P2000");
        string colliding[4];
        int found = 0;
        for (int n = 2000; n < 20000 && found < 4; ++n) {
            const string id = formatParcelId(n);
            if (probe.bucketIndexOf(id) == target) {
                colliding[found++] = id;
            }
        }
        T1_CHECK(found == 4);

        ParcelRegistry reg;
        for (int i = 0; i < 4; ++i) {
            reg.insert(makeParcel(colliding[i]));
        }
        T1_CHECK(reg.bucketCount() == 31 && reg.longestChain() == 4 && reg.usedBuckets() == 1);
        // Newest is inserted at the head: chain = colliding[3] (head), [2], [1], [0] (tail).
        T1_CHECK(reg.remove(colliding[3]));                                        // head of the chain
        T1_CHECK(reg.find(colliding[0]) && reg.find(colliding[1]) && reg.find(colliding[2]));
        T1_CHECK(reg.find(colliding[3]) == nullptr);
        T1_CHECK(reg.remove(colliding[1]));                                        // middle of the chain
        T1_CHECK(reg.find(colliding[0]) && reg.find(colliding[2]) && reg.find(colliding[1]) == nullptr);
        T1_CHECK(reg.remove(colliding[0]));                                        // tail of the chain
        T1_CHECK(reg.find(colliding[2]) && reg.size() == 1 && reg.longestChain() == 1);
        T1_CHECK(reg.remove(colliding[2]) && reg.isEmpty() && reg.usedBuckets() == 0);
    }

    // A tiny table must grow without losing or moving any parcel
    {
        ParcelRegistry tiny(1);
        T1_CHECK(tiny.bucketCount() == 2);               // 1 is rounded up to the next prime
        Parcel* kept[20];
        bool inserted = true;
        for (int i = 0; i < 20; ++i) {
            kept[i] = makeParcel(formatParcelId(3000 + i));
            inserted = inserted && tiny.insert(kept[i]);
        }
        T1_CHECK(inserted && tiny.size() == 20 && tiny.bucketCount() > 2);
        T1_CHECK(tiny.loadFactor() <= HASH_MAX_LOAD && isPrimeNumber(tiny.bucketCount()));
        bool samePointers = true;                        // rehash re-links nodes only; parcels stay put
        for (int i = 0; i < 20; ++i) {
            samePointers = samePointers && tiny.find(formatParcelId(3000 + i)) == kept[i];
        }
        T1_CHECK(samePointers);
    }

    // clear(): deletes the parcels, keeps the registry usable; snapshot holds the real pointers
    {
        ParcelRegistry reg;
        Parcel* kept[10];
        for (int i = 0; i < 10; ++i) {
            kept[i] = makeParcel(formatParcelId(4000 + i));
            reg.insert(kept[i]);
        }
        ParcelList snap = reg.snapshot();
        bool allKnown = snap.count == 10;
        for (int i = 0; i < snap.count; ++i) {
            allKnown = allKnown && reg.find(snap.at(i)->parcelId) == snap.at(i);
        }
        T1_CHECK(allKnown);
        reg.clear();
        T1_CHECK(reg.isEmpty() && reg.find("P4000") == nullptr && reg.usedBuckets() == 0);
        T1_CHECK(reg.insert(makeParcel("P4000")) && reg.size() == 1);
    }
}

// ---------------------------------------------------------------- RecipientDirectory
RecipientRecord makeRecipient(const string& id, const string& name) {
    const RecipientRecord record = {id, name, "STU9001", "Student", "x@example.edu"};
    return record;
}

const char* const TEMP_RECIPIENT_FILE = "tests/outputs/selftest_recipients.csv";

void testRecipientDirectory() {
    RecipientDirectory dir;
    T1_CHECK(dir.size() == 0 && dir.find("REC001") == nullptr);
    T1_CHECK(dir.add(makeRecipient("rec001", "  Alicia   Tan ")).ok && dir.size() == 1);
    const RecipientRecord* found = dir.find("REC001");
    T1_CHECK(found != nullptr && found->recipientId == "REC001" && found->recipientName == "Alicia Tan");
    T1_CHECK(dir.find("rec001") == found);                                       // find ignores case
    T1_CHECK(dir.add(makeRecipient("R000000", "Lim Shu Ye")).ok && dir.size() == 2);   // brief-style ID
    T1_CHECK(!dir.add(makeRecipient("REC001", "Someone Else")).ok && dir.size() == 2); // duplicate ID
    T1_CHECK(!dir.add(makeRecipient("rec001", "Someone Else")).ok);                    // duplicate, other case
    T1_CHECK(!dir.add(makeRecipient("R12", "Valid Name")).ok);                         // bad ID
    T1_CHECK(!dir.add(makeRecipient("REC002", "J0hn")).ok);                            // bad name
    RecipientRecord commaEmail = makeRecipient("REC003", "Valid Name");
    commaEmail.contactEmail = "a,b@example.edu";
    T1_CHECK(!dir.add(commaEmail).ok && dir.size() == 2);                              // comma would break the CSV

    int visited = 0;
    string order;
    dir.forEach([&](const RecipientRecord& r) { ++visited; order += r.recipientId + ";"; });
    T1_CHECK(visited == 2 && order == "REC001;R000000;");                              // list keeps insertion order

    // Save and load round trip through a temporary file (never the real data file)
    T1_CHECK(dir.saveToCsv(TEMP_RECIPIENT_FILE).ok);
    RecipientDirectory loadedDir;
    int loaded = 0;
    int skipped = 0;
    T1_CHECK(loadedDir.loadFromCsv(TEMP_RECIPIENT_FILE, loaded, skipped).ok && loaded == 2 && skipped == 0);
    const RecipientRecord* again = loadedDir.find("R000000");
    T1_CHECK(again != nullptr && again->recipientName == "Lim Shu Ye" && again->studentOrStaffId == "STU9001");

    // Bad rows are skipped and counted; the header and blank lines are ignored
    {
        ofstream out(TEMP_RECIPIENT_FILE);
        out << "recipientId,recipientName,studentOrStaffId,recipientType,contactEmail\r\n"
            << "REC010,Good Name,STU1,Student,a@b.c\r\n"
            << "\r\n"
            << "REC011,Too,Few,Columns\r\n"
            << "REC010,Duplicate Id,STU2,Student,a@b.c\r\n"
            << "BAD,Bad Id,STU3,Student,a@b.c\r\n"
            << "REC012,Another Good,STU4,Staff,\r\n";
    }
    T1_CHECK(loadedDir.loadFromCsv(TEMP_RECIPIENT_FILE, loaded, skipped).ok);
    T1_CHECK(loaded == 2 && skipped == 3 && loadedDir.size() == 2 && loadedDir.find("REC012") != nullptr);
    std::remove(TEMP_RECIPIENT_FILE);

    // A missing file is not an error: the directory is just empty
    T1_CHECK(loadedDir.loadFromCsv("tests/outputs/no_such_file.csv", loaded, skipped).ok);
    T1_CHECK(loaded == 0 && skipped == 0 && loadedDir.size() == 0);
    dir.clear();
    T1_CHECK(dir.size() == 0 && dir.find("REC001") == nullptr);
}

// ---------------------------------------------------------------- Registration
NewParcelInput makeInput(const string& recipientId, const string& name) {
    NewParcelInput in;
    in.recipientId = recipientId;
    in.recipientName = name;
    in.deliveryCompany = "DHL eCommerce";
    in.type = ParcelType::Standard;
    in.arrivalDateTime = "2025-01-04T10:00:00Z";
    return in;
}

int countLines(const string& text) {
    int lines = 1;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\n') {
            ++lines;
        }
    }
    return lines;
}

void testRegistration() {
    const Parcel* created = nullptr;

    // A valid registration: fields cleaned and stored, in registry, intake queue and recent buffer
    {
        ParcelService service;
        NewParcelInput in = makeInput("rec901", "  Tan   Ah Kow ");
        in.parcelId = " p5000 ";
        in.deliveryCompany = "  Pos   Laju ";
        in.type = ParcelType::Fragile;
        const OpResult result = service.registerParcel(in, created);
        T1_CHECK(result.ok && created != nullptr);
        T1_CHECK(created != nullptr && created->parcelId == "P5000" && created->recipientId == "REC901" &&
                 created->recipientName == "Tan Ah Kow" && created->deliveryCompany == "Pos Laju" &&
                 created->type == ParcelType::Fragile && created->arrivalDateTime == "2025-01-04T10:00:00Z");
        T1_CHECK(created != nullptr && created->status == ParcelStatus::Received && created->route == Route::None &&
                 isValidIsoUtc(created->lastUpdated));
        T1_CHECK(service.totalParcels() == 1 && service.intakeCount() == 1 && service.findById("p5000") == created);
        const ParcelList recent = service.recentRegistrations();
        T1_CHECK(recent.count == 1 && recent.at(0) == created);
    }

    // Blank ID = generated: P1001, P1002, ... valid and unique; blank arrival = now
    {
        ParcelService service;
        bool idsOk = true;
        for (int i = 0; i < 5; ++i) {
            NewParcelInput in = makeInput("REC901", "Tan Ah Kow");
            in.arrivalDateTime = "";
            idsOk = idsOk && service.registerParcel(in, created).ok && created != nullptr &&
                    created->parcelId == formatParcelId(1001 + i) && validateParcelId(created->parcelId).ok &&
                    isValidIsoUtc(created->arrivalDateTime);
        }
        T1_CHECK(idsOk && service.totalParcels() == 5);
    }

    // Both ID styles accepted by hand; ID counter skips existing IDs and ignores brief-style IDs
    {
        ParcelService service;
        NewParcelInput in = makeInput("REC901", "Tan Ah Kow");
        T1_CHECK(service.registerParcel(in, created).ok && created->parcelId == "P1001");   // auto
        T1_CHECK(service.registerParcel(in, created).ok && created->parcelId == "P1002");   // auto
        in.parcelId = "p1003";
        T1_CHECK(service.registerParcel(in, created).ok && created->parcelId == "P1003");   // manual team style
        in.parcelId = "P000001AA";
        T1_CHECK(service.registerParcel(in, created).ok && created->parcelId == "P000001AA");   // brief style
        in.parcelId = "";
        T1_CHECK(service.registerParcel(in, created).ok && created->parcelId == "P1004");   // skipped P1003
        in.parcelId = "P2000";
        T1_CHECK(service.registerParcel(in, created).ok);                                   // jump ahead by hand
        in.parcelId = "";
        T1_CHECK(service.registerParcel(in, created).ok && created->parcelId == "P2001");   // max + 1
        T1_CHECK(service.generateParcelId() == "P2002" && service.generateParcelId() == "P2002");   // next free, not consumed
        in = makeInput("R000000", "Lim Shu Ye");                                            // brief-style recipient
        T1_CHECK(service.registerParcel(in, created).ok && created->recipientId == "R000000");
    }

    // Duplicate Parcel IDs are rejected and nothing changes (also in another letter case)
    {
        ParcelService service;
        NewParcelInput in = makeInput("REC901", "Tan Ah Kow");
        in.parcelId = "P1500";
        T1_CHECK(service.registerParcel(in, created).ok);
        const Parcel* first = created;
        T1_CHECK(!service.registerParcel(in, created).ok && created == nullptr);
        in.parcelId = "p1500";
        const OpResult duplicate = service.registerParcel(in, created);
        T1_CHECK(!duplicate.ok && containsIgnoreCase(duplicate.message, "already registered"));
        T1_CHECK(service.totalParcels() == 1 && service.intakeCount() == 1 && service.recentRegistrations().count == 1);
        T1_CHECK(service.findById("P1500") == first);
    }

    // Missing information: every blank mandatory field is named in the message; nothing is created
    {
        ParcelService service;
        NewParcelInput noRecipientId = makeInput("", "Tan Ah Kow");
        NewParcelInput noName = makeInput("REC901", "   ");
        NewParcelInput noCompany = makeInput("REC901", "Tan Ah Kow");
        noCompany.deliveryCompany = "";
        const OpResult a = service.registerParcel(noRecipientId, created);
        const OpResult b = service.registerParcel(noName, created);
        const OpResult c = service.registerParcel(noCompany, created);
        T1_CHECK(!a.ok && containsIgnoreCase(a.message, "Missing information") && containsIgnoreCase(a.message, "Recipient ID"));
        T1_CHECK(!b.ok && containsIgnoreCase(b.message, "Missing information") && containsIgnoreCase(b.message, "Recipient Name"));
        T1_CHECK(!c.ok && containsIgnoreCase(c.message, "Missing information") && containsIgnoreCase(c.message, "Delivery Company"));
        T1_CHECK(service.totalParcels() == 0 && service.intakeCount() == 0 && created == nullptr);
    }

    // Several problems at once give several lines; individual invalid fields are rejected
    {
        ParcelService service;
        NewParcelInput bad = makeInput("BAD", "J0hn");
        bad.parcelId = "X77";
        bad.deliveryCompany = "D";
        bad.arrivalDateTime = "yesterday";
        const OpResult result = service.registerParcel(bad, created);
        T1_CHECK(!result.ok && countLines(result.message) == 5);
        NewParcelInput future = makeInput("REC901", "Tan Ah Kow");
        future.arrivalDateTime = "2100-01-01T00:00:00Z";
        const OpResult futureResult = service.registerParcel(future, created);
        T1_CHECK(!futureResult.ok && containsIgnoreCase(futureResult.message, "future"));
        future.arrivalDateTime = "2025/01/04 10:00";
        T1_CHECK(!service.registerParcel(future, created).ok);
        T1_CHECK(service.totalParcels() == 0);
    }

    // Workbook-style arrival time is accepted and stored in the canonical ISO form
    {
        ParcelService service;
        NewParcelInput in = makeInput("REC901", "Tan Ah Kow");
        in.arrivalDateTime = "2026-11-06 09:15";
        T1_CHECK(service.registerParcel(in, created).ok && created->arrivalDateTime == "2026-11-06T09:15:00Z");
    }

    // No directory loaded: a Recipient ID must keep the same name (any letter case)
    {
        ParcelService service;
        T1_CHECK(!service.hasRecipientDirectory());
        T1_CHECK(service.registerParcel(makeInput("REC901", "Tan Ah Kow"), created).ok);
        T1_CHECK(service.registerParcel(makeInput("REC901", "TAN AH KOW"), created).ok);
        const OpResult clash = service.registerParcel(makeInput("REC901", "Lee Mei Ling"), created);
        T1_CHECK(!clash.ok && containsIgnoreCase(clash.message, "REC901") && service.totalParcels() == 2);
        T1_CHECK(service.registerParcel(makeInput("REC902", "Lee Mei Ling"), created).ok);   // other recipient: fine
    }

    // With the supplied 10-recipient directory loaded
    {
        ParcelService service;
        int loaded = 0;
        int skipped = 0;
        T1_CHECK(service.loadRecipients(RECIPIENT_FILE_PATH, loaded, skipped).ok && loaded == 10 && skipped == 0);
        T1_CHECK(service.hasRecipientDirectory() && service.findRecipient("rec001") != nullptr);
        const OpResult unknown = service.registerParcel(makeInput("REC999", "Nobody Here"), created);
        T1_CHECK(!unknown.ok && containsIgnoreCase(unknown.message, "not in the recipient directory"));
        const OpResult wrongName = service.registerParcel(makeInput("REC001", "Alisha Tan"), created);
        T1_CHECK(!wrongName.ok && containsIgnoreCase(wrongName.message, "Alicia Tan"));
        const OpResult briefStyle = service.registerParcel(makeInput("R000000", "Lim Shu Ye"), created);
        T1_CHECK(!briefStyle.ok && containsIgnoreCase(briefStyle.message, "not in the recipient directory"));
        T1_CHECK(service.totalParcels() == 0);
        T1_CHECK(service.registerParcel(makeInput("rec001", "ALICIA   TAN"), created).ok);   // other case: accepted
        T1_CHECK(created != nullptr && created->recipientId == "REC001" && created->recipientName == "Alicia Tan");
        T1_CHECK(service.loadBuiltInSamples() == 20 && service.totalParcels() == 21);        // samples fit the directory
    }

    // Built-in samples without a directory
    {
        ParcelService service;
        T1_CHECK(service.loadBuiltInSamples() == 20 && service.totalParcels() == 20 && service.intakeCount() == 20);
    }

    // The recent buffer keeps the newest 10 after 25 registrations (oldest dropped); intake keeps all 25
    {
        ParcelService service;
        for (int i = 0; i < 25; ++i) {
            service.registerParcel(makeInput("REC901", "Tan Ah Kow"), created);
        }
        const ParcelList recent = service.recentRegistrations();
        T1_CHECK(recent.count == RECENT_BUFFER_CAPACITY && service.intakeCount() == 25 && service.totalParcels() == 25);
        T1_CHECK(recent.at(0)->parcelId == "P1016" && recent.at(9)->parcelId == "P1025");
    }

    // purgeFromRecent: oldest, middle, newest, a parcel that is not in the buffer
    {
        ParcelService service;
        const Parcel* made[4];
        for (int i = 0; i < 4; ++i) {
            service.registerParcel(makeInput("REC901", "Tan Ah Kow"), created);
            made[i] = created;
        }
        service.purgeFromRecent(const_cast<Parcel*>(made[0]));                   // oldest
        const ParcelList afterOldest = service.recentRegistrations();
        T1_CHECK(afterOldest.count == 3 && afterOldest.at(0) == made[1] && afterOldest.at(2) == made[3]);
        service.purgeFromRecent(const_cast<Parcel*>(made[2]));                   // middle
        const ParcelList afterMiddle = service.recentRegistrations();
        T1_CHECK(afterMiddle.count == 2 && afterMiddle.at(0) == made[1] && afterMiddle.at(1) == made[3]);
        service.purgeFromRecent(const_cast<Parcel*>(made[3]));                   // newest
        const ParcelList afterNewest = service.recentRegistrations();
        T1_CHECK(afterNewest.count == 1 && afterNewest.at(0) == made[1]);
        Parcel stray;
        service.purgeFromRecent(&stray);                                         // not in the buffer: no change
        T1_CHECK(service.recentRegistrations().count == 1);
        service.purgeFromRecent(const_cast<Parcel*>(made[1]));
        T1_CHECK(service.recentRegistrations().count == 0 && service.totalParcels() == 4);   // registry untouched
    }
}

// ---------------------------------------------------------------- Queries & sorting
// A parcel built with brace initialisation (so no test line assigns .status).
Parcel makeSortParcel(const string& id, const string& name, const string& company, const string& arrival,
                      ParcelStatus status) {
    Parcel p = {id, "REC001", name, company, ParcelType::Standard, arrival, status, Route::None, arrival, ""};
    return p;
}

string idsOf(const ParcelList& list) {
    string ids;
    for (int i = 0; i < list.count; ++i) {
        ids += (i > 0 ? "," : "") + list.at(i)->parcelId;
    }
    return ids;
}

// Sorts five hand-made parcels (given in scrambled order) and compares the resulting ID order.
bool sortsTo(SortKey key, bool ascending, const string& expectedIds) {
    // Ties on purpose: "Alice"/"alice" (name), "dhl"/"DHL" and "GDEX"/"gdex" (company), two Pending
    // parcels (status) and two parcels with the same arrival time - the unique ID must settle each tie.
    Parcel e = makeSortParcel("P1005", "dave", "gdex", "2025-01-05T10:00:00Z", ParcelStatus::Cancelled);
    Parcel c = makeSortParcel("P1003", "Alice", "GDEX", "2025-01-02T10:00:00Z", ParcelStatus::Pending);
    Parcel a = makeSortParcel("P1001", "Carol", "dhl", "2025-01-03T10:00:00Z", ParcelStatus::Received);
    Parcel d = makeSortParcel("P1004", "bob", "Campus Express", "2025-01-01T10:00:00Z", ParcelStatus::Pending);
    Parcel b = makeSortParcel("P1002", "alice", "DHL", "2025-01-01T10:00:00Z", ParcelStatus::Collected);
    ParcelList list(5);
    list.items[0] = &e;
    list.items[1] = &c;
    list.items[2] = &a;
    list.items[3] = &d;
    list.items[4] = &b;
    sortParcels(list, key, ascending);
    return idsOf(list) == expectedIds;
}

// True when the list is in order for the comparator (ascending: no item belongs before its predecessor).
bool isOrdered(const ParcelList& list, bool (*less)(Parcel* const&, Parcel* const&), bool ascending) {
    for (int i = 1; i < list.count; ++i) {
        if (ascending ? less(list.at(i), list.at(i - 1)) : less(list.at(i - 1), list.at(i))) {
            return false;
        }
    }
    return true;
}

// For every pair of different parcels exactly one of less(a,b) / less(b,a) is true (a total order).
bool isTotalOrder(const ParcelList& list, bool (*less)(Parcel* const&, Parcel* const&)) {
    for (int i = 0; i < list.count; ++i) {
        for (int j = 0; j < list.count; ++j) {
            if (i != j && less(list.at(i), list.at(j)) == less(list.at(j), list.at(i))) {
                return false;
            }
        }
    }
    return true;
}

void testQueriesAndSorting() {
    // Exact orders for the five hand-made parcels, ascending and descending (descending = reverse)
    T1_CHECK(sortsTo(SortKey::Arrival, true, "P1002,P1004,P1003,P1001,P1005"));
    T1_CHECK(sortsTo(SortKey::Arrival, false, "P1005,P1001,P1003,P1004,P1002"));
    T1_CHECK(sortsTo(SortKey::ParcelId, true, "P1001,P1002,P1003,P1004,P1005"));
    T1_CHECK(sortsTo(SortKey::ParcelId, false, "P1005,P1004,P1003,P1002,P1001"));
    T1_CHECK(sortsTo(SortKey::RecipientName, true, "P1002,P1003,P1004,P1001,P1005"));
    T1_CHECK(sortsTo(SortKey::RecipientName, false, "P1005,P1001,P1004,P1003,P1002"));
    T1_CHECK(sortsTo(SortKey::Company, true, "P1004,P1001,P1002,P1003,P1005"));
    T1_CHECK(sortsTo(SortKey::Company, false, "P1005,P1003,P1002,P1001,P1004"));
    T1_CHECK(sortsTo(SortKey::Status, true, "P1001,P1003,P1004,P1002,P1005"));
    T1_CHECK(sortsTo(SortKey::Status, false, "P1005,P1002,P1004,P1003,P1001"));

    // Sorting an empty list does nothing
    ParcelList nothing(0);
    sortParcels(nothing, SortKey::Status, false);
    T1_CHECK(nothing.count == 0);

    // The 20 built-in samples
    ParcelService service;
    T1_CHECK(service.loadBuiltInSamples() == 20);
    T1_CHECK(service.listAll().count == 20);
    T1_CHECK(service.searchByRecipientId("REC001").count == 3 && service.searchByRecipientId("rec002").count == 4);
    T1_CHECK(service.searchByRecipientId("  REC003 ").count == 4 && service.searchByRecipientId("REC006").count == 3);
    T1_CHECK(service.searchByNameContains("alicia").count == 3 && service.searchByNameContains("LIM").count == 4);
    T1_CHECK(service.searchByNameContains("ali").count == 3 && service.searchByNameContains("Wong").count == 4);
    T1_CHECK(service.searchByCompany("gdex").count == 2 && service.searchByCompany("  Campus   Express ").count == 2);
    T1_CHECK(service.searchByCompany("SPX").count == 1 && service.searchByCompany("ABX Express").count == 1);
    T1_CHECK(service.filterByType(ParcelType::Standard).count == 6 && service.filterByType(ParcelType::Large).count == 3);
    T1_CHECK(service.filterByType(ParcelType::Fragile).count == 4 && service.filterByType(ParcelType::Document).count == 5);
    T1_CHECK(service.filterByType(ParcelType::SpecialHandling).count == 2);
    T1_CHECK(service.filterByStatus(ParcelStatus::Received).count == 20);      // all freshly registered
    T1_CHECK(service.filterByStatus(ParcelStatus::Pending).count == 0 && service.filterByStatus(ParcelStatus::Collected).count == 0);

    // Nothing found: empty lists, no crash; a blank name text is "no search", not "everything"
    T1_CHECK(service.findById("P9999") == nullptr && service.findById("P1001") != nullptr);
    T1_CHECK(service.searchByRecipientId("REC999").count == 0 && service.searchByRecipientId("").count == 0);
    T1_CHECK(service.searchByNameContains("zzz").count == 0 && service.searchByNameContains("   ").count == 0);
    T1_CHECK(service.searchByNameContains("").count == 0 && service.searchByCompany("Nowhere Ltd").count == 0);

    // sortParcels on real data: every key, both directions: ordered, same parcels, registry unchanged
    const SortKey keys[] = {SortKey::Arrival, SortKey::ParcelId, SortKey::RecipientName, SortKey::Company, SortKey::Status};
    bool (*const less[])(Parcel* const&, Parcel* const&) = {lessByArrival, lessById, lessByName, lessByCompany, lessByStatus};
    for (int k = 0; k < 5; ++k) {
        ParcelList ascending = service.listAll();
        ParcelList descending = service.listAll();
        sortParcels(ascending, keys[k], true);
        sortParcels(descending, keys[k], false);
        T1_CHECK(ascending.count == 20 && descending.count == 20);
        T1_CHECK(isOrdered(ascending, less[k], true) && isOrdered(descending, less[k], false));
        T1_CHECK(isTotalOrder(ascending, less[k]));
        bool reversed = true;                                       // descending is exactly the reverse
        for (int i = 0; i < 20; ++i) {
            reversed = reversed && ascending.at(i) == descending.at(19 - i);
        }
        T1_CHECK(reversed);
        bool allKnown = true;                                       // the same parcels, none lost or invented
        for (int i = 0; i < 20; ++i) {
            allKnown = allKnown && service.findById(ascending.at(i)->parcelId) == ascending.at(i);
        }
        T1_CHECK(allKnown);
        ParcelList again = service.listAll();                       // a different start order, same result
        sortParcels(again, keys[k], true);
        T1_CHECK(idsOf(again) == idsOf(ascending));
    }
    T1_CHECK(service.totalParcels() == 20 && service.intakeCount() == 20);

    // Sorting by ID puts the generated IDs in numeric-looking order
    ParcelList byId = service.listAll();
    sortParcels(byId, SortKey::ParcelId, true);
    T1_CHECK(byId.at(0)->parcelId == "P1001" && byId.at(19)->parcelId == "P1020");

    // Every query on an empty service returns an empty list
    ParcelService empty;
    T1_CHECK(empty.listAll().count == 0 && empty.searchByRecipientId("REC001").count == 0);
    T1_CHECK(empty.searchByNameContains("a").count == 0 && empty.searchByCompany("DHL").count == 0);
    T1_CHECK(empty.filterByStatus(ParcelStatus::Received).count == 0 && empty.filterByType(ParcelType::Large).count == 0);
    T1_CHECK(empty.findById("P1001") == nullptr);
}

// ---------------------------------------------------------------- Sort & process
// Fails the test (with the reason) when one of the structure invariants of DESIGN.md section 6 is broken.
void checkInvariantsOf(const ParcelService& service) {
    string problem;
    const bool ok = service.checkInvariants(problem);
    T1_CHECK_MSG(ok, problem.c_str());
}

// Registers one parcel of the given type and arrival time (auto ID) and returns it.
const Parcel* registerTyped(ParcelService& service, ParcelType type, const string& arrival) {
    NewParcelInput in = makeInput("REC901", "Tan Ah Kow");
    in.type = type;
    in.arrivalDateTime = arrival;
    const Parcel* created = nullptr;
    service.registerParcel(in, created);
    return created;
}

void testRulesAndOrder() {
    Parcel p;
    const ParcelType types[] = {ParcelType::Standard, ParcelType::Large, ParcelType::Fragile, ParcelType::Document,
                                ParcelType::SpecialHandling};
    const Route routes[] = {Route::Collection, Route::Delivery, Route::SpecialHandling, Route::Collection,
                            Route::SpecialHandling};
    const int levels[] = {4, 3, 1, 2, 1};
    for (int i = 0; i < 5; ++i) {
        p.type = types[i];
        T1_CHECK(suggestRoute(p) == routes[i]);
        T1_CHECK(priorityLevel(p) == levels[i]);
        p.route = Route::ReturnToSender;                       // a return to sender is always level 5
        T1_CHECK(priorityLevel(p) == 5);
        p.route = Route::None;
    }
    T1_CHECK(describeRoute(Route::Collection) == "Prepare for recipient collection");
    T1_CHECK(describeRoute(Route::Hold) == "Place on hold for investigation");
    T1_CHECK(priorityLabel(1) == "1 - Fragile / special" && priorityLabel(5) == "5 - Return to sender");

    // The comparator is a total order: for two different parcels exactly one comes first
    ParcelService service;
    service.loadBuiltInSamples();
    const ParcelList all = service.listAll();
    bool total = true;
    for (int i = 0; i < all.count; ++i) {
        for (int j = 0; j < all.count; ++j) {
            if (i != j && higherPriority(all.items[i], all.items[j]) == higherPriority(all.items[j], all.items[i])) {
                total = false;
            }
        }
    }
    T1_CHECK(total);
    // Equal level and equal arrival: the smaller ID wins
    Parcel first = makeSortParcel("P1001", "A", "DHL", "2025-01-04T08:00:00Z", ParcelStatus::Pending);
    Parcel second = makeSortParcel("P1002", "B", "DHL", "2025-01-04T08:00:00Z", ParcelStatus::Pending);
    Parcel* a = &first;
    Parcel* b = &second;
    T1_CHECK(higherPriority(a, b) && !higherPriority(b, a));
}

void testSortAndProcessOrder() {
    ParcelService service;
    // Registered in this order (IDs P1001..P1006): standard, fragile, document, large, special, fragile
    registerTyped(service, ParcelType::Standard, "2025-01-04T08:00:00Z");
    registerTyped(service, ParcelType::Fragile, "2025-01-04T09:00:00Z");
    registerTyped(service, ParcelType::Document, "2025-01-04T10:00:00Z");
    registerTyped(service, ParcelType::Large, "2025-01-04T07:00:00Z");
    registerTyped(service, ParcelType::SpecialHandling, "2025-01-04T11:00:00Z");
    registerTyped(service, ParcelType::Fragile, "2025-01-04T08:30:00Z");
    T1_CHECK(service.intakeCount() == 6 && service.pendingCount() == 0);
    checkInvariantsOf(service);

    int routed = 0;
    int held = 0;
    T1_CHECK(service.sortAllIncoming(routed, held) == 6 && routed == 6 && held == 0);
    T1_CHECK(service.intakeCount() == 0 && service.pendingCount() == 6);
    T1_CHECK(service.findById("P1001")->route == Route::Collection && service.findById("P1001")->status == ParcelStatus::Pending);
    T1_CHECK(service.findById("P1004")->route == Route::Delivery && service.findById("P1002")->route == Route::SpecialHandling);
    checkInvariantsOf(service);

    // Hand-computed order: level 1 by arrival (P1006 08:30, P1002 09:00, P1005 11:00), then the document
    // (level 2), the large parcel (3) and the standard parcel (4).
    const string expected[] = {"P1006", "P1002", "P1005", "P1003", "P1004", "P1001"};
    const ParcelList pending = service.listPending();
    T1_CHECK(idsOf(pending) == "P1006,P1002,P1005,P1003,P1004,P1001");
    T1_CHECK(service.pendingCount() == 6);                         // listing did not change the heap
    for (int i = 0; i < 6; ++i) {
        const Parcel* selected = nullptr;
        const OpResult result = service.processNext(selected);
        T1_CHECK(result.ok && selected != nullptr && selected->parcelId == expected[i]);
        T1_CHECK(selected != nullptr && selected->status == ParcelStatus::Processing);
        T1_CHECK(result.message == "Parcel " + expected[i] + ": Pending -> Processing");
        T1_CHECK(service.pendingCount() == 5 - i);
        checkInvariantsOf(service);
    }
    const Parcel* none = nullptr;
    const OpResult empty = service.processNext(none);
    T1_CHECK(!empty.ok && empty.message == "There are no pending parcels to process." && none == nullptr);
}

void testFifoAndHold() {
    ParcelService service;
    for (int i = 0; i < 5; ++i) {
        registerTyped(service, ParcelType::Standard, "2025-01-04T08:00:00Z");
    }
    // FIFO: sorting one at a time takes the parcels in registration order
    for (int i = 0; i < 3; ++i) {
        const Parcel* front = nullptr;
        T1_CHECK(service.peekNextIncoming(front).ok && front != nullptr && front->parcelId == formatParcelId(1001 + i));
        T1_CHECK(service.sortNextIncoming(Route::None, "").ok);
        T1_CHECK(service.intakeCount() == 4 - i && service.pendingCount() == i + 1);
    }
    checkInvariantsOf(service);

    // Hold needs a reason; a refused hold leaves the parcel at the front untouched
    const Parcel* front = nullptr;
    T1_CHECK(service.peekNextIncoming(front).ok && front->parcelId == "P1004");
    const OpResult noReason = service.sortNextIncoming(Route::Hold, "");
    T1_CHECK(!noReason.ok && containsIgnoreCase(noReason.message, "Missing information"));
    T1_CHECK(!service.sortNextIncoming(Route::Hold, "   ").ok);
    T1_CHECK(!service.sortNextIncoming(Route::ReturnToSender, "").ok);
    T1_CHECK(!service.sortNextIncoming(Route::Hold, "bad, comma").ok);
    T1_CHECK(service.peekNextIncoming(front).ok && front != nullptr && front->parcelId == "P1004" &&
             front->status == ParcelStatus::Received);
    T1_CHECK(front != nullptr && front->route == Route::None && service.intakeCount() == 2);
    const OpResult hold = service.sortNextIncoming(Route::Hold, "Customs check");
    T1_CHECK(hold.ok && hold.message == "Parcel P1004: Received -> On Hold");
    const Parcel* held = service.findById("P1004");
    T1_CHECK(held != nullptr && held->status == ParcelStatus::OnHold && held->route == Route::Hold &&
             held->remarks == "Customs check");
    T1_CHECK(service.pendingCount() == 3 && service.onHoldCount() == 1 && service.intakeCount() == 1);
    T1_CHECK(service.peekNextIncoming(front).ok && front->parcelId == "P1005");   // the queue moved on
    checkInvariantsOf(service);
}

void testCompleteProcessing() {
    ParcelService service;
    registerTyped(service, ParcelType::Standard, "2025-01-04T08:00:00Z");   // P1001 -> Collection
    registerTyped(service, ParcelType::Large, "2025-01-04T09:00:00Z");      // P1002 -> Delivery
    registerTyped(service, ParcelType::Fragile, "2025-01-04T10:00:00Z");    // P1003 -> SpecialHandling
    registerTyped(service, ParcelType::Standard, "2025-01-04T11:00:00Z");   // P1004 -> staff: Return to sender
    registerTyped(service, ParcelType::Document, "2025-01-04T12:00:00Z");   // P1005 stays Pending
    T1_CHECK(service.sortNextIncoming(Route::None, "").ok && service.sortNextIncoming(Route::None, "").ok);
    T1_CHECK(service.sortNextIncoming(Route::None, "").ok);
    T1_CHECK(service.sortNextIncoming(Route::ReturnToSender, "Wrong address").ok);
    T1_CHECK(service.sortNextIncoming(Route::None, "").ok);
    T1_CHECK(service.findById("P1004")->route == Route::ReturnToSender);
    T1_CHECK(service.listPending().count == 5 && idsOf(service.listPending()) == "P1003,P1005,P1002,P1001,P1004");
    const Parcel* selected = nullptr;
    for (int i = 0; i < 4; ++i) {                                            // P1003, P1005, P1002, P1001
        T1_CHECK(service.processNext(selected).ok);
    }
    // Not in Processing: P1004 is still Pending
    const OpResult pendingOne = service.completeProcessing("P1004", "");
    T1_CHECK(!pendingOne.ok && containsIgnoreCase(pendingOne.message, "not in Processing"));
    T1_CHECK(service.processNext(selected).ok && selected->parcelId == "P1004");   // now P1004 is Processing

    const OpResult ready = service.completeProcessing("p1001", "");
    T1_CHECK(ready.ok && ready.message == "Parcel P1001: Processing -> Ready for Collection");
    const OpResult out = service.completeProcessing("P1002", "");
    T1_CHECK(out.ok && out.message == "Parcel P1002: Processing -> Out for Delivery");
    // A special-handling parcel needs a handling note; without it nothing changes
    const OpResult noNote = service.completeProcessing("P1003", "  ");
    T1_CHECK(!noNote.ok && service.findById("P1003")->status == ParcelStatus::Processing);
    T1_CHECK(service.completeProcessing("P1003", "Packed in foam").ok);
    T1_CHECK(service.findById("P1003")->status == ParcelStatus::ReadyForCollection);
    T1_CHECK(service.findById("P1003")->remarks == "Packed in foam");
    // Return to sender completes into the final status Returned and is archived (top of the stack)
    T1_CHECK(service.archiveCount() == 0);
    const OpResult returned = service.completeProcessing("P1004", "");
    T1_CHECK(returned.ok && returned.message == "Parcel P1004: Processing -> Returned");
    T1_CHECK(service.archiveCount() == 1);
    ArchiveEntry latest;
    T1_CHECK(service.latestArchiveEntry(latest) && latest.parcelId == "P1004" && latest.finalStatus == ParcelStatus::Returned);
    T1_CHECK(service.findById("P1004")->remarks == "Wrong address");
    checkInvariantsOf(service);

    // Already completed / already finished / not found
    const OpResult again = service.completeProcessing("P1004", "");
    T1_CHECK(!again.ok && containsIgnoreCase(again.message, "already Returned") && containsIgnoreCase(again.message, "(completed)"));
    const OpResult twice = service.completeProcessing("P1001", "");
    T1_CHECK(!twice.ok && containsIgnoreCase(twice.message, "already Ready for Collection"));
    const OpResult missing = service.completeProcessing("P9999", "");
    T1_CHECK(!missing.ok && containsIgnoreCase(missing.message, "No parcel found"));
    T1_CHECK(service.archiveCount() == 1);
    checkInvariantsOf(service);
}

void testHoldAndRelease() {
    ParcelService service;
    registerTyped(service, ParcelType::Standard, "2025-01-04T08:00:00Z");   // P1001
    registerTyped(service, ParcelType::Fragile, "2025-01-04T09:00:00Z");    // P1002
    registerTyped(service, ParcelType::Document, "2025-01-04T10:00:00Z");   // P1003
    int routed = 0;
    int held = 0;
    service.sortAllIncoming(routed, held);
    T1_CHECK(service.pendingCount() == 3);

    // Hold a Pending parcel: it leaves the heap; release puts it back with a fresh route
    T1_CHECK(!service.holdParcel("P1002", "").ok && !service.holdParcel("P9999", "x").ok);
    const OpResult hold = service.holdParcel("p1002", "Customs check");
    T1_CHECK(hold.ok && hold.message == "Parcel P1002: Pending -> On Hold");
    T1_CHECK(service.pendingCount() == 2 && service.onHoldCount() == 1 && service.findById("P1002")->route == Route::Hold);
    checkInvariantsOf(service);
    const OpResult release = service.releaseHold("P1002");
    T1_CHECK(release.ok && release.message == "Parcel P1002: On Hold -> Pending");
    T1_CHECK(service.pendingCount() == 3 && service.onHoldCount() == 0);
    T1_CHECK(service.findById("P1002")->route == Route::SpecialHandling);      // route suggested again
    T1_CHECK(idsOf(service.listPending()) == "P1002,P1003,P1001");              // back in its place in the order
    T1_CHECK(!service.releaseHold("P1002").ok && !service.releaseHold("P9999").ok);   // not On Hold / unknown
    checkInvariantsOf(service);

    // Hold a Processing parcel; a parcel that is finished cannot be held
    const Parcel* selected = nullptr;
    T1_CHECK(service.processNext(selected).ok && selected->parcelId == "P1002");
    T1_CHECK(service.holdParcel("P1002", "Box damaged").ok && service.findById("P1002")->status == ParcelStatus::OnHold);
    T1_CHECK(service.releaseHold("P1002").ok && service.pendingCount() == 3);
    T1_CHECK(service.processNext(selected).ok && service.completeProcessing("P1002", "Checked").ok);
    const OpResult finished = service.holdParcel("P1002", "Too late");
    T1_CHECK(!finished.ok && containsIgnoreCase(finished.message, "only Pending or Processing"));
    checkInvariantsOf(service);

    // A staff-chosen return to sender survives a hold (so the parcel keeps its lowest priority)
    ParcelService returnService;
    registerTyped(returnService, ParcelType::Fragile, "2025-01-04T08:00:00Z");
    T1_CHECK(returnService.sortNextIncoming(Route::ReturnToSender, "Refused by recipient").ok);
    T1_CHECK(returnService.holdParcel("P1001", "Waiting for sender").ok);
    T1_CHECK(returnService.findById("P1001")->route == Route::ReturnToSender);
    T1_CHECK(returnService.releaseHold("P1001").ok && returnService.findById("P1001")->route == Route::ReturnToSender);
    T1_CHECK(returnService.pendingCount() == 1);
    checkInvariantsOf(returnService);

    // Remarks: notes are appended with "; ", and a note that would overflow replaces the old text
    ParcelService notes;
    registerTyped(notes, ParcelType::Standard, "2025-01-04T08:00:00Z");
    notes.sortAllIncoming(routed, held);
    T1_CHECK(notes.holdParcel("P1001", "First note").ok && notes.releaseHold("P1001").ok);
    const Parcel* selectedNotes = nullptr;
    T1_CHECK(notes.processNext(selectedNotes).ok && notes.completeProcessing("P1001", "Second note").ok);
    T1_CHECK(notes.findById("P1001")->remarks == "First note; Second note");
    ParcelService longNotes;
    registerTyped(longNotes, ParcelType::Standard, "2025-01-04T08:00:00Z");
    longNotes.sortAllIncoming(routed, held);
    const string sixty(60, 'a');
    T1_CHECK(longNotes.holdParcel("P1001", sixty).ok && longNotes.releaseHold("P1001").ok);
    T1_CHECK(longNotes.processNext(selectedNotes).ok && longNotes.completeProcessing("P1001", string(60, 'b')).ok);
    T1_CHECK(longNotes.findById("P1001")->remarks == string(60, 'b'));            // 121 characters would not fit
    checkInvariantsOf(longNotes);
}

void testEmptyCollections() {
    ParcelService service;
    const Parcel* none = nullptr;
    const OpResult peek = service.peekNextIncoming(none);
    T1_CHECK(!peek.ok && peek.message == "No incoming parcels are waiting to be sorted." && none == nullptr);
    const OpResult sort = service.sortNextIncoming(Route::None, "");
    T1_CHECK(!sort.ok && sort.message == "No incoming parcels are waiting to be sorted.");
    const OpResult process = service.processNext(none);
    T1_CHECK(!process.ok && process.message == "There are no pending parcels to process.");
    int routed = 5;
    int held = 5;
    T1_CHECK(service.sortAllIncoming(routed, held) == 0 && routed == 0 && held == 0);
    T1_CHECK(service.listPending().count == 0 && service.pendingCount() == 0 && service.onHoldCount() == 0);
    T1_CHECK(service.totalParcels() == 0 && service.archiveCount() == 0);
    ArchiveEntry entry;
    T1_CHECK(!service.latestArchiveEntry(entry));
    checkInvariantsOf(service);
}

void testSortAndProcess() {
    testRulesAndOrder();
    testSortAndProcessOrder();
    testFifoAndHold();
    testCompleteProcessing();
    testHoldAndRelease();
    testEmptyCollections();
}

// ---------------------------------------------------------------- Update & remove
// Registers one parcel and moves it to `wanted` through the public operations. The intake queue and the heap
// must be empty when this is called, so that this parcel is the one that gets sorted and processed.
// (A Large parcel ends as Out for Delivery instead of Ready for Collection.)
const Parcel* makeParcelIn(ParcelService& service, ParcelStatus wanted, ParcelType type = ParcelType::Standard) {
    const Parcel* parcel = registerTyped(service, type, "2025-01-04T08:00:00Z");
    if (parcel == nullptr || wanted == ParcelStatus::Received) {
        return parcel;
    }
    const string id = parcel->parcelId;
    service.sortNextIncoming(Route::None, "");
    if (wanted == ParcelStatus::Pending) {
        return parcel;
    }
    if (wanted == ParcelStatus::OnHold) {
        service.holdParcel(id, "Checking");
        return parcel;
    }
    const Parcel* selected = nullptr;
    service.processNext(selected);
    if (wanted == ParcelStatus::Processing) {
        return parcel;
    }
    service.completeProcessing(id, "Done");
    if (wanted == ParcelStatus::Collected) {
        service.markCollected(id, "");
    } else if (wanted == ParcelStatus::Returned) {
        service.markReturned(id, "Refused");
    } else if (wanted == ParcelStatus::Missing) {
        service.reportMissing(id, "Not found");
    } else if (wanted == ParcelStatus::Cancelled) {
        service.cancelParcel(id, "Duplicate");
    }
    return parcel;   // Ready for Collection / Out for Delivery need nothing more
}

void testUpdateDetails() {
    // Allowed while Received, Pending or On Hold
    const ParcelStatus editable[] = {ParcelStatus::Received, ParcelStatus::Pending, ParcelStatus::OnHold};
    for (int i = 0; i < 3; ++i) {
        ParcelService service;
        const Parcel* parcel = makeParcelIn(service, editable[i]);
        ParcelEdit edit;
        edit.setName = true;
        edit.name = "  Sam   Lee ";
        edit.setCompany = true;
        edit.company = "GDEX";
        const OpResult result = service.updateParcelDetails(parcel->parcelId, edit);
        T1_CHECK(result.ok && containsIgnoreCase(result.message, "name") && containsIgnoreCase(result.message, "company"));
        T1_CHECK(parcel->recipientName == "Sam Lee" && parcel->deliveryCompany == "GDEX" && parcel->status == editable[i]);
        checkInvariantsOf(service);
    }
    // Refused once the parcel is being processed or is finished
    const ParcelStatus locked[] = {ParcelStatus::Processing, ParcelStatus::ReadyForCollection, ParcelStatus::Collected};
    for (int i = 0; i < 3; ++i) {
        ParcelService service;
        const Parcel* parcel = makeParcelIn(service, locked[i]);
        ParcelEdit edit;
        edit.setCompany = true;
        edit.company = "GDEX";
        const OpResult result = service.updateParcelDetails(parcel->parcelId, edit);
        T1_CHECK(!result.ok && containsIgnoreCase(result.message, "can only be edited"));
        T1_CHECK(parcel->deliveryCompany == "DHL eCommerce");
        checkInvariantsOf(service);
    }

    // A Pending parcel whose type or arrival changes is put back into the heap at its new position
    {
        ParcelService service;
        registerTyped(service, ParcelType::Standard, "2025-01-04T08:00:00Z");   // P1001, older
        registerTyped(service, ParcelType::Fragile, "2025-01-04T09:00:00Z");    // P1002, newer
        int routed = 0;
        int held = 0;
        service.sortAllIncoming(routed, held);
        T1_CHECK(idsOf(service.listPending()) == "P1002,P1001");                 // fragile (level 1) first
        ParcelEdit toFragile;
        toFragile.setType = true;
        toFragile.type = ParcelType::Fragile;
        const OpResult typeResult = service.updateParcelDetails("P1001", toFragile);
        T1_CHECK(typeResult.ok && containsIgnoreCase(typeResult.message, "type") && service.pendingCount() == 2);
        T1_CHECK(service.findById("P1001")->route == Route::SpecialHandling);    // the suggested route followed the type
        T1_CHECK(idsOf(service.listPending()) == "P1001,P1002");                 // both level 1: older arrival first
        ParcelEdit earlier;
        earlier.setArrival = true;
        earlier.arrival = "2025-01-03 23:00";
        T1_CHECK(service.updateParcelDetails("P1002", earlier).ok);
        T1_CHECK(service.findById("P1002")->arrivalDateTime == "2025-01-03T23:00:00Z");
        T1_CHECK(idsOf(service.listPending()) == "P1002,P1001");
        ParcelEdit companyOnly;
        companyOnly.setCompany = true;
        companyOnly.company = "GDEX";
        T1_CHECK(service.updateParcelDetails("P1001", companyOnly).ok && idsOf(service.listPending()) == "P1002,P1001");
        const Parcel* selected = nullptr;
        T1_CHECK(service.processNext(selected).ok && selected->parcelId == "P1002");   // processing follows the new order
        checkInvariantsOf(service);
    }

    // A route chosen by staff survives a type change; the route of a Received parcel stays empty
    {
        ParcelService service;
        registerTyped(service, ParcelType::Standard, "2025-01-04T08:00:00Z");   // P1001
        registerTyped(service, ParcelType::Standard, "2025-01-04T09:00:00Z");   // P1002
        registerTyped(service, ParcelType::Standard, "2025-01-04T10:00:00Z");   // P1003
        T1_CHECK(service.sortNextIncoming(Route::Delivery, "").ok);             // staff force delivery for P1001
        T1_CHECK(service.sortNextIncoming(Route::ReturnToSender, "Refused").ok);   // and a return for P1002
        ParcelEdit toFragile;
        toFragile.setType = true;
        toFragile.type = ParcelType::Fragile;
        T1_CHECK(service.updateParcelDetails("P1001", toFragile).ok && service.findById("P1001")->route == Route::Delivery);
        T1_CHECK(service.updateParcelDetails("P1002", toFragile).ok && service.findById("P1002")->route == Route::ReturnToSender);
        T1_CHECK(service.findById("P1002")->type == ParcelType::Fragile);
        T1_CHECK(service.updateParcelDetails("P1003", toFragile).ok && service.findById("P1003")->route == Route::None);
        checkInvariantsOf(service);
    }

    // Invalid values: everything is checked first and nothing is half-applied
    {
        ParcelService service;
        const Parcel* parcel = makeParcelIn(service, ParcelStatus::Received);
        ParcelEdit mixed;
        mixed.setName = true;
        mixed.name = "Valid Name";
        mixed.setRecipientId = true;
        mixed.recipientId = "BAD";
        const OpResult mixedResult = service.updateParcelDetails("P1001", mixed);
        T1_CHECK(!mixedResult.ok && parcel->recipientName == "Tan Ah Kow" && parcel->recipientId == "REC901");
        ParcelEdit many;
        many.setName = true;
        many.name = "J0hn";
        many.setCompany = true;
        many.company = "D";
        many.setArrival = true;
        many.arrival = "2100-01-01T00:00:00Z";
        const OpResult manyResult = service.updateParcelDetails("P1001", many);
        T1_CHECK(!manyResult.ok && countLines(manyResult.message) == 3);
        T1_CHECK(parcel->recipientName == "Tan Ah Kow" && parcel->deliveryCompany == "DHL eCommerce");
        T1_CHECK(parcel->arrivalDateTime == "2025-01-04T08:00:00Z");
    }

    // Recipient consistency without a directory: compared with the OTHER parcels of that recipient
    {
        ParcelService service;
        const Parcel* created = nullptr;
        service.registerParcel(makeInput("REC901", "Tan Ah Kow"), created);       // P1001
        service.registerParcel(makeInput("REC902", "Lee Mei"), created);          // P1002
        ParcelEdit move;
        move.setRecipientId = true;
        move.recipientId = "REC901";
        const OpResult clash = service.updateParcelDetails("P1002", move);
        T1_CHECK(!clash.ok && containsIgnoreCase(clash.message, "REC901") && service.findById("P1002")->recipientId == "REC902");
        ParcelEdit rename;
        rename.setName = true;
        rename.name = "Someone Else";
        T1_CHECK(service.updateParcelDetails("P1001", rename).ok);                // no other parcel of REC901: allowed
        service.registerParcel(makeInput("REC901", "Someone Else"), created);     // P1003, same recipient and name
        ParcelEdit different;
        different.setName = true;
        different.name = "Different Name";
        T1_CHECK(!service.updateParcelDetails("P1003", different).ok);            // P1001 still says "Someone Else"
        ParcelEdit caseOnly;
        caseOnly.setName = true;
        caseOnly.name = "SOMEONE ELSE";
        T1_CHECK(service.updateParcelDetails("P1003", caseOnly).ok);
        checkInvariantsOf(service);
    }

    // Recipient consistency with the supplied directory
    {
        ParcelService service;
        int loaded = 0;
        int skipped = 0;
        T1_CHECK(service.loadRecipients(RECIPIENT_FILE_PATH, loaded, skipped).ok && loaded == 10);
        const Parcel* created = nullptr;
        T1_CHECK(service.registerParcel(makeInput("REC001", "Alicia Tan"), created).ok);
        ParcelEdit unknown;
        unknown.setRecipientId = true;
        unknown.recipientId = "REC999";
        const OpResult unknownResult = service.updateParcelDetails("P1001", unknown);
        T1_CHECK(!unknownResult.ok && containsIgnoreCase(unknownResult.message, "not in the recipient directory"));
        ParcelEdit wrongName;
        wrongName.setName = true;
        wrongName.name = "Alisha Tan";
        const OpResult wrongResult = service.updateParcelDetails("P1001", wrongName);
        T1_CHECK(!wrongResult.ok && containsIgnoreCase(wrongResult.message, "Alicia Tan"));
        ParcelEdit both;
        both.setRecipientId = true;
        both.recipientId = "rec002";
        both.setName = true;
        both.name = "daniel lim";
        T1_CHECK(service.updateParcelDetails("P1001", both).ok);
        T1_CHECK(service.findById("P1001")->recipientId == "REC002" && service.findById("P1001")->recipientName == "Daniel Lim");
    }

    // Asking for no real change is not an error; unknown IDs are reported
    {
        ParcelService service;
        const Parcel* parcel = makeParcelIn(service, ParcelStatus::Received);
        const string stamp = parcel->lastUpdated;
        ParcelEdit same;
        same.setName = true;
        same.name = "Tan Ah Kow";
        const OpResult sameResult = service.updateParcelDetails("P1001", same);
        T1_CHECK(sameResult.ok && containsIgnoreCase(sameResult.message, "No changes") && parcel->lastUpdated == stamp);
        const OpResult emptyResult = service.updateParcelDetails("P1001", ParcelEdit());
        T1_CHECK(emptyResult.ok && containsIgnoreCase(emptyResult.message, "No changes"));
        const OpResult unknownId = service.updateParcelDetails("P9999", same);
        T1_CHECK(!unknownId.ok && containsIgnoreCase(unknownId.message, "No parcel found"));
    }
}

void testCollectAndReturn() {
    // Collected / delivered
    {
        ParcelService service;
        makeParcelIn(service, ParcelStatus::ReadyForCollection);                      // P1001
        makeParcelIn(service, ParcelStatus::OutForDelivery, ParcelType::Large);       // P1002
        makeParcelIn(service, ParcelStatus::Pending);                                 // P1003
        const OpResult ready = service.markCollected("P1001", "");
        T1_CHECK(ready.ok && ready.message == "Parcel P1001: Ready for Collection -> Collected");
        const OpResult out = service.markCollected("p1002", "Signed by recipient");
        T1_CHECK(out.ok && out.message == "Parcel P1002: Out for Delivery -> Collected");
        T1_CHECK(service.findById("P1002")->remarks == "Done; Signed by recipient");
        ArchiveEntry latest;
        T1_CHECK(service.archiveCount() == 2 && service.latestArchiveEntry(latest) && latest.parcelId == "P1002");
        T1_CHECK(latest.finalStatus == ParcelStatus::Collected && latest.note == "Signed by recipient");
        const OpResult pending = service.markCollected("P1003", "");
        T1_CHECK(!pending.ok && containsIgnoreCase(pending.message, "Ready for Collection or Out for Delivery"));
        T1_CHECK(service.findById("P1003")->status == ParcelStatus::Pending && service.pendingCount() == 1);
        const OpResult again = service.markCollected("P1001", "");
        T1_CHECK(!again.ok && containsIgnoreCase(again.message, "already Collected") && containsIgnoreCase(again.message, "(completed)"));
        T1_CHECK(service.archiveCount() == 2 && !service.markCollected("P9999", "").ok);
        T1_CHECK(!service.markCollected("P1003", "bad, comma").ok);
        checkInvariantsOf(service);
    }

    // Returned to sender
    {
        ParcelService service;
        makeParcelIn(service, ParcelStatus::ReadyForCollection);                      // P1001
        makeParcelIn(service, ParcelStatus::OutForDelivery, ParcelType::Large);       // P1002
        makeParcelIn(service, ParcelStatus::Processing);                              // P1003
        makeParcelIn(service, ParcelStatus::OnHold);                                  // P1004
        makeParcelIn(service, ParcelStatus::Pending);                                 // P1005
        makeParcelIn(service, ParcelStatus::Received);                                // P1006
        const string ids[] = {"P1001", "P1002", "P1003", "P1004"};
        for (int i = 0; i < 4; ++i) {
            const OpResult result = service.markReturned(ids[i], "Refused by recipient");
            T1_CHECK(result.ok && containsIgnoreCase(result.message, "-> Returned"));
            T1_CHECK(service.findById(ids[i])->status == ParcelStatus::Returned);
            T1_CHECK(service.findById(ids[i])->route == Route::ReturnToSender);
        }
        T1_CHECK(service.archiveCount() == 4);
        const OpResult noReason = service.markReturned("P1005", "  ");
        T1_CHECK(!noReason.ok && containsIgnoreCase(noReason.message, "Missing information"));
        const OpResult pending = service.markReturned("P1005", "Wrong address");        // the status table refuses it
        T1_CHECK(!pending.ok && containsIgnoreCase(pending.message, "Cannot change") && containsIgnoreCase(pending.message, "Allowed:"));
        T1_CHECK(!service.markReturned("P1006", "Wrong address").ok);
        T1_CHECK(service.findById("P1005")->status == ParcelStatus::Pending && service.findById("P1006")->status == ParcelStatus::Received);
        T1_CHECK(service.archiveCount() == 4 && service.pendingCount() == 1 && service.intakeCount() == 1);
        const OpResult already = service.markReturned("P1001", "Again");
        T1_CHECK(!already.ok && containsIgnoreCase(already.message, "already Returned"));
        checkInvariantsOf(service);
    }
}

void testCancelAndMissing() {
    // Cancelled: leaves the intake queue or the heap, any unfinished status
    {
        ParcelService service;
        makeParcelIn(service, ParcelStatus::ReadyForCollection);   // P1001
        makeParcelIn(service, ParcelStatus::Processing);           // P1002
        makeParcelIn(service, ParcelStatus::Pending);              // P1003
        makeParcelIn(service, ParcelStatus::Received);             // P1004
        T1_CHECK(service.intakeCount() == 1 && service.pendingCount() == 1);
        const OpResult received = service.cancelParcel("P1004", "Duplicate order");
        T1_CHECK(received.ok && received.message == "Parcel P1004: Received -> Cancelled");
        T1_CHECK(service.intakeCount() == 0 && service.pendingCount() == 1);
        const OpResult pending = service.cancelParcel("P1003", "Customer cancelled");
        T1_CHECK(pending.ok && service.pendingCount() == 0);
        const OpResult noReason = service.cancelParcel("P1002", "");
        T1_CHECK(!noReason.ok && containsIgnoreCase(noReason.message, "Missing information"));
        T1_CHECK(service.findById("P1002")->status == ParcelStatus::Processing);
        T1_CHECK(service.cancelParcel("P1002", "Lost order").ok && service.cancelParcel("P1001", "Sender request").ok);
        const OpResult again = service.cancelParcel("P1001", "Again");
        T1_CHECK(!again.ok && containsIgnoreCase(again.message, "already Cancelled") && containsIgnoreCase(again.message, "(completed)"));
        ArchiveEntry latest;
        T1_CHECK(service.archiveCount() == 4 && service.latestArchiveEntry(latest));
        T1_CHECK(latest.parcelId == "P1001" && latest.finalStatus == ParcelStatus::Cancelled && latest.note == "Sender request");
        T1_CHECK(!service.cancelParcel("P9999", "x").ok);
        checkInvariantsOf(service);
    }

    // Reported missing: from every unfinished status; structures are cleaned and the record archived
    {
        ParcelService service;
        makeParcelIn(service, ParcelStatus::ReadyForCollection);   // P1001
        makeParcelIn(service, ParcelStatus::Processing);           // P1002
        makeParcelIn(service, ParcelStatus::Pending);              // P1003
        makeParcelIn(service, ParcelStatus::Received);             // P1004
        const OpResult noNote = service.reportMissing("P1001", "");
        T1_CHECK(!noNote.ok && containsIgnoreCase(noNote.message, "Missing information"));
        const string ids[] = {"P1001", "P1002", "P1003", "P1004"};
        for (int i = 0; i < 4; ++i) {
            const OpResult result = service.reportMissing(ids[i], "Not on the shelf");
            T1_CHECK(result.ok && containsIgnoreCase(result.message, "-> Missing"));
            T1_CHECK(service.findById(ids[i])->status == ParcelStatus::Missing);
        }
        T1_CHECK(service.intakeCount() == 0 && service.pendingCount() == 0 && service.archiveCount() == 4);
        const OpResult again = service.reportMissing("P1001", "Still missing");
        T1_CHECK(!again.ok && containsIgnoreCase(again.message, "already Missing"));
        T1_CHECK(service.archiveCount() == 4);
        checkInvariantsOf(service);
    }
    // A finished parcel cannot be reported missing
    {
        ParcelService service;
        makeParcelIn(service, ParcelStatus::Collected);
        const OpResult collected = service.reportMissing("P1001", "Lost");
        T1_CHECK(!collected.ok && containsIgnoreCase(collected.message, "already Collected"));
        checkInvariantsOf(service);
    }
}

void testRemoveRecord() {
    ParcelService service;
    makeParcelIn(service, ParcelStatus::Cancelled);   // P1001
    makeParcelIn(service, ParcelStatus::Collected);   // P1002
    makeParcelIn(service, ParcelStatus::Missing);     // P1003
    makeParcelIn(service, ParcelStatus::Pending);     // P1004
    makeParcelIn(service, ParcelStatus::Received);    // P1005
    T1_CHECK(service.archiveCount() == 3 && service.totalParcels() == 5 && service.recentRegistrations().count == 5);

    // Not removable: Pending, Collected, Missing; unknown ID
    const OpResult pending = service.removeRecord("P1004");
    T1_CHECK(!pending.ok && containsIgnoreCase(pending.message, "only Received (mistaken entry) or Cancelled"));
    T1_CHECK(!service.removeRecord("P1002").ok && !service.removeRecord("P1003").ok);
    const OpResult unknown = service.removeRecord("P9999");
    T1_CHECK(!unknown.ok && containsIgnoreCase(unknown.message, "No parcel found"));
    T1_CHECK(service.totalParcels() == 5 && service.pendingCount() == 1);
    T1_CHECK(!service.canRemove("P1004").ok && !service.canRemove("P9999").ok);      // the same answers, without deleting
    T1_CHECK(service.canRemove("P1001").ok && service.canRemove("p1005").ok && service.totalParcels() == 5);
    checkInvariantsOf(service);

    // A Received record: gone from the registry, the intake queue and the recent buffer
    const OpResult received = service.removeRecord("p1005");
    T1_CHECK(received.ok && service.findById("P1005") == nullptr && service.intakeCount() == 0);
    ParcelList recent = service.recentRegistrations();
    bool stillThere = false;
    for (int i = 0; i < recent.count; ++i) {
        stillThere = stillThere || recent.at(i)->parcelId == "P1005";
    }
    T1_CHECK(recent.count == 4 && !stillThere && service.totalParcels() == 4 && service.archiveCount() == 3);
    checkInvariantsOf(service);

    // A Cancelled record: the parcel is deleted, but its archive entry (a copy) stays
    T1_CHECK(service.removeRecord("P1001").ok && service.findById("P1001") == nullptr);
    T1_CHECK(service.recentRegistrations().count == 3 && service.totalParcels() == 3);
    ArchiveEntry* entries = nullptr;
    T1_CHECK(service.archiveCount() == 3 && service.getArchiveEntries(entries) == 3);
    bool cancelledEntryKept = false;
    for (int i = 0; i < 3; ++i) {
        cancelledEntryKept = cancelledEntryKept || (entries[i].parcelId == "P1001" && entries[i].finalStatus == ParcelStatus::Cancelled);
    }
    T1_CHECK(cancelledEntryKept);
    delete[] entries;
    checkInvariantsOf(service);

    // The freed ID can be used again
    NewParcelInput again = makeInput("REC901", "Tan Ah Kow");
    again.parcelId = "P1005";
    const Parcel* created = nullptr;
    T1_CHECK(service.registerParcel(again, created).ok && service.intakeCount() == 1);
    checkInvariantsOf(service);
}

void testRecordsAndReports() {
    ParcelService service;
    ArchiveEntry* entries = nullptr;
    T1_CHECK(service.getArchiveEntries(entries) == 0 && entries == nullptr);
    T1_CHECK(service.completedParcels().count == 0 && service.processedParcels().count == 0);

    makeParcelIn(service, ParcelStatus::Collected);   // P1001
    makeParcelIn(service, ParcelStatus::Returned);    // P1002
    makeParcelIn(service, ParcelStatus::Missing);     // P1003
    makeParcelIn(service, ParcelStatus::Cancelled);   // P1004
    // Four final statuses in sequence: the history shows the newest (last) first
    const int count = service.getArchiveEntries(entries);
    T1_CHECK(count == 4 && entries != nullptr);
    const string expectedIds[] = {"P1004", "P1003", "P1002", "P1001"};
    const ParcelStatus expectedStatus[] = {ParcelStatus::Cancelled, ParcelStatus::Missing, ParcelStatus::Returned,
                                           ParcelStatus::Collected};
    bool order = count == 4 && entries != nullptr;
    for (int i = 0; order && i < 4; ++i) {
        order = entries[i].parcelId == expectedIds[i] && entries[i].finalStatus == expectedStatus[i];
    }
    T1_CHECK(order);
    delete[] entries;
    ArchiveEntry latest;
    T1_CHECK(service.archiveCount() == 4 && service.latestArchiveEntry(latest) && latest.parcelId == "P1004");   // the walk restored the stack

    // The "newest update first" comparator, checked directly with known times (the four parcels above were
    // all finished within the same second, so they cannot show the time order themselves)
    Parcel olderParcel = makeSortParcel("P2001", "A", "DHL", "2025-01-01T10:00:00Z", ParcelStatus::Collected);
    Parcel newerParcel = makeSortParcel("P2002", "B", "DHL", "2025-01-02T10:00:00Z", ParcelStatus::Collected);
    Parcel sameTimeParcel = makeSortParcel("P2003", "C", "DHL", "2025-01-02T10:00:00Z", ParcelStatus::Collected);
    Parcel* olderPtr = &olderParcel;
    Parcel* newerPtr = &newerParcel;
    Parcel* sameTimePtr = &sameTimeParcel;
    T1_CHECK(lessByNewestUpdate(newerPtr, olderPtr) && !lessByNewestUpdate(olderPtr, newerPtr));
    T1_CHECK(lessByNewestUpdate(newerPtr, sameTimePtr) && !lessByNewestUpdate(sameTimePtr, newerPtr));   // tie: smaller ID first

    // Reports: completed parcels (newest update first), processed parcels, status counts
    const ParcelList completed = service.completedParcels();
    T1_CHECK(completed.count == 4 && isOrdered(completed, lessByNewestUpdate, true));
    makeParcelIn(service, ParcelStatus::ReadyForCollection);                           // P1005
    makeParcelIn(service, ParcelStatus::OutForDelivery, ParcelType::Large);            // P1006
    makeParcelIn(service, ParcelStatus::Pending);                                      // P1007
    const ParcelList processed = service.processedParcels();
    T1_CHECK(processed.count == 2 && service.completedParcels().count == 4);
    int counts[PARCEL_STATUS_COUNT];
    service.statusCounts(counts);
    int sum = 0;
    for (int i = 0; i < PARCEL_STATUS_COUNT; ++i) {
        sum += counts[i];
    }
    T1_CHECK(sum == service.totalParcels() && sum == 7);
    T1_CHECK(counts[static_cast<int>(ParcelStatus::Collected)] == 1 && counts[static_cast<int>(ParcelStatus::Cancelled)] == 1);
    T1_CHECK(counts[static_cast<int>(ParcelStatus::ReadyForCollection)] == 1 && counts[static_cast<int>(ParcelStatus::OutForDelivery)] == 1);
    T1_CHECK(counts[static_cast<int>(ParcelStatus::Pending)] == 1 && counts[static_cast<int>(ParcelStatus::Received)] == 0);
    checkInvariantsOf(service);
}

void testUpdateAndRemove() {
    testUpdateDetails();
    testCollectAndReturn();
    testCancelAndMissing();
    testRemoveRecord();
    testRecordsAndReports();
}

// ---------------------------------------------------------------- Persistence
const char* const FIXTURE_DIR = "tests/inputs/data/";
const char* const TEMP_PARCELS_A = "tests/outputs/selftest_parcels_a.csv";
const char* const TEMP_PARCELS_B = "tests/outputs/selftest_parcels_b.csv";
const char* const TEMP_IMPORT = "tests/outputs/selftest_import.csv";

bool writeText(const string& path, const string& text) {
    ofstream out(path.c_str(), ios::binary);
    out << text;
    out.flush();
    return static_cast<bool>(out);
}

string readText(const string& path) {
    ifstream in(path.c_str(), ios::binary);
    string text;
    string line;
    while (getline(in, line)) {
        text += line + "\n";
    }
    return text;
}

string fixture(const char* name) {
    return string(FIXTURE_DIR) + name;
}

// Loads the real recipient directory (read only), as the program does at start-up.
void loadDirectory(ParcelService& service) {
    int loaded = 0;
    int skipped = 0;
    service.loadRecipients(RECIPIENT_FILE_PATH, loaded, skipped);
}

bool sameParcel(const Parcel& a, const Parcel& b) {
    return a.parcelId == b.parcelId && a.recipientId == b.recipientId && a.recipientName == b.recipientName &&
           a.deliveryCompany == b.deliveryCompany && a.type == b.type && a.arrivalDateTime == b.arrivalDateTime &&
           a.status == b.status && a.route == b.route && a.lastUpdated == b.lastUpdated && a.remarks == b.remarks;
}

// Every parcel of `a` exists in `b` with all 10 fields equal, and both hold the same number.
bool sameParcels(const ParcelService& a, const ParcelService& b) {
    if (a.totalParcels() != b.totalParcels()) {
        return false;
    }
    const ParcelList all = a.listAll();
    for (int i = 0; i < all.count; ++i) {
        const Parcel* other = b.findById(all.at(i)->parcelId);
        if (other == nullptr || !sameParcel(*all.at(i), *other)) {
            return false;
        }
    }
    return true;
}

// Archive entries of the service as "ID:status:timestamp;" most recent first.
string archiveText(ParcelService& service) {
    ArchiveEntry* entries = nullptr;
    const int count = service.getArchiveEntries(entries);
    string text;
    for (int i = 0; i < count; ++i) {
        text += entries[i].parcelId + ":" + toToken(entries[i].finalStatus) + ":" + entries[i].timestamp + ";";
    }
    delete[] entries;
    return text;
}

struct CallCounter {
    int calls = 0;
};

bool countingCallback(const Parcel&, void* context, string&) {
    ++static_cast<CallCounter*>(context)->calls;
    return true;
}

bool warningStartsWith(const LoadReport& report, int index, const char* text) {
    return index < report.warningCount && report.warnings[index].find(text) == 0;
}

bool warningHas(const LoadReport& report, int index, const char* text) {
    return index < report.warningCount && report.warnings[index].find(text) != string::npos;
}

// Sorts the intake queue one parcel at a time and checks the parcels come out in arrival order (FIFO).
bool intakeIsInArrivalOrder(ParcelService& service) {
    string previous;
    const Parcel* front = nullptr;
    int seen = 0;
    while (service.peekNextIncoming(front).ok) {
        if (!previous.empty() && compareIso(front->arrivalDateTime, previous) < 0) {
            return false;
        }
        previous = front->arrivalDateTime;
        ++seen;
        if (!service.sortNextIncoming(Route::None, "").ok) {
            return false;
        }
    }
    return seen > 1;
}

void testStorageFiles() {
    CallCounter counter;
    LoadReport report;
    // a missing file is "no data yet"
    OpResult result = loadParcels("tests/outputs/does_not_exist.csv", countingCallback, &counter, report);
    T1_CHECK(result.ok && !report.fileFound && report.rowsRead == 0 && counter.calls == 0 && !result.message.empty());
    // a header-only file has no rows
    result = loadParcels(fixture("empty.csv"), countingCallback, &counter, report);
    T1_CHECK(result.ok && report.fileFound && report.rowsRead == 0 && counter.calls == 0);
    // a file that is not CSV at all: every non-blank line is a bad row, nothing crashes
    result = loadParcels(fixture("garbage.txt"), countingCallback, &counter, report);
    T1_CHECK(result.ok && report.rowsRead == 3 && report.skipped == 3 && report.loaded == 0 && counter.calls == 0);
    T1_CHECK(warningStartsWith(report, 0, "line 1: expected 10 columns but found 1"));
    T1_CHECK(warningStartsWith(report, 2, "line 3: expected 10 columns but found 2"));
    // saving into a folder that does not exist fails cleanly
    const ParcelList none(0);
    T1_CHECK(!saveParcels("tests/outputs/no_such_folder/x.csv", none).ok);
    // a commas/quotes record that bypassed the validators is cleaned on the way out
    Parcel odd = makeSortParcel("P1001", "Tan Ah Kow", "DHL", "2025-01-01T10:00:00Z", ParcelStatus::Received);
    odd.remarks = "a,b\"c";
    ParcelList oneList(1);
    oneList.items[0] = &odd;
    T1_CHECK(saveParcels(TEMP_PARCELS_A, oneList).ok);
    const string text = readText(TEMP_PARCELS_A);
    int commasInDataLine = 0;
    const size_t dataStart = text.find('\n') + 1;
    for (size_t i = dataStart; i < text.size(); ++i) {
        commasInDataLine += (text[i] == ',') ? 1 : 0;
    }
    T1_CHECK(commasInDataLine == 9 && text.find("a;b'c") != string::npos);
    // no temporary file is left behind after a successful save
    ifstream leftover((string(TEMP_PARCELS_A) + ".tmp").c_str());
    T1_CHECK(!leftover);
}

void testQuotedSplit() {
    string f[4];
    T1_CHECK(splitCsvLineQuoted("a,b,c", f, 4) == 3 && f[0] == "a" && f[2] == "c");
    T1_CHECK(splitCsvLineQuoted("a,\"b,c\",d", f, 4) == 3 && f[1] == "b,c" && f[2] == "d");
    T1_CHECK(splitCsvLineQuoted("\"say \"\"hi\"\"\",x", f, 4) == 2 && f[0] == "say \"hi\"" && f[1] == "x");
    T1_CHECK(splitCsvLineQuoted("", f, 4) == 1 && f[0].empty());
    T1_CHECK(splitCsvLineQuoted(",,", f, 4) == 3 && f[0].empty() && f[2].empty());
    T1_CHECK(splitCsvLineQuoted("a,b,c,d,e", f, 2) == 5);   // the true count, even beyond maxFields
}

void testLoadSampleFile() {
    ParcelService service;
    loadDirectory(service);
    LoadReport report;
    const OpResult result = service.loadFromFile(SAMPLE_FILE_PATH, true, report);
    T1_CHECK(result.ok && report.fileFound);
    T1_CHECK(report.rowsRead == 60 && report.loaded == 60 && report.skipped == 0 && report.warningCount == 0);
    T1_CHECK(service.totalParcels() == 60 && service.intakeCount() == 8 && service.pendingCount() == 15);
    T1_CHECK(service.archiveCount() == 17);   // 3 cancelled + 8 collected + 3 missing + 3 returned
    T1_CHECK(service.filterByStatus(ParcelStatus::OnHold).count == 4);
    checkInvariantsOf(service);
    // the pending list comes out in priority order
    const ParcelList pending = service.listPending();
    T1_CHECK(pending.count == 15 && isOrdered(pending, higherPriority, true));
    // the archive is newest first
    ArchiveEntry* entries = nullptr;
    const int count = service.getArchiveEntries(entries);
    bool newestFirst = count == 17;
    for (int i = 0; newestFirst && i + 1 < count; ++i) {
        newestFirst = compareIso(entries[i].timestamp, entries[i + 1].timestamp) >= 0;
    }
    T1_CHECK(newestFirst);
    delete[] entries;
    // the recent buffer holds the last 10 arrivals, oldest first
    const ParcelList recent = service.recentRegistrations();
    const ParcelList all = service.listAll();
    string latest;
    for (int i = 0; i < all.count; ++i) {
        latest = (latest.empty() || compareIso(all.at(i)->arrivalDateTime, latest) > 0) ? all.at(i)->arrivalDateTime : latest;
    }
    T1_CHECK(recent.count == RECENT_BUFFER_CAPACITY && isOrdered(recent, lessByArrival, true));
    T1_CHECK(recent.count > 0 && recent.at(recent.count - 1)->arrivalDateTime == latest);
    // the ID counter continues after the highest loaded number (P1060)
    const Parcel* created = nullptr;
    T1_CHECK(service.registerParcel(makeInput("REC001", "Alicia Tan"), created).ok);
    T1_CHECK(created != nullptr && created->parcelId == "P1061");
    // loading the same file again in merge mode skips every duplicate and changes nothing
    ParcelService again;
    loadDirectory(again);
    LoadReport first;
    LoadReport second;
    again.loadFromFile(SAMPLE_FILE_PATH, true, first);
    T1_CHECK(again.loadFromFile(SAMPLE_FILE_PATH, false, second).ok);
    T1_CHECK(second.loaded == 0 && second.skipped == 60 && again.totalParcels() == 60);
    T1_CHECK(warningHas(second, 0, "already registered"));
    checkInvariantsOf(again);
    // the intake queue was rebuilt in arrival order
    ParcelService fifo;
    loadDirectory(fifo);
    fifo.loadFromFile(SAMPLE_FILE_PATH, true, first);
    T1_CHECK(intakeIsInArrivalOrder(fifo));
    // replace mode loads everything again
    T1_CHECK(again.loadFromFile(SAMPLE_FILE_PATH, true, second).ok && second.loaded == 60 && again.totalParcels() == 60);
}

void testRoundTrip() {
    ParcelService original;
    loadDirectory(original);
    LoadReport report;
    original.loadFromFile(SAMPLE_FILE_PATH, true, report);
    T1_CHECK(original.saveToFile(TEMP_PARCELS_A).ok);

    ParcelService copy;
    loadDirectory(copy);
    T1_CHECK(copy.loadFromFile(TEMP_PARCELS_A, true, report).ok && report.loaded == 60 && report.skipped == 0);
    T1_CHECK(sameParcels(original, copy));
    T1_CHECK(copy.intakeCount() == original.intakeCount() && copy.pendingCount() == original.pendingCount());
    T1_CHECK(copy.archiveCount() == original.archiveCount() && archiveText(copy) == archiveText(original));
    T1_CHECK(idsOf(copy.listPending()) == idsOf(original.listPending()));
    T1_CHECK(idsOf(copy.recentRegistrations()) == idsOf(original.recentRegistrations()));
    checkInvariantsOf(copy);

    // save -> load -> save again gives the same file (and reloading twice is harmless)
    T1_CHECK(copy.saveToFile(TEMP_PARCELS_B).ok);
    T1_CHECK(readText(TEMP_PARCELS_A) == readText(TEMP_PARCELS_B) && !readText(TEMP_PARCELS_A).empty());
    T1_CHECK(copy.loadFromFile(TEMP_PARCELS_B, true, report).ok && report.loaded == 60 && sameParcels(original, copy));
    checkInvariantsOf(copy);
}

// Parcels brought to every kind of state through the public operations, saved, loaded into a new service.
void testRoundTripOfLiveData() {
    ParcelService live;
    makeParcelIn(live, ParcelStatus::Collected);
    makeParcelIn(live, ParcelStatus::Cancelled, ParcelType::Fragile);
    makeParcelIn(live, ParcelStatus::Processing, ParcelType::Large);
    makeParcelIn(live, ParcelStatus::OnHold);
    makeParcelIn(live, ParcelStatus::Pending, ParcelType::Document);
    makeParcelIn(live, ParcelStatus::Received);
    T1_CHECK(live.totalParcels() == 6 && live.archiveCount() == 2);
    T1_CHECK(live.saveToFile(TEMP_PARCELS_A).ok);

    ParcelService restored;
    LoadReport report;
    T1_CHECK(restored.loadFromFile(TEMP_PARCELS_A, true, report).ok && report.loaded == 6 && report.skipped == 0);
    T1_CHECK(sameParcels(live, restored));
    T1_CHECK(restored.intakeCount() == 1 && restored.pendingCount() == 1 && restored.archiveCount() == 2);
    T1_CHECK(archiveText(restored) == archiveText(live));
    checkInvariantsOf(restored);
    // the restored service is fully usable: sort, process and complete the restored parcels
    int routed = 0;
    int held = 0;
    T1_CHECK(restored.sortAllIncoming(routed, held) == 1 && restored.pendingCount() == 2);
    const Parcel* selected = nullptr;
    T1_CHECK(restored.processNext(selected).ok && selected != nullptr);
    checkInvariantsOf(restored);
}

void testLoadingBadRows() {
    ParcelService service;
    loadDirectory(service);
    LoadReport report;
    T1_CHECK(service.loadFromFile(fixture("bad_rows.csv"), true, report).ok);
    T1_CHECK(report.rowsRead == 8 && report.loaded == 2 && report.skipped == 6 && report.warningCount == 6);
    T1_CHECK(warningStartsWith(report, 0, "line 3: expected 10 columns"));
    T1_CHECK(warningStartsWith(report, 1, "line 4: Invalid status"));
    T1_CHECK(warningStartsWith(report, 2, "line 5: Parcel ID P2001 is already registered"));
    T1_CHECK(warningStartsWith(report, 3, "line 6: "));
    T1_CHECK(warningStartsWith(report, 4, "line 7: ") && warningHas(report, 4, "Wrong Name"));
    T1_CHECK(warningStartsWith(report, 5, "line 9: "));   // the blank line 8 is ignored, not counted
    T1_CHECK(service.totalParcels() == 2 && service.findById("P2001") != nullptr && service.findById("P2008") != nullptr);
    checkInvariantsOf(service);

    // a file that is missing changes nothing, even in replace mode
    LoadReport missing;
    T1_CHECK(service.loadFromFile("tests/outputs/does_not_exist.csv", true, missing).ok && !missing.fileFound);
    T1_CHECK(service.totalParcels() == 2);
    // a header-only file in replace mode means "start empty"
    T1_CHECK(service.loadFromFile(fixture("empty.csv"), true, missing).ok && service.totalParcels() == 0);
    T1_CHECK(service.intakeCount() == 0 && service.archiveCount() == 0);
    checkInvariantsOf(service);
    // garbage in replace mode: every row skipped, state empty, no crash
    T1_CHECK(service.loadFromFile(fixture("garbage.txt"), true, missing).ok && service.totalParcels() == 0);
    // the ID counter moves past the highest loaded number (P2008), not just past the sample range
    ParcelService numbered;
    loadDirectory(numbered);
    numbered.loadFromFile(fixture("bad_rows.csv"), true, missing);
    const Parcel* next = nullptr;
    T1_CHECK(numbered.registerParcel(makeInput("REC001", "Alicia Tan"), next).ok);
    T1_CHECK(next != nullptr && next->parcelId == "P2009");
}

void testRouteRepair() {
    const string header =
        "parcelId,recipientId,recipientName,deliveryCompany,parcelType,arrivalDateTime,status,route,lastUpdated,remarks\n";
    T1_CHECK(writeText(TEMP_IMPORT,
                       header +
                       "P3001,REC004,Jason Lee,DHL eCommerce,LARGE,2026-11-06T10:30:00Z,PENDING,NONE,2026-11-06T10:30:00Z,\n"
                       "P3002,REC001,Alicia Tan,Campus Express,STANDARD,2026-11-06T09:00:00Z,RECEIVED,COLLECTION,"
                       "2026-11-06T09:00:00Z,\n"
                       "P3003,REC002,Daniel Lim,Pos Laju,FRAGILE,2026-11-06T09:15:00Z,PENDING,SPECIAL_HANDLING,"
                       "2026-11-06T09:15:00Z,\n"
                       "P3004,REC005,Nur Izzah,Ninja Van,STANDARD,2099-01-01T00:00:00Z,RECEIVED,NONE,"
                       "2099-01-01T00:00:00Z,\n"));
    ParcelService service;
    loadDirectory(service);
    LoadReport report;
    // P3004 is dated in the future: saved data is never refused for that (a wrong clock must not lose data)
    T1_CHECK(service.loadFromFile(TEMP_IMPORT, true, report).ok && report.loaded == 4 && report.skipped == 0);
    T1_CHECK(report.warningCount == 2 && warningStartsWith(report, 0, "line 2: ") && warningHas(report, 0, "set to"));
    T1_CHECK(warningStartsWith(report, 1, "line 3: ") && warningHas(report, 1, "cleared"));
    const Parcel* pending = service.findById("P3001");
    const Parcel* received = service.findById("P3002");
    const Parcel* fine = service.findById("P3003");
    T1_CHECK(pending != nullptr && pending->route == Route::Delivery);        // Large parcels are suggested for delivery
    T1_CHECK(received != nullptr && received->route == Route::None);
    T1_CHECK(fine != nullptr && fine->route == Route::SpecialHandling);       // a sensible route is left alone
    T1_CHECK(service.pendingCount() == 2 && service.intakeCount() == 2);
    checkInvariantsOf(service);
}

void testImportExportFixture() {
    ParcelService service;
    loadDirectory(service);
    LoadReport report;
    const OpResult result = service.importWorkbook(fixture("workbook_parcels_export.csv"), false, report);
    T1_CHECK(result.ok && report.rowsRead == 10 && report.loaded == 10 && report.skipped == 0 && report.warningCount == 0);
    T1_CHECK(service.totalParcels() == 10 && service.intakeCount() == 1 && service.pendingCount() == 1);
    T1_CHECK(service.archiveCount() == 4);   // collected, missing, returned, cancelled
    struct Expect {
        const char* id;
        ParcelStatus status;
        Route route;
    };
    const Expect expected[] = {
        {"P1001", ParcelStatus::Received, Route::None},
        {"P1002", ParcelStatus::Processing, Route::SpecialHandling},
        {"P1003", ParcelStatus::ReadyForCollection, Route::Collection},
        {"P1004", ParcelStatus::Pending, Route::Delivery},
        {"P1005", ParcelStatus::OutForDelivery, Route::Delivery},
        {"P1006", ParcelStatus::OnHold, Route::Hold},
        {"P1007", ParcelStatus::Collected, Route::Collection},
        {"P1008", ParcelStatus::Missing, Route::SpecialHandling},
        {"P1009", ParcelStatus::Returned, Route::ReturnToSender},
        {"P1010", ParcelStatus::Cancelled, Route::None},
    };
    for (int i = 0; i < 10; ++i) {
        const Parcel* p = service.findById(expected[i].id);
        T1_CHECK_MSG(p != nullptr && p->status == expected[i].status && p->route == expected[i].route, expected[i].id);
        T1_CHECK(p != nullptr && p->lastUpdated == p->arrivalDateTime);   // derived: lastUpdated = arrival
    }
    const Parcel* first = service.findById("P1001");
    T1_CHECK(first != nullptr && first->arrivalDateTime == "2026-11-06T09:00:00Z" && first->remarks == "Normal parcel");
    T1_CHECK(first != nullptr && first->deliveryCompany == "Campus Express" && first->type == ParcelType::Standard);
    const Parcel* missing = service.findById("P1008");
    T1_CHECK(missing != nullptr && missing->remarks == "Reported missing; investigation required");
    checkInvariantsOf(service);
}

void testImportProblemsFixture() {
    ParcelService service;
    loadDirectory(service);
    LoadReport report;
    T1_CHECK(service.importWorkbook(fixture("workbook_parcels_problems.csv"), false, report).ok);
    T1_CHECK(report.rowsRead == 11 && report.loaded == 3 && report.skipped == 8 && report.warningCount == 8);
    T1_CHECK(warningStartsWith(report, 0, "line 3: ") && warningHas(report, 0, "already registered"));
    T1_CHECK(warningStartsWith(report, 1, "line 4: ") && warningHas(report, 1, "does not match"));
    T1_CHECK(warningStartsWith(report, 2, "line 5: "));   // bad date
    T1_CHECK(warningStartsWith(report, 3, "line 6: ") && warningHas(report, 3, "Unknown status 'Shipped'"));
    T1_CHECK(warningStartsWith(report, 4, "line 7: "));   // bad Parcel ID
    T1_CHECK(warningStartsWith(report, 5, "line 8: "));   // bad name
    T1_CHECK(warningStartsWith(report, 6, "line 9: ") && warningHas(report, 6, "Unknown parcel type 'Hologram'"));
    T1_CHECK(warningStartsWith(report, 7, "line 10: ") && warningHas(report, 7, "too few columns"));
    const Parcel* quoted = service.findById("P1017");
    T1_CHECK(quoted != nullptr && quoted->remarks == "quoted; comma in notes");   // quoted comma kept, as ';'
    const Parcel* hold = service.findById("P1018");
    T1_CHECK(hold != nullptr && hold->status == ParcelStatus::OnHold && hold->route == Route::Hold);
    T1_CHECK(service.totalParcels() == 3 && service.findById("P1001") != nullptr);
    checkInvariantsOf(service);

    // merge keeps what is there; replace discards it
    T1_CHECK(service.importWorkbook(fixture("workbook_parcels_export.csv"), false, report).ok);
    T1_CHECK(report.loaded == 9 && report.skipped == 1 && service.totalParcels() == 12);   // P1001 already existed
    T1_CHECK(service.importWorkbook(fixture("workbook_parcels_export.csv"), true, report).ok);
    T1_CHECK(report.loaded == 10 && service.totalParcels() == 10 && service.findById("P1017") == nullptr);
    checkInvariantsOf(service);
}

void testImportLayouts() {
    const string header = "ParcelID,RecipientID,RecipientName,CompanyID,DeliveryCompany,ParcelType,CategoryID,"
                          "ArrivalDateTime,ParcelStatus,HandlingNotes";
    const string row = "P1001,REC001,Alicia Tan,COMP001,Campus Express,Standard Parcel,CAT001,2026-11-06 09:00,Received,ok";
    LoadReport report;
    // the plainest file: header and one row, LF line ends, no title rows, no BOM
    {
        ParcelService service;
        loadDirectory(service);
        T1_CHECK(writeText(TEMP_IMPORT, header + "\n" + row + "\n"));
        T1_CHECK(service.importWorkbook(TEMP_IMPORT, false, report).ok && report.loaded == 1 && report.rowsRead == 1);
    }
    // an Excel export: BOM, CRLF, title rows, a padded blank row before and after the data
    {
        ParcelService service;
        loadDirectory(service);
        T1_CHECK(writeText(TEMP_IMPORT, "\xEF\xBB\xBF" "PARCELS,,,,\r\nSome instructions,,,,\r\n,,,,\r\n" + header +
                                            "\r\n" + row + "\r\n,,,,,,,,,\r\n"));
        T1_CHECK(service.importWorkbook(TEMP_IMPORT, false, report).ok);
        T1_CHECK(report.loaded == 1 && report.skipped == 0 && report.rowsRead == 1);
    }
    // columns in another order, optional columns absent
    {
        ParcelService service;
        loadDirectory(service);
        T1_CHECK(writeText(TEMP_IMPORT,
                           "ParcelStatus,ParcelID,RecipientID,RecipientName,DeliveryCompany,ArrivalDateTime,ParcelType\n"
                           "Pending,P1002,REC002,Daniel Lim,Pos Laju,2026-11-06 09:15:30,Fragile Parcel\n"));
        T1_CHECK(service.importWorkbook(TEMP_IMPORT, false, report).ok && report.loaded == 1);
        const Parcel* p = service.findById("P1002");
        T1_CHECK(p != nullptr && p->status == ParcelStatus::Pending && p->type == ParcelType::Fragile);
        T1_CHECK(p != nullptr && p->arrivalDateTime == "2026-11-06T09:15:30Z" && p->route == Route::SpecialHandling);
        T1_CHECK(service.pendingCount() == 1);
        checkInvariantsOf(service);
    }
    // failures: nothing is imported and an existing state is untouched, even in replace mode
    {
        ParcelService service;
        loadDirectory(service);
        service.loadFromFile(SAMPLE_FILE_PATH, true, report);
        T1_CHECK(service.totalParcels() == 60);
        T1_CHECK(writeText(TEMP_IMPORT, "ParcelID,RecipientID,RecipientName,DeliveryCompany,ParcelType,ParcelStatus\n"));
        OpResult result = service.importWorkbook(TEMP_IMPORT, true, report);
        T1_CHECK(!result.ok && result.message.find("ArrivalDateTime") != string::npos);   // names the missing column
        result = service.importWorkbook(fixture("garbage.txt"), true, report);
        T1_CHECK(!result.ok && result.message.find("header") != string::npos);
        result = service.importWorkbook("tests/outputs/does_not_exist.csv", true, report);
        T1_CHECK(!result.ok);
        T1_CHECK(service.totalParcels() == 60);
        checkInvariantsOf(service);
    }
}

void testRecipientsFile() {
    RecipientDirectory directory;
    int loaded = 0;
    int skipped = 0;
    T1_CHECK(directory.loadFromCsv(RECIPIENT_FILE_PATH, loaded, skipped).ok && loaded == 10 && skipped == 0);
    T1_CHECK(directory.find("REC010") != nullptr && directory.find("REC011") == nullptr);
}

void testPersistence() {
    testStorageFiles();
    testQuotedSplit();
    testRecipientsFile();
    testLoadSampleFile();
    testRoundTrip();
    testRoundTripOfLiveData();
    testLoadingBadRows();
    testRouteRepair();
    testImportExportFixture();
    testImportProblemsFixture();
    testImportLayouts();
}

// ---------------------------------------------------------------- Exceptions (R5)
// Every test below checks two things: the operation FAILS with the expected message, and nothing changed
// (the four counts and the structure invariants are the same as before).
struct Counts {
    int total;
    int intake;
    int pending;
    int archive;
};

Counts countsOf(const ParcelService& service) {
    return Counts{service.totalParcels(), service.intakeCount(), service.pendingCount(), service.archiveCount()};
}

bool sameCounts(const Counts& a, const Counts& b) {
    return a.total == b.total && a.intake == b.intake && a.pending == b.pending && a.archive == b.archive;
}

// Fails with `expectedText` in the message and leaves the counts alone.
void expectRefused(const ParcelService& service, const Counts& before, const OpResult& result, const char* expectedText,
                   const char* what) {
    T1_CHECK_MSG(!result.ok, what);
    T1_CHECK_MSG(result.message.find(expectedText) != string::npos, (string(what) + ": " + result.message).c_str());
    T1_CHECK_MSG(sameCounts(before, countsOf(service)), what);
    checkInvariantsOf(service);
}

// One parcel in every interesting status (no recipient directory loaded).
struct Population {
    string received, pending, onHold, processing, ready, collected, returned, cancelled, missing;
};

Population populate(ParcelService& service) {
    Population p;
    p.collected = makeParcelIn(service, ParcelStatus::Collected)->parcelId;   // finished ones first: the
    p.returned = makeParcelIn(service, ParcelStatus::Returned)->parcelId;     // helper needs an empty intake
    p.cancelled = makeParcelIn(service, ParcelStatus::Cancelled)->parcelId;   // queue and heap
    p.missing = makeParcelIn(service, ParcelStatus::Missing)->parcelId;
    p.ready = makeParcelIn(service, ParcelStatus::ReadyForCollection)->parcelId;
    p.processing = makeParcelIn(service, ParcelStatus::Processing)->parcelId;
    p.onHold = makeParcelIn(service, ParcelStatus::OnHold)->parcelId;
    p.pending = makeParcelIn(service, ParcelStatus::Pending)->parcelId;
    p.received = makeParcelIn(service, ParcelStatus::Received)->parcelId;
    return p;
}

void testExceptionDuplicateId() {
    ParcelService service;
    NewParcelInput in = makeInput("REC901", "Tan Ah Kow");
    in.parcelId = "P5001";
    const Parcel* created = nullptr;
    T1_CHECK(service.registerParcel(in, created).ok);
    const Counts before = countsOf(service);
    expectRefused(service, before, service.registerParcel(in, created), "already registered", "same ID again");
    in.parcelId = "p5001";
    expectRefused(service, before, service.registerParcel(in, created), "already registered", "same ID, lower case");
    T1_CHECK(created == nullptr);
}

void testExceptionInvalidRecipient() {
    ParcelService service;
    loadDirectory(service);
    const Counts before = countsOf(service);
    const Parcel* created = nullptr;
    NewParcelInput in = makeInput("R12", "Alicia Tan");
    expectRefused(service, before, service.registerParcel(in, created), "Invalid Recipient ID", "bad recipient ID");
    in = makeInput("REC001", "J0hn");
    expectRefused(service, before, service.registerParcel(in, created), "Invalid Recipient Name", "bad name");
    in = makeInput("REC001", "Wrong Name");
    expectRefused(service, before, service.registerParcel(in, created), "is registered as 'Alicia Tan'", "name mismatch");
    in = makeInput("REC777", "Some Person");
    expectRefused(service, before, service.registerParcel(in, created), "not in the recipient directory", "not in directory");
    // without a directory the consistency rule applies
    ParcelService plain;
    T1_CHECK(plain.registerParcel(makeInput("REC901", "Tan Ah Kow"), created).ok);
    const Counts plainBefore = countsOf(plain);
    expectRefused(plain, plainBefore, plain.registerParcel(makeInput("REC901", "Someone Else"), created),
                  "already registered as 'Tan Ah Kow'", "consistency without a directory");
    // an edit is held to the same rule
    ParcelService live;
    const Population pop = populate(live);
    const Counts liveBefore = countsOf(live);
    ParcelEdit edit;
    edit.setName = true;
    edit.name = "J0hn";
    expectRefused(live, liveBefore, live.updateParcelDetails(pop.pending, edit), "Invalid Recipient Name", "edit with bad name");
}

void testExceptionMissingInformation() {
    ParcelService service;
    const Counts before = countsOf(service);
    const Parcel* created = nullptr;
    NewParcelInput in = makeInput("", "Tan Ah Kow");
    expectRefused(service, before, service.registerParcel(in, created), "Missing information: Recipient ID", "no recipient ID");
    in = makeInput("REC901", "   ");
    expectRefused(service, before, service.registerParcel(in, created), "Missing information: Recipient Name", "blank name");
    in = makeInput("REC901", "Tan Ah Kow");
    in.deliveryCompany = "";
    expectRefused(service, before, service.registerParcel(in, created), "Missing information: Delivery Company", "no company");
    in = makeInput("", "");
    in.deliveryCompany = "  ";
    const OpResult all = service.registerParcel(in, created);   // every missing field is named in one message
    expectRefused(service, before, all, "Recipient ID", "all blank");
    T1_CHECK(all.message.find("Recipient Name") != string::npos && all.message.find("Delivery Company") != string::npos);
    T1_CHECK(countLines(all.message) == 3);
}

void testExceptionParcelMissing() {
    ParcelService service;
    const Population pop = populate(service);
    const Counts before = countsOf(service);
    expectRefused(service, before, service.reportMissing(pop.pending, "  "), "Missing information", "note required");
    expectRefused(service, before, service.reportMissing("P9999", "Lost"), "No parcel found with ID P9999", "unknown ID");
    // from two different statuses
    T1_CHECK(service.reportMissing(pop.pending, "Lost at sorting").ok);
    T1_CHECK(service.reportMissing(pop.ready, "Not at the counter").ok);
    T1_CHECK(service.archiveCount() == before.archive + 2 && service.pendingCount() == before.pending - 1);
    T1_CHECK(service.findById(pop.pending)->status == ParcelStatus::Missing);
    checkInvariantsOf(service);
    // reporting it again
    const Counts after = countsOf(service);
    expectRefused(service, after, service.reportMissing(pop.pending, "Again"), "already Missing (completed)", "missing twice");
    expectRefused(service, after, service.reportMissing(pop.collected, "Too late"), "already Collected (completed)",
                  "collected parcel reported missing");
}

void testExceptionSearchNotFound() {
    ParcelService service;
    const Population pop = populate(service);
    const Counts before = countsOf(service);
    T1_CHECK(service.findById("P9999") == nullptr && service.findById("") == nullptr);
    T1_CHECK(service.searchByRecipientId("REC999").count == 0);
    T1_CHECK(service.searchByNameContains("Zzzz").count == 0 && service.searchByNameContains("   ").count == 0);
    T1_CHECK(service.searchByCompany("Nowhere Express").count == 0);
    T1_CHECK(service.searchByRecipientId("R999999").count == 0);   // a valid ID that nobody has
    expectRefused(service, before, service.canRemove("P9999"), "No parcel found", "remove unknown");
    expectRefused(service, before, service.markCollected("P9999", ""), "No parcel found", "collect unknown");
    expectRefused(service, before, service.completeProcessing("P9999", ""), "No parcel found", "complete unknown");
    expectRefused(service, before, service.updateParcelDetails("P9999", ParcelEdit()), "No parcel found", "edit unknown");
    T1_CHECK(!pop.received.empty());
    // the same lookups on an EMPTY registry
    ParcelService empty;
    T1_CHECK(empty.findById("P1001") == nullptr && empty.searchByRecipientId("REC001").count == 0);
    T1_CHECK(empty.searchByNameContains("a").count == 0 && empty.searchByCompany("GDEX").count == 0);
}

void testExceptionAlreadyCompleted() {
    ParcelService service;
    const Population pop = populate(service);
    const Counts before = countsOf(service);
    const string finished[] = {pop.collected, pop.returned, pop.cancelled, pop.missing};
    const char* const names[] = {"Collected", "Returned", "Cancelled", "Missing"};
    for (int i = 0; i < 4; ++i) {
        const string& id = finished[i];
        const string expected = string("already ") + names[i] + " (completed)";
        expectRefused(service, before, service.completeProcessing(id, "Done"), expected.c_str(), "complete");
        expectRefused(service, before, service.markCollected(id, ""), expected.c_str(), "collect");
        expectRefused(service, before, service.markReturned(id, "Refused"), expected.c_str(), "return");
        expectRefused(service, before, service.cancelParcel(id, "Duplicate"), expected.c_str(), "cancel");
        expectRefused(service, before, service.reportMissing(id, "Lost"), expected.c_str(), "missing");
        expectRefused(service, before, service.checkNotFinished(id), expected.c_str(), "checkNotFinished");
        expectRefused(service, before, service.updateParcelDetails(id, ParcelEdit()), "can only be edited", "edit");
        T1_CHECK(!service.holdParcel(id, "Checking").ok && !service.releaseHold(id).ok);
        T1_CHECK(sameCounts(before, countsOf(service)));
    }
    // one wording for the same fact, whichever operation reports it
    T1_CHECK(service.completeProcessing(pop.collected, "").message == service.markCollected(pop.collected, "").message);
    T1_CHECK(service.checkNotFinished(pop.pending).ok && service.checkNotFinished(pop.ready).ok);
}

void testExceptionInvalidTransitions() {
    ParcelService service;
    const Population pop = populate(service);
    const Counts before = countsOf(service);
    expectRefused(service, before, service.markCollected(pop.received, ""), "only a parcel that is Ready", "collect a Received parcel");
    expectRefused(service, before, service.markCollected(pop.pending, ""), "only a parcel that is Ready", "collect a Pending parcel");
    expectRefused(service, before, service.holdParcel(pop.received, "Check"), "only Pending or Processing", "hold a Received parcel");
    expectRefused(service, before, service.releaseHold(pop.pending), "not On Hold", "release a Pending parcel");
    expectRefused(service, before, service.completeProcessing(pop.pending, ""), "not in Processing", "complete a Pending parcel");
    expectRefused(service, before, service.completeProcessing(pop.received, ""), "sort and process it first", "complete a Received parcel");
    expectRefused(service, before, service.completeProcessing(pop.ready, ""), "processing is complete", "complete a Ready parcel");
    expectRefused(service, before, service.completeProcessing(pop.onHold, ""), "release it from hold first", "complete a held parcel");
    expectRefused(service, before, service.canRemove(pop.pending), "only Received", "remove a Pending parcel");
    expectRefused(service, before, service.removeRecord(pop.collected), "only Received", "remove a Collected parcel");
}

void testExceptionEmptyCollections() {
    ParcelService service;
    const Counts before = countsOf(service);
    const Parcel* none = nullptr;
    expectRefused(service, before, service.peekNextIncoming(none), "No incoming parcels", "peek, empty intake");
    expectRefused(service, before, service.sortNextIncoming(Route::None, ""), "No incoming parcels", "sort next, empty intake");
    expectRefused(service, before, service.processNext(none), "no pending parcels", "process next, empty heap");
    int routed = 0;
    int held = 0;
    T1_CHECK(service.sortAllIncoming(routed, held) == 0 && routed == 0 && held == 0);
    T1_CHECK(service.listPending().count == 0 && service.listAll().count == 0 && service.recentRegistrations().count == 0);
    T1_CHECK(service.processedParcels().count == 0 && service.completedParcels().count == 0);
    ArchiveEntry* entries = nullptr;
    T1_CHECK(service.getArchiveEntries(entries) == 0 && entries == nullptr);
    int counts[PARCEL_STATUS_COUNT];
    service.statusCounts(counts);
    int sum = 0;
    for (int i = 0; i < PARCEL_STATUS_COUNT; ++i) {
        sum += counts[i];
    }
    T1_CHECK(sum == 0);
    ArchiveEntry latest;
    T1_CHECK(!service.latestArchiveEntry(latest));
    // registry with parcels, but nothing waiting in the heap or the archive
    ParcelService onlyReceived;
    makeParcelIn(onlyReceived, ParcelStatus::Received);
    const Counts mid = countsOf(onlyReceived);
    expectRefused(onlyReceived, mid, onlyReceived.processNext(none), "no pending parcels", "heap empty, intake not");
    T1_CHECK(onlyReceived.listPending().count == 0 && onlyReceived.archiveCount() == 0);
    T1_CHECK(onlyReceived.getArchiveEntries(entries) == 0);
}

void testExceptionBadInput() {
    const string longText(5000, 'A');
    // over-long input is rejected AND the message does not repeat 5000 characters
    const OpResult id = validateParcelId(longText);
    const OpResult recipient = validateRecipientId(longText);
    const OpResult arrival = validateArrival(longText);
    T1_CHECK(!id.ok && id.message.size() < 250 && id.message.find("...") != string::npos);
    T1_CHECK(!recipient.ok && recipient.message.size() < 250);
    T1_CHECK(!arrival.ok && arrival.message.size() < 250);
    T1_CHECK(!validateRecipientName(longText).ok && !validateCompany(longText).ok && !validateRemarks(longText).ok);
    T1_CHECK(!validateRecipientName(string(MAX_NAME_LEN + 1, 'a')).ok && validateRecipientName(string(MAX_NAME_LEN, 'a')).ok);
    ParcelService service;
    const OpResult unknown = service.markCollected(longText, "");
    T1_CHECK(!unknown.ok && unknown.message.size() < 250);
    // whitespace-only values count as missing
    T1_CHECK(validateRecipientName("   ").message.find("Missing information") == 0);
    T1_CHECK(validateParcelId("\t ").message.find("Missing information") == 0);
    // invalid calendar dates and a date in the future
    const Counts before = countsOf(service);
    const Parcel* created = nullptr;
    NewParcelInput in = makeInput("REC901", "Tan Ah Kow");
    in.arrivalDateTime = "2025-02-30 10:00";
    expectRefused(service, before, service.registerParcel(in, created), "Invalid Arrival Date/Time", "30 February");
    in.arrivalDateTime = "2025-13-01 10:00";
    expectRefused(service, before, service.registerParcel(in, created), "Invalid Arrival Date/Time", "month 13");
    in.arrivalDateTime = "not a date";
    expectRefused(service, before, service.registerParcel(in, created), "Invalid Arrival Date/Time", "text, not a date");
    in.arrivalDateTime = "2099-01-01 10:00";
    expectRefused(service, before, service.registerParcel(in, created), "cannot be in the future", "future arrival");
    // commas, quotes and control characters never reach a CSV file
    T1_CHECK(!validateRemarks("a,b").ok && !validateRemarks("a\"b").ok && !validateRemarks("a\tb").ok);
}

void testExceptionFilesAndStorage() {
    ParcelService live;
    const Population pop = populate(live);
    const Counts before = countsOf(live);
    // unwritable folder: the save fails with a message and the data in memory is untouched
    const OpResult saved = live.saveToFile("tests/outputs/no_such_folder/parcels.csv");
    expectRefused(live, before, saved, "Cannot write the parcel file", "unwritable folder");
    // a corrupt file in merge mode adds only its valid rows and breaks nothing
    ParcelService service;
    loadDirectory(service);
    LoadReport report;
    T1_CHECK(service.loadFromFile(fixture("bad_rows.csv"), true, report).ok);
    const Counts loaded = countsOf(service);
    T1_CHECK(report.skipped == 6 && loaded.total == 2);
    T1_CHECK(service.loadFromFile(fixture("garbage.txt"), false, report).ok && report.loaded == 0);
    T1_CHECK(sameCounts(loaded, countsOf(service)));
    checkInvariantsOf(service);
    // an unreadable import changes nothing
    expectRefused(service, loaded, service.importWorkbook("tests/outputs/does_not_exist.csv", true, report),
                  "Cannot open the file", "import of a missing file");
    T1_CHECK(!pop.pending.empty());
}

void testExceptions() {
    testExceptionDuplicateId();
    testExceptionInvalidRecipient();
    testExceptionMissingInformation();
    testExceptionParcelMissing();
    testExceptionSearchNotFound();
    testExceptionAlreadyCompleted();
    testExceptionInvalidTransitions();
    testExceptionEmptyCollections();
    testExceptionBadInput();
    testExceptionFilesAndStorage();
}

// ---------------------------------------------------------------- Api and statistics
void testApiQueries() {
    ParcelService service;
    const Population pop = populate(service);
    // parcelExists
    T1_CHECK(parcelExistsIn(service, pop.pending));
    T1_CHECK(parcelExistsIn(service, "  p" + pop.pending.substr(1) + " "));   // lower case, spaces around
    T1_CHECK(!parcelExistsIn(service, "P9999") && !parcelExistsIn(service, "") && !parcelExistsIn(service, "nonsense"));
    // getParcelStatus
    string status = "unchanged";
    T1_CHECK(getParcelStatusIn(service, pop.ready, status) && status == "Ready for Collection");
    T1_CHECK(getParcelStatusIn(service, pop.onHold, status) && status == "On Hold");
    T1_CHECK(getParcelStatusIn(service, pop.collected, status) && status == "Collected");
    status = "unchanged";
    T1_CHECK(!getParcelStatusIn(service, "P9999", status) && status == "unchanged");
    // getParcelSummary
    const Parcel* pending = service.findById(pop.pending);
    string line = "unchanged";
    T1_CHECK(pending != nullptr && getParcelSummaryIn(service, pop.pending, line));
    const string expected = pop.pending + " | Tan Ah Kow (REC901) | Standard Parcel | Pending | " + toDisplay(pending->route);
    T1_CHECK_MSG(line == expected, line.c_str());
    line = "unchanged";
    T1_CHECK(!getParcelSummaryIn(service, "P9999", line) && line == "unchanged");
}

void testApiCopies() {
    ParcelService empty;
    Parcel* none = reinterpret_cast<Parcel*>(1);   // must be reset to nullptr
    T1_CHECK(copyAllParcelsIn(empty, none) == 0 && none == nullptr);

    ParcelService service;
    populate(service);
    Parcel* copies = nullptr;
    const int count = copyAllParcelsIn(service, copies);
    T1_CHECK(count == service.totalParcels() && copies != nullptr);
    bool sameFields = true;
    bool byArrival = true;
    for (int i = 0; i < count; ++i) {
        const Parcel* original = service.findById(copies[i].parcelId);
        sameFields = sameFields && original != nullptr && sameParcel(*original, copies[i]) && original != &copies[i];
        byArrival = byArrival && (i == 0 || compareIso(copies[i - 1].arrivalDateTime, copies[i].arrivalDateTime) <= 0);
    }
    T1_CHECK(sameFields && byArrival);
    // the copies are independent: changing one does not change the service's parcel
    const string id = copies[0].parcelId;
    const string before = service.findById(id)->recipientName;
    copies[0].recipientName = "Changed Copy";
    T1_CHECK(service.findById(id)->recipientName == before);
    delete[] copies;

    // oldest arrival first, even when the parcels were registered newest first (the registry itself keeps no order)
    ParcelService reversed;
    const char* const arrivals[] = {"2025-01-09T10:00:00Z", "2025-01-08T10:00:00Z", "2025-01-07T10:00:00Z",
                                    "2025-01-06T10:00:00Z", "2025-01-05T10:00:00Z", "2025-01-04T10:00:00Z"};
    for (int i = 0; i < 6; ++i) {
        registerTyped(reversed, ParcelType::Standard, arrivals[i]);
    }
    Parcel* ordered = nullptr;
    T1_CHECK(copyAllParcelsIn(reversed, ordered) == 6);
    for (int i = 0; i < 6; ++i) {
        T1_CHECK(ordered != nullptr && ordered[i].arrivalDateTime == arrivals[5 - i]);
    }
    delete[] ordered;

    Parcel one;
    T1_CHECK(getParcelCopyIn(service, id, one) && one.parcelId == id && one.recipientName == before);
    one.parcelId = "unchanged";
    T1_CHECK(!getParcelCopyIn(service, "P9999", one) && one.parcelId == "unchanged");
    checkInvariantsOf(service);
}

void testStructureStats() {
    ParcelService empty;
    const StructureStats none = empty.structureStats();
    T1_CHECK(none.registrySize == 0 && none.usedBuckets == 0 && none.longestChain == 0 && none.loadFactor == 0.0);
    T1_CHECK(none.intakeSize == 0 && none.intakeFrontId.empty() && none.heapSize == 0 && none.heapTopId.empty());
    T1_CHECK(none.stackDepth == 0 && none.stackTopText.empty() && none.recentCount == 0);
    T1_CHECK(none.recentCapacity == RECENT_BUFFER_CAPACITY && none.buckets >= HASH_INITIAL_BUCKETS);

    ParcelService service;
    const Population pop = populate(service);
    const StructureStats s = service.structureStats();
    T1_CHECK(s.registrySize == 9 && s.buckets >= HASH_INITIAL_BUCKETS);
    T1_CHECK(s.usedBuckets >= 1 && s.usedBuckets <= s.registrySize && s.longestChain >= 1);
    T1_CHECK(s.loadFactor > 0.0 && s.loadFactor <= HASH_MAX_LOAD);
    T1_CHECK(s.intakeSize == 1 && s.intakeFrontId == pop.received);
    T1_CHECK(s.heapSize == 1 && s.heapTopId == pop.pending);
    T1_CHECK(s.stackDepth == 4 && s.stackTopText == pop.missing + " Missing");   // the newest final record
    T1_CHECK(s.recentCount == 9 && s.recentCapacity == RECENT_BUFFER_CAPACITY);
}

void testApi() {
    testApiQueries();
    testApiCopies();
    testStructureStats();
}

// ---------------------------------------------------------------- Stress and fuzz (only with --selftest --stress)
// A small linear congruential generator (64-bit) with a fixed seed, so every run does exactly the same "random" things.
class StressRandom {
public:
    explicit StressRandom(unsigned long long seed) : m_state(seed) {}
    unsigned next() {
        m_state = m_state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<unsigned>(m_state >> 33);
    }
    int below(int n) { return static_cast<int>(next() % static_cast<unsigned>(n)); }

private:
    unsigned long long m_state;
};

double msSince(clock_t start) {
    return 1000.0 * static_cast<double>(clock() - start) / static_cast<double>(CLOCKS_PER_SEC);
}

string twoDigits(int n) {
    return (n < 10 ? "0" : "") + to_string(n);
}

// A believable arrival time in January 2025 (always in the past, always valid).
string randomArrival(StressRandom& rng) {
    return "2025-01-" + twoDigits(1 + rng.below(28)) + " " + twoDigits(rng.below(24)) + ":" + twoDigits(rng.below(60));
}

void printTiming(const char* what, int count, double ms) {
    cout << "STRESS " << what << ": " << count << " in " << ms << " ms\n";
}

void testStressBulk() {
    ParcelService service;
    loadDirectory(service);
    LoadReport report;
    service.loadFromFile(SAMPLE_FILE_PATH, true, report);
    T1_CHECK(report.loaded == 60);
    string ids[10];
    string names[10];
    int recipients = 0;
    service.recipientDirectory().forEach([&](const RecipientRecord& r) {
        if (recipients < 10) {
            ids[recipients] = r.recipientId;
            names[recipients] = r.recipientName;
            ++recipients;
        }
    });
    T1_CHECK(recipients == 10);

    // 5,000 registrations on top of the 60 sample parcels (team-style IDs P1061 ...)
    const int BULK = 5000;
    StressRandom rng(12345);
    int registered = 0;
    clock_t start = clock();
    for (int i = 0; i < BULK; ++i) {
        const int r = rng.below(recipients);
        NewParcelInput in = makeInput(ids[r], names[r]);
        in.deliveryCompany = KNOWN_COMPANIES[rng.below(KNOWN_COMPANY_COUNT)];
        in.type = static_cast<ParcelType>(rng.below(PARCEL_TYPE_COUNT));
        in.arrivalDateTime = randomArrival(rng);
        const Parcel* created = nullptr;
        registered += service.registerParcel(in, created).ok ? 1 : 0;
    }
    printTiming("registrations", BULK, msSince(start));
    T1_CHECK(registered == BULK && service.totalParcels() == 60 + BULK);
    const StructureStats stats = service.structureStats();
    cout << "STRESS hash table: " << stats.registrySize << " parcels, " << stats.buckets << " buckets, load factor "
         << stats.loadFactor << ", longest chain " << stats.longestChain << ", buckets in use " << stats.usedBuckets << "\n";
    T1_CHECK(stats.loadFactor <= HASH_MAX_LOAD);
    checkInvariantsOf(service);   // start

    // 5,000 lookups by ID: hash table vs a linear scan of a snapshot (a measured demonstration for the Q&A)
    int found = 0;
    start = clock();
    for (int i = 0; i < BULK; ++i) {
        found += service.findById(formatParcelId(FIRST_GENERATED_PARCEL_NUMBER + i)) != nullptr ? 1 : 0;
    }
    const double hashMs = msSince(start);
    printTiming("hash lookups", BULK, hashMs);
    T1_CHECK(found == BULK);
    const ParcelList snapshot = service.listAll();
    int scanned = 0;
    start = clock();
    for (int i = 0; i < BULK; ++i) {
        const string wanted = formatParcelId(FIRST_GENERATED_PARCEL_NUMBER + i);
        for (int k = 0; k < snapshot.count; ++k) {
            if (snapshot.at(k)->parcelId == wanted) {
                ++scanned;
                break;
            }
        }
    }
    printTiming("linear-scan lookups", BULK, msSince(start));
    T1_CHECK(scanned == BULK);

    // sort everything that arrived, then take the parcels out in priority order
    ParcelList toSort = service.listAll();
    start = clock();
    sortParcels(toSort, SortKey::Arrival, true);
    printTiming("merge sort of parcels", toSort.count, msSince(start));
    T1_CHECK(isOrdered(toSort, lessByArrival, true));
    int routed = 0;
    int held = 0;
    const int received = service.intakeCount();
    T1_CHECK(service.sortAllIncoming(routed, held) == received && service.intakeCount() == 0);
    T1_CHECK(service.pendingCount() == 15 + received);   // the sample already had 15 pending parcels
    checkInvariantsOf(service);   // middle
    const int pending = service.pendingCount();
    const Parcel* previous = nullptr;
    int outOfOrder = 0;
    int taken = 0;
    start = clock();
    for (int i = 0; i < pending; ++i) {
        const Parcel* selected = nullptr;
        if (!service.processNext(selected).ok) {
            break;
        }
        ++taken;
        if (previous != nullptr && higherPriority(const_cast<Parcel*>(selected), const_cast<Parcel*>(previous))) {
            ++outOfOrder;   // the new one outranks the one before it: the heap gave a wrong order
        }
        previous = selected;
    }
    printTiming("heap extractions", taken, msSince(start));
    T1_CHECK(taken == pending && outOfOrder == 0 && service.pendingCount() == 0);
    checkInvariantsOf(service);   // end
}

void testFuzz() {
    const unsigned long long SEED = 20251108ULL;
    const int STEPS = 20000;
    const int MAX_PARCELS = 120;   // then a fresh service is started (invariant checking is O(n^2))
    StressRandom rng(SEED);
    ParcelService* service = new ParcelService();
    int rollovers = 0;
    int succeeded = 0;
    for (int step = 0; step < STEPS; ++step) {
        if (service->totalParcels() >= MAX_PARCELS) {
            delete service;
            service = new ParcelService();
            ++rollovers;
        }
        const int roll = rng.below(100);
        const ParcelList all = service->listAll();
        const string id = all.count > 0 ? all.at(rng.below(all.count))->parcelId : "P9999";
        string operation;
        OpResult result = OpResult::fail("");
        const Parcel* parcel = nullptr;
        if (roll < 25) {
            NewParcelInput in = makeInput("REC901", "Tan Ah Kow");
            in.type = static_cast<ParcelType>(rng.below(PARCEL_TYPE_COUNT));
            in.arrivalDateTime = randomArrival(rng);
            operation = "register";
            result = service->registerParcel(in, parcel);
        } else if (roll < 40) {
            operation = "sortNextIncoming";
            result = service->sortNextIncoming(Route::None, "");
        } else if (roll < 55) {
            operation = "processNext";
            result = service->processNext(parcel);
        } else if (roll < 65) {
            operation = "completeProcessing " + id;
            result = service->completeProcessing(id, "Done");
        } else if (roll < 70) {
            operation = "holdParcel " + id;
            result = service->holdParcel(id, "Check");
        } else if (roll < 75) {
            operation = "releaseHold " + id;
            result = service->releaseHold(id);
        } else if (roll < 80) {
            operation = "markCollected " + id;
            result = service->markCollected(id, "");
        } else if (roll < 83) {
            operation = "cancelParcel " + id;
            result = service->cancelParcel(id, "Reason");
        } else if (roll < 85) {
            operation = "reportMissing " + id;
            result = service->reportMissing(id, "Lost");
        } else if (roll < 93) {
            ParcelEdit edit;
            edit.setType = true;
            edit.type = static_cast<ParcelType>(rng.below(PARCEL_TYPE_COUNT));
            edit.setArrival = rng.below(2) == 0;
            edit.arrival = randomArrival(rng);
            operation = "updateParcelDetails " + id;
            result = service->updateParcelDetails(id, edit);
        } else if (roll < 97) {
            operation = "removeRecord " + id;
            result = service->removeRecord(id);
        } else {
            operation = "markReturned " + id;
            result = service->markReturned(id, "Refused");
        }
        succeeded += result.ok ? 1 : 0;
        string problem;
        if (!service->checkInvariants(problem)) {
            cout << "FUZZ FAILURE: seed " << SEED << ", step " << step << ", operation " << operation << ": " << problem << "\n";
            T1_CHECK_MSG(false, "invariant violated during the fuzz run (details printed above)");
            break;
        }
        T1_CHECK(true);   // one check per verified step, so the total shows the run really happened
    }
    cout << "STRESS fuzz: " << STEPS << " random operations (seed " << SEED << "), " << succeeded
         << " succeeded, " << rollovers << " fresh services\n";
    delete service;
}

void testStress() {
    testStressBulk();
    testFuzz();
}

}  // namespace

int runSelfTests(bool reportLeaks, bool stress) {
    g_checks = 0;
    g_failures = 0;

    beginSuite("Domain & utilities");
    testEnumTokens();
    testStatusRules();
    testStringUtil();
    testDateTime();
    testValidator();
    testParcelList();

    beginSuite("LinkedQueue");
    testLinkedQueue();
    beginSuite("LinkedStack");
    testLinkedStack();
    beginSuite("CircularQueue");
    testCircularQueue();
    beginSuite("PriorityQueue");
    testPriorityQueue();
    beginSuite("MergeSort");
    testMergeSort();
    beginSuite("ParcelRegistry");
    testParcelRegistry();
    beginSuite("RecipientDirectory");
    testRecipientDirectory();
    beginSuite("Registration");
    testRegistration();
    beginSuite("Queries & sorting");
    testQueriesAndSorting();
    beginSuite("Sort & process");
    testSortAndProcess();
    beginSuite("Update & remove");
    testUpdateAndRemove();
    beginSuite("Persistence");
    testPersistence();
    beginSuite("Exceptions");
    testExceptions();
    beginSuite("Api");
    testApi();
    if (stress) {
        beginSuite("Stress");
        testStress();
    }

    cout << g_checks << " checks, " << g_failures << " failures\n";

#if defined(_MSC_VER) && defined(_DEBUG)
    if (reportLeaks) {
        // Report only: every structure above lived in a scope that has ended, so nothing should be left on
        // the heap. Any leak is printed here (send the report to stdout so it also shows in redirected runs).
        _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDOUT);
        _CrtDumpMemoryLeaks();
    }
#else
    (void)reportLeaks;
#endif
    return g_failures == 0 ? 0 : 1;
}

}  // namespace task1
