// Parcel.hpp
// Purpose: the Task 1 domain model - enums, the Parcel record, the archive entry and ParcelList.
// Enum <-> text conversions live here too: toDisplay (for screens), toToken (for the CSV file),
// fromToken (CSV token -> enum, case-insensitive).
#pragma once

#include <string>
using namespace std;

namespace task1 {

enum class ParcelType { 
    Standard, Large, Fragile, Document, SpecialHandling 
};

// OnHold is our addition to the brief's status list (needed for "place on hold for investigation").
enum class ParcelStatus {
    Received, Pending, Processing, ReadyForCollection, OutForDelivery, Collected, Returned, Missing, Cancelled, OnHold
};

// The "next required action" chosen when a parcel is sorted.
enum class Route { 
    None, Collection, Delivery, SpecialHandling, ReturnToSender, Hold 
};

// Number of values in each enum (used for tables indexed by enum value).
constexpr int PARCEL_TYPE_COUNT = 5;
constexpr int PARCEL_STATUS_COUNT = 10;
constexpr int ROUTE_COUNT = 6;

// Screen text, e.g. "Ready for Collection", "Special-Handling Parcel".
string toDisplay(ParcelType t);
string toDisplay(ParcelStatus s);
string toDisplay(Route r);

// CSV token, e.g. "READY_FOR_COLLECTION".
string toToken(ParcelType t);
string toToken(ParcelStatus s);
string toToken(Route r);

// Converts a CSV token to an enum (ignores case and surrounding spaces).
// Returns: true and sets out on success; false (out unchanged) for an unknown token.
bool fromToken(const string& token, ParcelType& out);
bool fromToken(const string& token, ParcelStatus& out);
bool fromToken(const string& token, Route& out);

// Converts screen text such as "Ready for Collection" back to an enum (ignores case and surrounding
// spaces). Used by the workbook importer, whose cells hold the display names.
// Returns: true and sets out on success; false (out unchanged) for unknown text.
bool fromDisplay(const string& text, ParcelType& out);
bool fromDisplay(const string& text, ParcelStatus& out);

// The workbook's category ID for a type (CAT001 Standard ... CAT005 Special-Handling), and the reverse.
// Only the importer uses these, to cross-check a row's type against its CategoryID.
const char* categoryIdFor(ParcelType t);
bool typeFromCategoryId(const string& categoryId, ParcelType& out);

// One parcel record. Owned by ParcelRegistry (Phase 4); queues and heap hold non-owning pointers.
struct Parcel {
    string parcelId;                       // P1001 or P000000AA style, upper case, immutable once registered
    string recipientId;                    // REC001 or R000000 style, upper case
    string recipientName;
    string deliveryCompany;
    ParcelType type = ParcelType::Standard;
    string arrivalDateTime;                // UTC ISO-8601, e.g. 2025-01-04T10:00:00Z
    ParcelStatus status = ParcelStatus::Received;
    Route route = Route::None;             // set when the parcel is sorted
    string lastUpdated;                    // UTC ISO-8601, set on every change
    string remarks;                        // optional note (hold reason, missing note ...); = the workbook's HandlingNotes
};

// What the completed-records stack stores: a COPY of the final facts, never a pointer to a Parcel,
// so the history stays valid even if the parcel record is later deleted.
struct ArchiveEntry {
    string parcelId;
    ParcelStatus finalStatus = ParcelStatus::Collected;
    string timestamp;
    string note;
};

// Holder for a list of non-owning Parcel pointers (e.g. a snapshot of the registry for sorting).
// RAII: the constructor allocates the pointer array, the destructor frees ONLY the array -
// the parcels themselves belong to the registry. Not copyable.
class ParcelList {
public:
    // Allocates room for n pointers (all nullptr). n <= 0 gives an empty list with items == nullptr.
    explicit ParcelList(int n);
    ~ParcelList();
    ParcelList(const ParcelList&) = delete;
    ParcelList& operator=(const ParcelList&) = delete;

    // Hands the pointer array over to the new list and leaves the old one empty. This is what lets a
    // function RETURN a ParcelList by value (registry snapshots, search results) without copying
    // the array and without two lists ever owning (and freeing) the same memory.   O(1)
    ParcelList(ParcelList&& other) noexcept;

    // Returns the pointer at index i, or nullptr when i is outside 0..count-1.   O(1)
    Parcel* at(int i) const;

    Parcel** items;   // array of count pointers, or nullptr when count == 0
    int count;
};

}  // namespace task1
