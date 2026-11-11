// ParcelService.hpp
// ALL business logic of Task 1 (no console I/O). It owns every data structure:
//   m_registry (hash table, the only owner of Parcel objects), m_intakeQueue (linked queue, arrival order),
//   m_processingQueue (binary heap of pending parcels), m_archive (linked stack of final records, newest on top),
//   m_recentRegistrations (circular queue). Queues and the heap hold non-owning pointers; the stack holds copies.
#pragma once

#include <string>

#include "CircularQueue.hpp"
#include "LinkedQueue.hpp"
#include "LinkedStack.hpp"
#include "Parcel.hpp"
#include "ParcelRegistry.hpp"
#include "ParcelStorage.hpp"
#include "PriorityQueue.hpp"
#include "Result.hpp"
using namespace std;

namespace task1 {

// What staff type when registering a parcel (raw text; the service validates and cleans it).
struct NewParcelInput {
    string parcelId;          // blank => the service generates one
    string recipientId;
    string recipientName;
    string deliveryCompany;
    ParcelType type = ParcelType::Standard;
    string arrivalDateTime;   // blank => now (UTC); also accepts "YYYY-MM-DD hh:mm[:ss]"
};

// What staff want to change: only fields whose set... flag is true are touched. The Parcel ID is never editable.
struct ParcelEdit {
    bool setName = false;
    bool setRecipientId = false;
    bool setCompany = false;
    bool setType = false;
    bool setArrival = false;
    string name;
    string recipientId;
    string company;
    ParcelType type = ParcelType::Standard;
    string arrival;
};

// A snapshot of the sizes of every data structure, for the "data-structure statistics" screen (menu 5.5).
struct StructureStats {
    int registrySize = 0;
    int buckets = 0;
    int usedBuckets = 0;
    int longestChain = 0;
    double loadFactor = 0.0;
    int intakeSize = 0;
    string intakeFrontId;
    int heapSize = 0;
    string heapTopId;
    int stackDepth = 0;
    string stackTopText;
    int recentCount = 0;
    int recentCapacity = 0;
};

class ParcelService {
public:
    ParcelService();
    ParcelService(const ParcelService&) = delete;
    ParcelService& operator=(const ParcelService&) = delete;

    // Registers a parcel. On success `created` points to the registry-owned parcel (status Received); on failure
    // the message lists every problem found and nothing changes.
    OpResult registerParcel(const NewParcelInput& in, const Parcel*& created);

    // The next free team-style ID ("P1001", "P1002", ...). Skips IDs that already exist.
    string generateParcelId();

    const Parcel* findById(const string& id) const;   // O(1) average (hash table); nullptr if absent
    int totalParcels() const;
    int intakeCount() const;

    // ---- queries (R2): lists of non-owning pointers in no particular order. Searches scan every parcel, O(n);
    // only findById uses the hash table directly (O(1) average).
    ParcelList listAll() const;
    ParcelList searchByRecipientId(const string& recipientId) const;   // exact, ignoring case
    ParcelList searchByNameContains(const string& text) const;         // substring, ignoring case; blank text => empty list
    ParcelList searchByCompany(const string& company) const;           // exact, ignoring case
    ParcelList filterByStatus(ParcelStatus status) const;

    // The last registrations, oldest first (index count-1 is the newest). Non-owning pointers.
    ParcelList recentRegistrations() const;

    // Removes p from the recent buffer. A circular queue cannot delete from the middle, so it is rebuilt without p
    // (O(capacity)); called before a parcel is deleted so no dangling pointer stays.
    void purgeFromRecent(Parcel* p);

    // ---- sort & process incoming parcels (R3): every status change goes through the one private method
    // transitionTo and returns the O4 text "Parcel X: old -> new".

    // The front parcel of the intake queue (the next one to be sorted).
    OpResult peekNextIncoming(const Parcel*& out) const;

    // Sorts the FRONT intake parcel: Collection / Delivery / SpecialHandling / ReturnToSender make it Pending (it joins
    // the heap), Hold makes it On Hold. chosen == None accepts the suggested route. ReturnToSender and Hold need a reason.
    OpResult sortNextIncoming(Route chosen, const string& reason);

    // Sorts every intake parcel in arrival order with its suggested route; returns how many were sorted.
    int sortAllIncoming(int& routedCount, int& heldCount);

    // The pending parcels in processing order (most urgent first), O(n log n) on a copy of the heap (O2).
    ParcelList listPending() const;

    // Takes the most urgent pending parcel out of the heap (O(log n)) and makes it Processing (O3).
    OpResult processNext(const Parcel*& selected);

    // Finishes a Processing parcel: Collection -> Ready for Collection, Delivery -> Out for Delivery,
    // SpecialHandling -> Ready for Collection (handling note required), ReturnToSender -> Returned.
    OpResult completeProcessing(const string& parcelId, const string& handlingNote);

    // Pending/Processing -> On Hold (reason required); On Hold -> Pending again (route suggested afresh).
    OpResult holdParcel(const string& parcelId, const string& reason);
    OpResult releaseHold(const string& parcelId);

    // ---- update or remove records (R4, O4, O5)

