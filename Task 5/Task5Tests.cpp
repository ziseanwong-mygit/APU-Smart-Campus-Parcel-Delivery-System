// Task5Tests.cpp
// Automated, self-checking tests for the whole Task 5 module (Parcel.hpp + ParcelBST).
// Build and run with run_tests.bat. Exit code 0 = every check passed, 1 = at least one failed.
//
// How display functions are tested: they print to cout, so the tests swap cout's buffer for a
// string buffer (class Capture), run the display function, then parse the Parcel IDs out of the text.
// The tests use only plain arrays (no STL containers), in the spirit of the assignment rules.

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "ParcelBST.hpp"
using namespace std;

// ---------------------------------------------------------------------------
// Tiny test framework
// ---------------------------------------------------------------------------
static int g_checks = 0;
static int g_failed = 0;
static const char* g_section = "";

#define CHECK(cond)                                                                    \
    do {                                                                               \
        g_checks++;                                                                    \
        if (!(cond)) {                                                                 \
            g_failed++;                                                                \
            cout << "  FAIL [" << g_section << "] line " << __LINE__ << ": " #cond << endl; \
        }                                                                              \
    } while (0)

static void section(const char* name) {
    g_section = name;
    cout << "-- " << name << endl;
}

// Redirects cout into a string while alive; stop() restores cout and returns the text.
class Capture {
    ostringstream buffer;
    streambuf* saved;
    bool active;
public:
    Capture() : saved(cout.rdbuf(buffer.rdbuf())), active(true) {}
    ~Capture() { if (active) cout.rdbuf(saved); }
    string stop() {
        if (active) { cout.rdbuf(saved); active = false; }
        return buffer.str();
    }
};

static bool contains(const string& text, const string& part) {
    return text.find(part) != string::npos;
}

// ---------------------------------------------------------------------------
// Test data helpers
// ---------------------------------------------------------------------------
// Unique, valid Parcel ID for a number: P + 6 digits + 2 letters. Number order == ID order.
static string idFor(int n) {
    char buf[16];
    snprintf(buf, sizeof(buf), "P%06d%c%c", n, 'A' + (n % 26), 'A' + ((n / 26) % 26));
    return string(buf);
}

static Parcel makeParcel(const string& id, const string& type = "Standard Parcel",
                         const string& status = "Received") {
    Parcel p = {id, "R000001", "Test User", "DHL", type, NO_SERVICE, "2025-01-04T10:00:00Z", status};
    return p;
}

static bool sameParcel(const Parcel& a, const Parcel& b) {
    return a.parcelID == b.parcelID && a.recipientID == b.recipientID &&
           a.recipientName == b.recipientName && a.deliveryCompany == b.deliveryCompany &&
           a.parcelType == b.parcelType && a.serviceType == b.serviceType &&
           a.arrivalDateTime == b.arrivalDateTime && a.status == b.status;
}

static const int MAX_IDS = 6000;
static string g_ids[MAX_IDS];   // result of the last extractIds call

// Table rows printed by displayInorder/Preorder/Postorder start with the Parcel ID.
static int extractIds(const string& text) {
    int n = 0;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == string::npos) end = text.size();
        string line = text.substr(pos, end - pos);
        if (line.size() >= 9 && isValidParcelID(line.substr(0, 9)) &&
            (line.size() == 9 || line[9] == ' ') && n < MAX_IDS)
            g_ids[n++] = line.substr(0, 9);
        pos = end + 1;
    }
    return n;
}

static bool isAscending(int n) {
    for (int i = 1; i < n; i++)
        if (!(g_ids[i - 1] < g_ids[i])) return false;
    return true;
}

// Level-order output is "Level k: ID  ID ..." per line. Fills perLevel[k-1]; returns the number of levels.
static int parseLevels(const string& text, int perLevel[], int maxLevels, string flat[], int& flatCount) {
    int levels = 0;
    flatCount = 0;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == string::npos) end = text.size();
        string line = text.substr(pos, end - pos);
        pos = end + 1;
        if (line.compare(0, 6, "Level ") != 0) continue;
        size_t colon = line.find(':');
        int inLevel = 0;
        size_t i = colon + 1;
        while (i < line.size()) {
            while (i < line.size() && line[i] == ' ') i++;
            size_t start = i;
            while (i < line.size() && line[i] != ' ') i++;
            if (i > start) {
                if (flatCount < MAX_IDS) flat[flatCount++] = line.substr(start, i - start);
                inLevel++;
            }
        }
        if (levels < maxLevels) perLevel[levels] = inLevel;
        levels++;
    }
    return levels;
}

// Reads the number printed after a category name in the summary ("  Document   3"); -1 if absent.
static int summaryCount(const string& text, const string& category) {
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == string::npos) end = text.size();
        string line = text.substr(pos, end - pos);
        pos = end + 1;
        string prefix = "  " + category;
        if (line.compare(0, prefix.size(), prefix) != 0) continue;
        size_t i = prefix.size();
        if (i < line.size() && line[i] != ' ') continue;      // e.g. "Document" vs "Document Box"
        while (i < line.size() && line[i] == ' ') i++;
        if (i >= line.size()) return -1;
        return atoi(line.c_str() + i);
    }
    return -1;
}

static bool matchesSequence(int gotCount, const int want[], int wantCount) {
    if (gotCount != wantCount) return false;
    for (int i = 0; i < wantCount; i++)
        if (g_ids[i] != idFor(want[i])) return false;
    return true;
}

// Largest allowed AVL height for n nodes (1.4405 * log2(n + 2) is the textbook worst case).
static int avlHeightLimit(int n) {
    return (int)floor(1.4405 * log((double)n + 2.0) / log(2.0));
}

