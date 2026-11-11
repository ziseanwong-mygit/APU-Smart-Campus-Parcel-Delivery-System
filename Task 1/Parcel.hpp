// Parcel.hpp - the domain model: enums, the Parcel record, the archive entry and ParcelList. toDisplay gives screen
// text, toToken the CSV token, fromToken converts a token back.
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

// Converts a CSV token to an enum (ignores case and spaces); false (out unchanged) if unknown.
bool fromToken(const string& token, ParcelType& out);
bool fromToken(const string& token, ParcelStatus& out);
bool fromToken(const string& token, Route& out);

// One parcel record. Owned by ParcelRegistry; queues and the heap hold non-owning pointers.
struct Parcel {
    string parcelId;                       // P1001 style, upper case, immutable once registered
    string recipientId;
    string recipientName;
    string deliveryCompany;
    ParcelType type = ParcelType::Standard;
    string arrivalDateTime;
    ParcelStatus status = ParcelStatus::Received;
    Route route = Route::None;             // set when the parcel is sorted
    string lastUpdated;
    string remarks;                        // optional note (hold reason, missing note ...); = the Remarks column of Parcels.csv
};

// What the completed-records stack stores: a COPY of the final facts, never a pointer to a Parcel,
// so the history stays valid even if the parcel record is later deleted.
struct ArchiveEntry {
    string parcelId;
    ParcelStatus finalStatus = ParcelStatus::Collected;
    string timestamp;
    string note;
};

// Holder for a list of non-owning Parcel pointers (RAII: frees only the pointer array, the parcels belong to the
// registry). Not copyable.
class ParcelList {
public:
    // Allocates room for n pointers (all nullptr).
    explicit ParcelList(int n);
    ~ParcelList();
    ParcelList(const ParcelList&) = delete;
    ParcelList& operator=(const ParcelList&) = delete;

    // Moves the pointer array over, so a function can RETURN a ParcelList by value without copying or double ownership.   O(1)
    ParcelList(ParcelList&& other) noexcept;

    // Returns the pointer at index i, or nullptr when i is outside 0..count-1.   O(1)
    Parcel* at(int i) const;

    Parcel** items;   // array of count pointers, or nullptr when count == 0
    int count;
};

}  // namespace task1