    // Edits a Received, Pending or On Hold parcel. Everything is validated first and applied together. If a Pending
    // parcel's type or arrival time changes it is taken out of the heap and re-inserted so its priority is recomputed.
    OpResult updateParcelDetails(const string& parcelId, const ParcelEdit& edit);

    // Ready for Collection or Out for Delivery -> Collected ("collected" also means delivered). Note optional.
    OpResult markCollected(const string& parcelId, const string& note);
    // Ready / Out for Delivery / Processing / On Hold -> Returned. Reason required.
    OpResult markReturned(const string& parcelId, const string& reason);
    // Any parcel that is not finished -> Cancelled. Reason required.
    OpResult cancelParcel(const string& parcelId, const string& reason);
    // Any parcel that is not finished -> Missing. Note required.
    OpResult reportMissing(const string& parcelId, const string& note);

    // Success unless the parcel is missing or already final. The menus ask this BEFORE asking for a reason or note.
    OpResult checkNotFinished(const string& parcelId) const;

    // Hard delete of a Received (mistaken entry) or Cancelled parcel; its archive entry (a copy) stays.
    OpResult removeRecord(const string& parcelId);
    // Success if removeRecord would be allowed, otherwise the reason. Changes nothing.
    OpResult canRemove(const string& parcelId) const;

    // ---- reports (O5)
    // The completed-records history, MOST RECENT FIRST, copied into a new[] array (the caller delete[]s it).
    // Returns the number of entries. O(n).
    int getArchiveEntries(ArchiveEntry*& outArray);
    ParcelList processedParcels() const;   // Ready for Collection or Out for Delivery (waiting for hand-over)
    void statusCounts(int counts[PARCEL_STATUS_COUNT]) const;

    // The sizes and top elements of all five structures. O(buckets + n) (the longest-chain scan).
    StructureStats structureStats() const;

    int pendingCount() const;
    int onHoldCount() const;
    int archiveCount() const;

    // ---- persistence (ParcelPersistence.cpp). The file is the native CSV of ParcelStorage.hpp.

    // Writes every parcel to `path` (temporary file, then replace, so the old file stays intact if writing fails).
    OpResult saveToFile(const string& path) const;

    // Loads parcels from the CSV (replace = true discards the current data first). Afterwards ALL structures are
    // rebuilt from the registry: Received -> intake queue, Pending -> heap, final statuses -> archive stack, last arrivals -> recent buffer.
    OpResult loadFromFile(const string& path, bool replace, LoadReport& report);

    // ---- used by the other modules (Task 2 ...) because Task 1 owns the parcel records

    // Moves a parcel to a new status through the SAME rules as the menus (transition table, queues, archive).
    // Fails, changing nothing, if the parcel does not exist or the move is not allowed.
    OpResult changeStatus(const string& parcelId, ParcelStatus newStatus, const string& note);
    // Success if changeStatus would work, otherwise the reason. Changes nothing.
    OpResult checkStatusChange(const string& parcelId, ParcelStatus newStatus) const;

    // Undo support (Task 4): puts the parcel back in a status it had before (the transition table is not asked);
    // `expectedNow` must be its current status. apply = false only checks.
    OpResult restoreStatus(const string& parcelId, ParcelStatus expectedNow, ParcelStatus previous, bool apply);

    // Every parcel as a non-owning list (hash-table order). The caller sorts it if it needs an order. O(n)
    ParcelList allParcels() const;

private:
    ParcelRegistry m_registry;
    LinkedQueue<Parcel*> m_intakeQueue;
    PriorityQueue<Parcel*> m_processingQueue;
    LinkedStack<ArchiveEntry> m_archive;
    CircularQueue<Parcel*> m_recentRegistrations;
    long m_nextIdNumber;   // the next number generateParcelId will try

    // THE ONLY CODE THAT ASSIGNS Parcel::status: checks the status rules, moves the parcel between the structures,
    // stamps lastUpdated and archives a final status. alreadyOutOfHeap = true when the caller already took it out of the heap.
    OpResult transitionTo(Parcel& parcel, ParcelStatus newStatus, const string& note, bool alreadyOutOfHeap = false);

    Parcel* findMutable(const string& parcelId) const;   // registry lookup by (normalised) ID

    // Writes the validated `updated` values into `parcel`, keeping the heap correct.
    OpResult applyEdit(Parcel& parcel, const Parcel& updated, const string& changed);

    static string notFoundMessage(const string& parcelId);
    static string finishedMessage(const Parcel& parcel);

    // Recipient rules shared by registration and editing; `skip` is the parcel being edited.
    OpResult checkRecipient(const string& recipientId, const string& name, const Parcel* skip = nullptr) const;
    void noteIdUsed(const string& id);

    // ---- loading (ParcelPersistence.cpp)
    struct LoadContext;   // what the loader callback needs: this service and "clear before the first row"
    static bool acceptCallback(const Parcel& parcel, void* context, string& message);
    bool acceptLoaded(const Parcel& parcel, string& message);
    void clearAllParcels();
    OpResult rebuildStructures();
    OpResult finishLoad(const OpResult& readResult, const LoadReport& report, LoadContext& context);
};

}  // namespace task1