// Deterministic shuffle so failures are reproducible.
static unsigned int g_seed = 12345u;
static unsigned int nextRandom() {
    g_seed = g_seed * 1103515245u + 12345u;
    return (g_seed >> 16) & 0x7fff;
}
static void shuffle(int a[], int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = (int)(nextRandom() % (unsigned)(i + 1));
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

// Builds the plain-BST shape  50 / 30 70 / 20 40 60 80  used by several tests.
static void buildKnownTree(ParcelBST& tree) {
    const int order[7] = {50, 30, 70, 20, 40, 60, 80};
    string msg;
    for (int i = 0; i < 7; i++) tree.insert(makeParcel(idFor(order[i])), msg);
}

// ---------------------------------------------------------------------------
// 1. Validators (Parcel.hpp)
// ---------------------------------------------------------------------------
static void testValidators() {
    section("Validators");

    CHECK(isValidParcelID("P000123AB"));
    CHECK(isValidParcelID("P000000AA"));
    CHECK(!isValidParcelID(""));
    CHECK(!isValidParcelID("X123"));
    CHECK(!isValidParcelID("p000123AB"));        // lower-case prefix
    CHECK(!isValidParcelID("P000123ab"));        // lower-case suffix
    CHECK(!isValidParcelID("P00123AB"));         // too short
    CHECK(!isValidParcelID("P0001234AB"));       // too long
    CHECK(!isValidParcelID("P00012AAB"));        // letter in the digit part
    CHECK(!isValidParcelID("P000123A1"));        // digit in the letter part
    CHECK(!isValidParcelID("P000999"));          // missing letters

    CHECK(isValidRecipientID("R000456"));
    CHECK(!isValidRecipientID("R00045"));
    CHECK(!isValidRecipientID("R0004567"));
    CHECK(!isValidRecipientID("r000456"));
    CHECK(!isValidRecipientID("R00045A"));
    CHECK(!isValidRecipientID(""));

    CHECK(isValidName("Nur Aina"));
    CHECK(isValidName("Mary-Ann O'Neil Jr."));
    CHECK(!isValidName(""));
    CHECK(!isValidName("Nur123"));
    CHECK(!isValidName(" Leading"));
    CHECK(!isValidName("Trailing "));
    CHECK(!isValidName(string(51, 'a')));
    CHECK(isValidName(string(50, 'a')));
    CHECK(!isValidName("Bad,Name"));

    CHECK(isValidCompany("J&T Express"));
    CHECK(isValidCompany("City-Link 2"));
    CHECK(!isValidCompany(""));
    CHECK(!isValidCompany("Bad;Co"));
    CHECK(!isValidCompany(" DHL"));
    CHECK(!isValidCompany("DHL "));
    CHECK(!isValidCompany(string(31, 'a')));
    CHECK(isValidCompany(string(30, 'a')));
    CHECK(!isValidCompany("A,B"));               // comma would break the CSV file

    for (int i = 0; i < PARCEL_TYPE_COUNT; i++) CHECK(isValidParcelType(PARCEL_TYPES[i]));
    CHECK(!isValidParcelType("Box"));
    CHECK(!isValidParcelType(""));
    CHECK(!isValidParcelType("standard parcel"));   // case-sensitive

    CHECK(STATUS_COUNT == 10);
    for (int i = 0; i < STATUS_COUNT; i++) CHECK(isValidStatus(PARCEL_STATUSES[i]));
    CHECK(isValidStatus("On Hold"));
    CHECK(!isValidStatus("Lost"));
    CHECK(!isValidStatus(""));

    CHECK(isValidServiceType(NO_SERVICE));
    for (int i = 0; i < SERVICE_COUNT; i++) CHECK(isValidServiceType(SERVICE_TYPES[i]));
    CHECK(!isValidServiceType("Teleport"));
    CHECK(!isValidServiceType(""));

    // Date/time: format, ranges, calendar
    CHECK(isValidDateTime("2025-01-04T10:00:00Z"));
    CHECK(isValidDateTime("2024-02-29T09:00:00Z"));     // leap year
    CHECK(isValidDateTime("2000-02-29T00:00:00Z"));     // divisible by 400
    CHECK(!isValidDateTime("2025-02-29T09:00:00Z"));    // not a leap year
    CHECK(!isValidDateTime("2100-02-29T09:00:00Z"));    // divisible by 100 but not 400
    CHECK(!isValidDateTime("2025-04-31T09:00:00Z"));    // April has 30 days
    CHECK(isValidDateTime("2025-12-31T23:59:59Z"));
    CHECK(!isValidDateTime("2025-13-01T09:00:00Z"));    // month 13
    CHECK(!isValidDateTime("2025-00-10T09:00:00Z"));    // month 0
    CHECK(!isValidDateTime("2025-01-00T09:00:00Z"));    // day 0
    CHECK(!isValidDateTime("2025-01-04T24:00:00Z"));    // hour 24
    CHECK(!isValidDateTime("2025-01-04T10:60:00Z"));    // minute 60
    CHECK(!isValidDateTime("2025-01-04T10:00:60Z"));    // second 60
    CHECK(!isValidDateTime("2025-01-04 10:00:00Z"));    // space instead of T
    CHECK(!isValidDateTime("2025-01-04T10:00:00"));     // missing Z
    CHECK(!isValidDateTime("2025/01/04T10:00:00Z"));
    CHECK(!isValidDateTime("25-01-04T10:00:00Z"));
    CHECK(!isValidDateTime("2025-01-04T1O:00:00Z"));    // letter O
    CHECK(!isValidDateTime(""));

    // validateParcel: "" for a good record, a message for every kind of bad record
    CHECK(validateParcel(makeParcel(idFor(1))).empty());

    Parcel p = makeParcel(idFor(1));
    p.parcelID = "";        CHECK(contains(validateParcel(p), "Incomplete"));
    p = makeParcel(idFor(1)); p.recipientID = "";     CHECK(contains(validateParcel(p), "Incomplete"));
    p = makeParcel(idFor(1)); p.recipientName = "";   CHECK(contains(validateParcel(p), "Incomplete"));
    p = makeParcel(idFor(1)); p.deliveryCompany = ""; CHECK(contains(validateParcel(p), "Incomplete"));
    p = makeParcel(idFor(1)); p.parcelType = "";      CHECK(contains(validateParcel(p), "Incomplete"));
    p = makeParcel(idFor(1)); p.serviceType = "";     CHECK(contains(validateParcel(p), "Incomplete"));
    p = makeParcel(idFor(1)); p.arrivalDateTime = ""; CHECK(contains(validateParcel(p), "Incomplete"));
    p = makeParcel(idFor(1)); p.status = "";          CHECK(contains(validateParcel(p), "Incomplete"));
    p = makeParcel(idFor(1)); p.parcelID = "X1";      CHECK(contains(validateParcel(p), "Parcel ID"));
    p = makeParcel(idFor(1)); p.recipientID = "R1";   CHECK(contains(validateParcel(p), "Recipient ID"));
    p = makeParcel(idFor(1)); p.recipientName = "A1"; CHECK(contains(validateParcel(p), "Recipient Name"));
    p = makeParcel(idFor(1)); p.deliveryCompany = "A;"; CHECK(contains(validateParcel(p), "Delivery Company"));
    p = makeParcel(idFor(1)); p.parcelType = "Box";   CHECK(contains(validateParcel(p), "Type"));
    p = makeParcel(idFor(1)); p.serviceType = "Fly";  CHECK(contains(validateParcel(p), "Service"));
    p = makeParcel(idFor(1)); p.arrivalDateTime = "2025-02-29T09:00:00Z"; CHECK(contains(validateParcel(p), "Arrival"));
    p = makeParcel(idFor(1)); p.status = "Lost";      CHECK(contains(validateParcel(p), "Status"));
}

// ---------------------------------------------------------------------------
// 2. Every operation on an empty tree
// ---------------------------------------------------------------------------
static void testEmptyTree(bool avl) {
    section(avl ? "Empty tree (AVL)" : "Empty tree (plain BST)");
    ParcelBST tree(avl);
    string msg;

    CHECK(tree.isEmpty());
    CHECK(tree.size() == 0);
    CHECK(tree.height() == 0);
    CHECK(tree.isBalancedMode() == avl);
    CHECK(tree.search(idFor(1)) == 0);

    msg = ""; CHECK(!tree.remove(idFor(1), msg));              CHECK(contains(msg, "empty"));
    msg = ""; CHECK(!tree.update(idFor(1), makeParcel(idFor(1)), msg)); CHECK(contains(msg, "empty"));
    msg = ""; CHECK(!tree.updateStatus(idFor(1), "Pending", msg));      CHECK(contains(msg, "empty"));
    msg = ""; CHECK(!tree.saveToFile("t5_never_written.csv", msg));     CHECK(contains(msg, "empty"));

    {
        Capture c; tree.displayInorder();
        CHECK(contains(c.stop(), "empty"));
    }
    {
        Capture c; tree.displayPreorder();
        CHECK(contains(c.stop(), "empty"));
    }
    {
        Capture c; tree.displayPostorder();
        CHECK(contains(c.stop(), "empty"));
    }
    {
        Capture c; tree.displayLevelOrder();
        CHECK(contains(c.stop(), "empty"));
    }
    {
        Capture c; tree.displayStructure();
        CHECK(contains(c.stop(), "empty"));
    }
    {
        Capture c; tree.displayCategorySummary();
        CHECK(contains(c.stop(), "empty"));
    }
    ifstream probe("t5_never_written.csv");
    CHECK(!probe);   // saving an empty tree must not create a file
}

// ---------------------------------------------------------------------------
// 3. Insert and search
// ---------------------------------------------------------------------------
static void testInsertAndSearch(bool avl) {
    section(avl ? "Insert/search (AVL)" : "Insert/search (plain BST)");
    ParcelBST tree(avl);
    string msg;

    Parcel a = {idFor(10), "R000010", "Lim Shu Ye", "J&T Express", "Fragile Parcel",
                "Campus Delivery", "2024-02-29T23:59:59Z", "On Hold"};
    CHECK(tree.insert(a, msg));
    CHECK(contains(msg, "inserted"));
    CHECK(tree.size() == 1);
    CHECK(!tree.isEmpty());
    CHECK(tree.height() == 1);

    const Parcel* found = tree.search(idFor(10));
    CHECK(found != 0);
    if (found) CHECK(sameParcel(*found, a));         // every field stored exactly
    CHECK(tree.search(idFor(11)) == 0);              // valid-format ID that is not stored
    CHECK(tree.search("garbage") == 0);              // search never crashes on bad input
    CHECK(tree.search("") == 0);

    // Duplicate key
    Parcel dup = makeParcel(idFor(10), "Document", "Pending");
    msg = ""; CHECK(!tree.insert(dup, msg));
    CHECK(contains(msg, "Duplicate"));
    CHECK(tree.size() == 1);
    found = tree.search(idFor(10));
    if (found) CHECK(sameParcel(*found, a));         // original record untouched

    // Every invalid field is rejected, nothing is stored
    Parcel bad;
    bad = makeParcel(idFor(11)); bad.parcelID = "X123";
    msg = ""; CHECK(!tree.insert(bad, msg)); CHECK(contains(msg, "Parcel ID"));
    bad = makeParcel(idFor(11)); bad.recipientID = "R12";
    msg = ""; CHECK(!tree.insert(bad, msg)); CHECK(contains(msg, "Recipient ID"));
    bad = makeParcel(idFor(11)); bad.recipientName = "Nur123";
    msg = ""; CHECK(!tree.insert(bad, msg)); CHECK(contains(msg, "Recipient Name"));
    bad = makeParcel(idFor(11)); bad.deliveryCompany = "";
    msg = ""; CHECK(!tree.insert(bad, msg)); CHECK(contains(msg, "Incomplete"));
    bad = makeParcel(idFor(11), "Box");
    msg = ""; CHECK(!tree.insert(bad, msg)); CHECK(contains(msg, "Type"));
    bad = makeParcel(idFor(11)); bad.serviceType = "Fly";
    msg = ""; CHECK(!tree.insert(bad, msg)); CHECK(contains(msg, "Service"));
    bad = makeParcel(idFor(11)); bad.arrivalDateTime = "2025-02-29T09:00:00Z";
    msg = ""; CHECK(!tree.insert(bad, msg)); CHECK(contains(msg, "Arrival"));
    bad = makeParcel(idFor(11), "Standard Parcel", "Lost");
    msg = ""; CHECK(!tree.insert(bad, msg)); CHECK(contains(msg, "Status"));
    CHECK(tree.size() == 1);
    CHECK(tree.search(idFor(11)) == 0);

    // Several valid inserts, all findable
    for (int n = 20; n <= 60; n += 10) CHECK(tree.insert(makeParcel(idFor(n)), msg));
    CHECK(tree.size() == 6);
    for (int n = 20; n <= 60; n += 10) CHECK(tree.search(idFor(n)) != 0);
}

// ---------------------------------------------------------------------------
// 4. Update (in place, re-keying, and every failure leaves the tree unchanged)
// ---------------------------------------------------------------------------
static void testUpdate(bool avl) {
    section(avl ? "Update (AVL)" : "Update (plain BST)");
    ParcelBST tree(avl);
    string msg;
    for (int n = 10; n <= 70; n += 10) tree.insert(makeParcel(idFor(n)), msg);
    CHECK(tree.size() == 7);

    // Same key: overwritten in place
    Parcel changed = makeParcel(idFor(30), "Large Parcel", "Processing");
    changed.recipientName = "New Name";
    changed.serviceType = "Campus Delivery";
    msg = ""; CHECK(tree.update(idFor(30), changed, msg)); CHECK(contains(msg, "updated"));
    const Parcel* f = tree.search(idFor(30));
    CHECK(f != 0);
    if (f) CHECK(sameParcel(*f, changed));
    CHECK(tree.size() == 7);

    // Changed key: old key disappears, new key appears, order stays valid
    Parcel rekeyed = makeParcel(idFor(35), "Document", "Pending");
    msg = ""; CHECK(tree.update(idFor(30), rekeyed, msg)); CHECK(contains(msg, "re-keyed"));
    CHECK(tree.search(idFor(30)) == 0);
    f = tree.search(idFor(35));
    CHECK(f != 0);
    if (f) CHECK(sameParcel(*f, rekeyed));
    CHECK(tree.size() == 7);
    {
        Capture c; tree.displayInorder();
        int n = extractIds(c.stop());
        CHECK(n == 7);
        CHECK(isAscending(n));
    }

    // Re-key onto an existing ID: refused, both records untouched
    Parcel clash = makeParcel(idFor(40), "Large Parcel", "Cancelled");
    msg = ""; CHECK(!tree.update(idFor(35), clash, msg)); CHECK(contains(msg, "already exists"));
    CHECK(tree.search(idFor(35)) != 0);
    f = tree.search(idFor(40));
    if (f) CHECK(f->status == "Received" && f->parcelType == "Standard Parcel");
    CHECK(tree.size() == 7);

    // Invalid replacement data: refused, record untouched
    Parcel invalid = makeParcel(idFor(35), "Box");
    msg = ""; CHECK(!tree.update(idFor(35), invalid, msg)); CHECK(contains(msg, "Type"));
    f = tree.search(idFor(35));
    if (f) CHECK(sameParcel(*f, rekeyed));
    Parcel badKey = makeParcel("X1");
    msg = ""; CHECK(!tree.update(idFor(35), badKey, msg)); CHECK(contains(msg, "Parcel ID"));
    CHECK(tree.search(idFor(35)) != 0);
    CHECK(tree.size() == 7);

    // Target does not exist / target ID is malformed
    msg = ""; CHECK(!tree.update(idFor(99), makeParcel(idFor(99)), msg)); CHECK(contains(msg, "does not exist"));
    msg = ""; CHECK(!tree.update("bad", makeParcel(idFor(99)), msg)); CHECK(contains(msg, "Invalid Parcel ID"));
    CHECK(tree.size() == 7);

    // Re-keying the node that is the root keeps the tree valid
    Parcel rootRekey = makeParcel(idFor(75), "Fragile Parcel", "Missing");
    // find a current root: level-order first ID
    string rootId;
    {
        Capture c; tree.displayLevelOrder();
        string text = c.stop();
        int per[64]; string flat[MAX_IDS]; int flatCount = 0;
        parseLevels(text, per, 64, flat, flatCount);
        CHECK(flatCount == 7);
        rootId = flat[0];
    }
    msg = ""; CHECK(tree.update(rootId, rootRekey, msg));
    CHECK(tree.search(rootId) == 0);
    CHECK(tree.search(idFor(75)) != 0);
    {
        Capture c; tree.displayInorder();
        int n = extractIds(c.stop());
        CHECK(n == 7);
        CHECK(isAscending(n));
    }
}

// ---------------------------------------------------------------------------
// 5. Status update
// ---------------------------------------------------------------------------
static void testUpdateStatus(bool avl) {
    section(avl ? "updateStatus (AVL)" : "updateStatus (plain BST)");
    ParcelBST tree(avl);
    string msg;
    Parcel original = {idFor(5), "R000005", "Sean Tan", "FedEx", "Document", "Re-delivery",
                       "2025-03-01T08:30:00Z", "Received"};
    tree.insert(original, msg);
    tree.insert(makeParcel(idFor(3)), msg);

    // Every legal status can be set, and nothing else about the record changes
    string previous = "Received";
    for (int i = 0; i < STATUS_COUNT; i++) {
        msg = "";
        CHECK(tree.updateStatus(idFor(5), PARCEL_STATUSES[i], msg));
        CHECK(contains(msg, string("from ") + previous));
        CHECK(contains(msg, string("to ") + PARCEL_STATUSES[i]));
        const Parcel* f = tree.search(idFor(5));
        CHECK(f != 0);
        if (f) {
            CHECK(f->status == PARCEL_STATUSES[i]);
            Parcel expected = original;
            expected.status = PARCEL_STATUSES[i];
            CHECK(sameParcel(*f, expected));
        }
        previous = PARCEL_STATUSES[i];
    }

    // The neighbouring record is untouched
    const Parcel* other = tree.search(idFor(3));
    if (other) CHECK(other->status == "Received");

    // Failures
    msg = ""; CHECK(!tree.updateStatus(idFor(5), "Lost", msg));   CHECK(contains(msg, "Invalid Parcel Status"));
    msg = ""; CHECK(!tree.updateStatus(idFor(5), "", msg));       CHECK(contains(msg, "Invalid Parcel Status"));
    msg = ""; CHECK(!tree.updateStatus(idFor(99), "Pending", msg)); CHECK(contains(msg, "does not exist"));
    msg = ""; CHECK(!tree.updateStatus("bad", "Pending", msg));   CHECK(contains(msg, "Invalid Parcel ID"));
    const Parcel* f = tree.search(idFor(5));
    if (f) CHECK(f->status == "On Hold");                          // failed calls changed nothing
    CHECK(tree.size() == 2);
}

// ---------------------------------------------------------------------------
// 6. Delete: leaf, one child, two children, root, missing, malformed
// ---------------------------------------------------------------------------
static void testRemove() {
    section("Remove (plain BST, known shape)");
    ParcelBST tree(false);
    buildKnownTree(tree);          //          50
                                   //      30      70
                                   //    20  40  60  80
    string msg;
    CHECK(tree.size() == 7);
    CHECK(tree.height() == 3);

    // leaf
    msg = ""; CHECK(tree.remove(idFor(20), msg)); CHECK(contains(msg, "deleted"));
    CHECK(tree.search(idFor(20)) == 0);
    CHECK(tree.size() == 6);

    // node with one child (30 now has only 40)
    msg = ""; CHECK(tree.remove(idFor(30), msg));
    CHECK(tree.search(idFor(30)) == 0);
    CHECK(tree.search(idFor(40)) != 0);
    CHECK(tree.size() == 5);
    {
        Capture c; tree.displayLevelOrder();
        int per[16]; string flat[MAX_IDS]; int flatCount = 0;
        int levels = parseLevels(c.stop(), per, 16, flat, flatCount);
        const int wantFlat[5] = {50, 40, 70, 60, 80};
        CHECK(levels == 3);
        CHECK(per[0] == 1 && per[1] == 2 && per[2] == 2);
        for (int i = 0; i < 5; i++) CHECK(flat[i] == idFor(wantFlat[i]));
    }

    // node with two children (70 has 60 and 80)
    msg = ""; CHECK(tree.remove(idFor(70), msg));
    CHECK(tree.search(idFor(70)) == 0);
    CHECK(tree.search(idFor(60)) != 0);
    CHECK(tree.search(idFor(80)) != 0);
    CHECK(tree.size() == 4);
    {
        Capture c; tree.displayInorder();
        int n = extractIds(c.stop());
        const int want[4] = {40, 50, 60, 80};
        CHECK(matchesSequence(n, want, 4));
    }

    // root with two children
    msg = ""; CHECK(tree.remove(idFor(50), msg));
    CHECK(tree.search(idFor(50)) == 0);
    CHECK(tree.size() == 3);
    {
        Capture c; tree.displayInorder();
        int n = extractIds(c.stop());
        const int want[3] = {40, 60, 80};
        CHECK(matchesSequence(n, want, 3));
    }

    // missing / malformed ID: nothing changes
    msg = ""; CHECK(!tree.remove(idFor(999), msg)); CHECK(contains(msg, "does not exist"));
    msg = ""; CHECK(!tree.remove("P000999", msg));  CHECK(contains(msg, "Invalid Parcel ID"));
    msg = ""; CHECK(!tree.remove("", msg));         CHECK(contains(msg, "Invalid Parcel ID"));
    CHECK(tree.size() == 3);

    // remove the rest, then deleting from the empty tree is reported
    msg = ""; CHECK(tree.remove(idFor(40), msg));
    msg = ""; CHECK(tree.remove(idFor(60), msg));
    msg = ""; CHECK(tree.remove(idFor(80), msg));
    CHECK(tree.isEmpty());
    CHECK(tree.size() == 0);
    CHECK(tree.height() == 0);
    msg = ""; CHECK(!tree.remove(idFor(80), msg)); CHECK(contains(msg, "empty"));

    // the tree is reusable after becoming empty
    msg = ""; CHECK(tree.insert(makeParcel(idFor(1)), msg));
    CHECK(tree.size() == 1);
}

// ---------------------------------------------------------------------------
// 7. Traversals, structure view, category summary and filter
// ---------------------------------------------------------------------------
static void testTraversals() {
    section("Traversals (plain BST, known shape)");
    ParcelBST tree(false);
    buildKnownTree(tree);

    const int inorder[7]   = {20, 30, 40, 50, 60, 70, 80};
    const int preorder[7]  = {50, 30, 20, 40, 70, 60, 80};
    const int postorder[7] = {20, 40, 30, 60, 80, 70, 50};

    {
        Capture c; tree.displayInorder();
        string text = c.stop();
        CHECK(matchesSequence(extractIds(text), inorder, 7));
        CHECK(contains(text, "7 record(s) shown."));
    }
    {
        Capture c; tree.displayPreorder();
        string text = c.stop();
        CHECK(matchesSequence(extractIds(text), preorder, 7));
        CHECK(contains(text, "7 record(s) shown."));
    }
    {
        Capture c; tree.displayPostorder();
        string text = c.stop();
        CHECK(matchesSequence(extractIds(text), postorder, 7));
        CHECK(contains(text, "7 record(s) shown."));
    }
    {
        Capture c; tree.displayLevelOrder();
        int per[16]; string flat[MAX_IDS]; int flatCount = 0;
        int levels = parseLevels(c.stop(), per, 16, flat, flatCount);
        const int want[7] = {50, 30, 70, 20, 40, 60, 80};
        CHECK(levels == 3);
        CHECK(per[0] == 1 && per[1] == 2 && per[2] == 4);
        CHECK(flatCount == 7);
        for (int i = 0; i < 7; i++) CHECK(flat[i] == idFor(want[i]));
    }
    {
        Capture c; tree.displayStructure();
        string text = c.stop();
        CHECK(contains(text, "Plain BST"));
        CHECK(contains(text, "Records: 7"));
        CHECK(contains(text, "Height: 3"));
        for (int i = 0; i < 7; i++) CHECK(contains(text, idFor(inorder[i])));
    }
    {
        ParcelBST avlTree(true);
        buildKnownTree(avlTree);
        Capture c; avlTree.displayStructure();
        CHECK(contains(c.stop(), "AVL"));
    }

    section("Category summary and filter");
    ParcelBST cats(true);
    string msg;
    cats.insert(makeParcel(idFor(1), "Standard Parcel"), msg);
    cats.insert(makeParcel(idFor(2), "Standard Parcel"), msg);
    cats.insert(makeParcel(idFor(3), "Document"), msg);
    cats.insert(makeParcel(idFor(4), "Fragile Parcel"), msg);
    cats.insert(makeParcel(idFor(5), "Document"), msg);
    cats.insert(makeParcel(idFor(6), "Document"), msg);
    {
        Capture c; cats.displayCategorySummary();
        string text = c.stop();
        CHECK(summaryCount(text, "Standard Parcel") == 2);
        CHECK(summaryCount(text, "Large Parcel") == 0);
        CHECK(summaryCount(text, "Fragile Parcel") == 1);
        CHECK(summaryCount(text, "Document") == 3);
        CHECK(summaryCount(text, "Special-Handling Parcel") == 0);
    }
    {
        Capture c; cats.displayInorder("Document");
        string text = c.stop();
        int n = extractIds(text);
        const int want[3] = {3, 5, 6};
        CHECK(matchesSequence(n, want, 3));
        CHECK(contains(text, "3 record(s) shown."));
    }
    {
        Capture c; cats.displayInorder("Large Parcel");
        string text = c.stop();
        CHECK(extractIds(text) == 0);
        CHECK(contains(text, "No parcels found in category: Large Parcel"));
    }
    {
        Capture c; cats.displayParcel(makeParcel(idFor(1), "Document", "On Hold"));
        string text = c.stop();
        CHECK(contains(text, idFor(1)));
        CHECK(contains(text, "Document"));
        CHECK(contains(text, "On Hold"));
    }
}

// ---------------------------------------------------------------------------
// 8. AVL rotations and plain-BST degeneration
// ---------------------------------------------------------------------------
static void checkThreeNodeShape(const int order[3], const char* label) {
    ParcelBST tree(true);
    string msg;
    for (int i = 0; i < 3; i++) tree.insert(makeParcel(idFor(order[i])), msg);
    Capture c; tree.displayLevelOrder();
    int per[8]; string flat[MAX_IDS]; int flatCount = 0;
    int levels = parseLevels(c.stop(), per, 8, flat, flatCount);
    g_section = label;
    CHECK(tree.height() == 2);
    CHECK(levels == 2);
    CHECK(per[0] == 1 && per[1] == 2);
    CHECK(flat[0] == idFor(2) && flat[1] == idFor(1) && flat[2] == idFor(3));
}

static void testBalancing() {
    section("AVL rotations");
    const int ll[3] = {3, 2, 1};   // left-left   -> single right rotation
    const int rr[3] = {1, 2, 3};   // right-right -> single left rotation
    const int lr[3] = {3, 1, 2};   // left-right  -> double rotation
    const int rl[3] = {1, 3, 2};   // right-left  -> double rotation
    checkThreeNodeShape(ll, "AVL left-left");
    checkThreeNodeShape(rr, "AVL right-right");
    checkThreeNodeShape(lr, "AVL left-right");
    checkThreeNodeShape(rl, "AVL right-left");

    section("Sequential inserts: AVL vs plain BST");
    const int N = 1000;
    ParcelBST avl(true), plain(false);
    string msg;
    for (int i = 1; i <= N; i++) {
        CHECK(avl.insert(makeParcel(idFor(i)), msg));
        CHECK(plain.insert(makeParcel(idFor(i)), msg));
    }
    CHECK(avl.size() == N);
    CHECK(plain.size() == N);
    CHECK(avl.height() <= avlHeightLimit(N));
    CHECK(avl.height() >= 10);                 // log2(1000) ~ 10, so it cannot be shorter
    CHECK(plain.height() == N);                // sequential keys make a chain
    {
        Capture c; avl.displayInorder();
        int n = extractIds(c.stop());
        CHECK(n == N);
        CHECK(isAscending(n));
    }
    // Deleting a long run from the AVL tree keeps it balanced
    for (int i = 1; i <= 900; i++) CHECK(avl.remove(idFor(i), msg));
    CHECK(avl.size() == 100);
    CHECK(avl.height() <= avlHeightLimit(100));
    for (int i = 901; i <= N; i++) CHECK(avl.search(idFor(i)) != 0);
}

// ---------------------------------------------------------------------------
// 9. Randomised stress test with full invariant checks
// ---------------------------------------------------------------------------
static void stressMode(bool avl) {
    section(avl ? "Stress: random insert/delete (AVL)" : "Stress: random insert/delete (plain BST)");
    const int N = 1500;
    static int ids[N];
    for (int i = 0; i < N; i++) ids[i] = i + 1;
    shuffle(ids, N);

    ParcelBST tree(avl);
    string msg;
    for (int i = 0; i < N; i++) {
        bool ok = tree.insert(makeParcel(idFor(ids[i])), msg);
        if (!ok) { CHECK(ok); break; }
    }
    CHECK(tree.size() == N);
    if (avl) CHECK(tree.height() <= avlHeightLimit(N));
    {
        Capture c; tree.displayInorder();
        int n = extractIds(c.stop());
        CHECK(n == N);
        CHECK(isAscending(n));
    }
    // Pre- and post-order agree with the root reported by level-order
    string rootId;
    {
        Capture c; tree.displayLevelOrder();
        int per[64]; string flat[MAX_IDS]; int flatCount = 0;
        int levels = parseLevels(c.stop(), per, 64, flat, flatCount);
        CHECK(flatCount == N);
        CHECK(levels == tree.height());
        rootId = flat[0];
        bool widthOk = true;                    // level k can hold at most 2^(k-1) nodes
        for (int k = 0; k < levels && k < 20; k++)
            if (per[k] > (1 << k)) widthOk = false;
        CHECK(widthOk);
    }
    {
        Capture c; tree.displayPreorder();
        int n = extractIds(c.stop());
        CHECK(n == N);
        CHECK(g_ids[0] == rootId);
    }
    {
        Capture c; tree.displayPostorder();
        int n = extractIds(c.stop());
        CHECK(n == N);
        CHECK(g_ids[n - 1] == rootId);
    }
    for (int i = 0; i < N; i++)
        if (tree.search(idFor(i + 1)) == 0) { CHECK(false); break; }

    // delete the first half in a different random order
    static int order[N];
    for (int i = 0; i < N; i++) order[i] = i + 1;
    shuffle(order, N);
    int deleted = 0;
    for (int i = 0; i < N / 2; i++) {
        bool ok = tree.remove(idFor(order[i]), msg);
        if (!ok) { CHECK(ok); break; }
        deleted++;
    }
    CHECK(tree.size() == N - deleted);
    if (avl) CHECK(tree.height() <= avlHeightLimit(tree.size()));
    bool membershipOk = true;
    for (int i = 0; i < N; i++) {
        bool gone = false;
        for (int j = 0; j < deleted; j++) if (order[j] == i + 1) { gone = true; break; }
        bool present = tree.search(idFor(i + 1)) != 0;
        if (present == gone) { membershipOk = false; break; }
    }
    CHECK(membershipOk);
    {
        Capture c; tree.displayInorder();
        int n = extractIds(c.stop());
        CHECK(n == tree.size());
        CHECK(isAscending(n));
    }

    // delete everything that is left; the size must drop by exactly one each time
    bool countsOk = true;
    int expected = tree.size();
    for (int i = deleted; i < N; i++) {
        if (!tree.remove(idFor(order[i]), msg)) { countsOk = false; break; }
        expected--;
        if (tree.size() != expected) { countsOk = false; break; }
    }
    CHECK(countsOk);
    CHECK(tree.isEmpty());
    CHECK(tree.height() == 0);
}

// ---------------------------------------------------------------------------
// 10. File save / load
// ---------------------------------------------------------------------------
static void writeFile(const char* path, const string& content) {
    ofstream out(path, ios::binary);
    out << content;
}

static void testFiles() {
    section("Save / load round trip");
    const char* path = "t5_tmp_roundtrip.csv";
    ParcelBST original(true);
    string msg;
    const int order[9] = {50, 20, 70, 10, 30, 60, 80, 25, 35};
    for (int i = 0; i < 9; i++) {
        Parcel p = makeParcel(idFor(order[i]), PARCEL_TYPES[i % PARCEL_TYPE_COUNT],
                              PARCEL_STATUSES[i % STATUS_COUNT]);
        p.serviceType = (i % 2 == 0) ? string(NO_SERVICE) : string(SERVICE_TYPES[i % SERVICE_COUNT]);
        p.recipientName = "O'Neil-Smith Jr.";
        p.deliveryCompany = "J&T Express";
        original.insert(p, msg);
    }
    msg = ""; CHECK(original.saveToFile(path, msg)); CHECK(contains(msg, "9 record(s) saved"));

    ParcelBST same(true), plain(false);
    {
        Capture c;
        msg = "";
        bool ok = same.loadFromFile(path, msg);
        c.stop();
        CHECK(ok);
        CHECK(contains(msg, "9 record(s) loaded"));
        CHECK(contains(msg, "0 skipped"));
    }
    CHECK(same.size() == 9);
    {
        Capture c; plain.loadFromFile(path, msg); c.stop();
    }
    CHECK(plain.size() == 9);

    // every field survives in both modes
    bool fieldsOk = true;
    for (int i = 0; i < 9; i++) {
        const Parcel* a = original.search(idFor(order[i]));
        const Parcel* b = same.search(idFor(order[i]));
        const Parcel* d = plain.search(idFor(order[i]));
        if (!a || !b || !d || !sameParcel(*a, *b) || !sameParcel(*a, *d)) { fieldsOk = false; break; }
    }
    CHECK(fieldsOk);
    // sorted contents are identical; the reloaded AVL tree is still balanced
    string inOriginal, inSame, inPlain;
    { Capture c; original.displayInorder(); inOriginal = c.stop(); }
    { Capture c; same.displayInorder();     inSame = c.stop(); }
    { Capture c; plain.displayInorder();    inPlain = c.stop(); }
    CHECK(inOriginal == inSame);
    CHECK(inOriginal == inPlain);
    CHECK(same.height() <= avlHeightLimit(same.size()));

    // A plain BST saved in pre-order reloads with exactly the same shape.
    // (An AVL tree may rotate while reloading, e.g. 50,20,10 forces a rotation.)
    {
        const char* plainPath = "t5_tmp_plainshape.csv";
        ParcelBST source(false), copy(false);
        for (int i = 0; i < 9; i++) source.insert(makeParcel(idFor(order[i])), msg);
        CHECK(source.saveToFile(plainPath, msg));
        { Capture c; copy.loadFromFile(plainPath, msg); c.stop(); }
        string preSource, preCopy;
        { Capture c; source.displayPreorder(); preSource = c.stop(); }
        { Capture c; copy.displayPreorder();   preCopy = c.stop(); }
        CHECK(preSource == preCopy);
        CHECK(copy.height() == source.height());
        remove(plainPath);
    }

    // loading the same file again: every record is a duplicate
    {
        Capture c;
        msg = "";
        bool ok = same.loadFromFile(path, msg);
        string text = c.stop();
        CHECK(!ok);
        CHECK(contains(msg, "0 record(s) loaded"));
        CHECK(contains(msg, "9 skipped"));
        CHECK(contains(text, "Duplicate"));
    }
    CHECK(same.size() == 9);

    section("Load: bad input handling");
    msg = "";
    {
        Capture c;
        CHECK(!same.loadFromFile("t5_does_not_exist.csv", msg));
        c.stop();
    }
    CHECK(contains(msg, "Cannot open"));

    const char* emptyPath = "t5_tmp_empty.csv";
    writeFile(emptyPath, "");
    {
        ParcelBST t(true);
        Capture c;
        msg = "";
        bool ok = t.loadFromFile(emptyPath, msg);
        c.stop();
        CHECK(!ok);
        CHECK(contains(msg, "no records"));
        CHECK(t.isEmpty());
    }

    // mixed file: valid, garbage, duplicate, blank line, too many fields, bad ID, valid with CRLF
    const char* mixedPath = "t5_tmp_mixed.csv";
    string v1 = idFor(1) + ",R000001,Test User,DHL,Standard Parcel,None,2025-01-04T10:00:00Z,Received";
    string v2 = idFor(2) + ",R000002,Test User,DHL,Document,None,2025-01-04T10:00:00Z,Pending";
    string tooMany = idFor(3) + ",R000003,Test User,DHL,Document,None,2025-01-04T10:00:00Z,Pending,extra";
    string badId = "X123,R000003,Test User,DHL,Document,None,2025-01-04T10:00:00Z,Pending";
    writeFile(mixedPath, v1 + "\n" + "garbage\n" + v1 + "\n" + "\n" + tooMany + "\n" + badId + "\n" + v2 + "\r\n");
    {
        ParcelBST t(true);
        Capture c;
        msg = "";
        bool ok = t.loadFromFile(mixedPath, msg);
        string text = c.stop();
        CHECK(ok);                                           // at least one record loaded
        CHECK(contains(msg, "2 record(s) loaded"));
        CHECK(contains(msg, "4 skipped"));
        CHECK(contains(text, "Line 2 skipped"));             // garbage
        CHECK(contains(text, "Line 3 skipped"));             // duplicate
        CHECK(contains(text, "Line 5 skipped"));             // too many fields
        CHECK(contains(text, "Line 6 skipped"));             // invalid ID
        CHECK(!contains(text, "Line 4 skipped"));            // blank line is ignored silently
        CHECK(t.size() == 2);
        CHECK(t.search(idFor(1)) != 0);
        CHECK(t.search(idFor(2)) != 0);
    }

    // field-count boundaries: 7 and 10 fields are rejected, exactly 8 is accepted
    {
        const char* countPath = "t5_tmp_fieldcount.csv";
        string seven = idFor(4) + ",R000004,Test User,DHL,Document,None,2025-01-04T10:00:00Z";
        string ten = idFor(5) + ",R000005,Test User,DHL,Document,None,2025-01-04T10:00:00Z,Pending,x,y";
        string eight = idFor(6) + ",R000006,Test User,DHL,Document,None,2025-01-04T10:00:00Z,Pending";
        writeFile(countPath, seven + "\n" + ten + "\n" + eight + "\n");
        ParcelBST t(true);
        Capture c;
        msg = "";
        bool ok = t.loadFromFile(countPath, msg);
        string text = c.stop();
        CHECK(ok);
        CHECK(contains(msg, "1 record(s) loaded"));
        CHECK(contains(msg, "2 skipped"));
        CHECK(contains(text, "Line 1 skipped"));
        CHECK(contains(text, "Line 2 skipped"));
        CHECK(t.size() == 1 && t.search(idFor(6)) != 0);
        remove(countPath);
    }

    // a file containing only bad lines loads nothing
    const char* badOnlyPath = "t5_tmp_badonly.csv";
    writeFile(badOnlyPath, "garbage\n" + badId + "\n");
    {
        ParcelBST t(true);
        Capture c;
        msg = "";
        bool ok = t.loadFromFile(badOnlyPath, msg);
        c.stop();
        CHECK(!ok);
        CHECK(contains(msg, "0 record(s) loaded"));
        CHECK(t.isEmpty());
    }

    // saving to a path that cannot be opened fails cleanly
    msg = "";
    CHECK(!original.saveToFile("t5_no_such_folder/x/y.csv", msg));
    CHECK(contains(msg, "Cannot open"));

    remove(path);
    remove(emptyPath);
    remove(mixedPath);
    remove(badOnlyPath);
}

// ---------------------------------------------------------------------------
// 11. Both modes hold identical data for identical operations
// ---------------------------------------------------------------------------
static void testModesAgree() {
    section("AVL and plain BST agree on contents");
    const int N = 400;
    static int ids[N];
    for (int i = 0; i < N; i++) ids[i] = i + 1;
    shuffle(ids, N);
    ParcelBST avl(true), plain(false);
    string msg;
    for (int i = 0; i < N; i++) {
        avl.insert(makeParcel(idFor(ids[i])), msg);
        plain.insert(makeParcel(idFor(ids[i])), msg);
    }
    for (int i = 0; i < N; i += 3) {
        bool a = avl.remove(idFor(ids[i]), msg);
        bool b = plain.remove(idFor(ids[i]), msg);
        CHECK(a && b);
    }
    for (int i = 1; i < N; i += 7) {
        Parcel p = makeParcel(idFor(N + i), "Document", "Pending");
        bool a = avl.insert(p, msg);
        bool b = plain.insert(p, msg);
        CHECK(a == b);
    }
    string inA, inB;
    { Capture c; avl.displayInorder();   inA = c.stop(); }
    { Capture c; plain.displayInorder(); inB = c.stop(); }
    CHECK(inA == inB);                      // same sorted listing regardless of shape
    CHECK(avl.size() == plain.size());
    CHECK(avl.height() <= plain.height());
}

// ---------------------------------------------------------------------------
int main() {
    cout << "=== Task 5 automated tests ===" << endl;

    testValidators();
    testEmptyTree(true);
    testEmptyTree(false);
    testInsertAndSearch(true);
    testInsertAndSearch(false);
    testUpdate(true);
    testUpdate(false);
    testUpdateStatus(true);
    testUpdateStatus(false);
    testRemove();
    testTraversals();
    testBalancing();
    stressMode(true);
    stressMode(false);
    testFiles();
    testModesAgree();

    cout << endl << g_checks << " checks, " << g_failed << " failed." << endl;
    if (g_failed == 0) cout << "ALL TESTS PASSED" << endl;
    else cout << "SOME TESTS FAILED" << endl;
    return g_failed == 0 ? 0 : 1;
}
