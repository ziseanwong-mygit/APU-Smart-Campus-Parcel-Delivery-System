// ParcelService.hpp
// Purpose: ALL business logic of Task 1 (no console I/O: the menu and ParcelDisplay do the printing).
// It owns every data structure and ties them together:
//   m_registry            hash table - the only owner of Parcel objects (find by ID, duplicate check)
//   m_intakeQueue         linked queue (FIFO) - registered parcels waiting to be sorted, in arrival order
//   m_processingQueue     binary-heap priority queue - sorted (pending) parcels, most urgent first
//   m_archive             linked stack - final records, newest on top
//   m_recentRegistrations circular queue - the last N registrations
//   m_recipients          linked list - the recipient directory used to check recipient information
// Queues and the heap hold NON-OWNING Parcel pointers; the stack holds ArchiveEntry copies.
// Phase 5 uses the registry, the intake queue, the recent buffer and the directory; the heap and the
// stack are created now and used from Phase 7.
#pragma once

#include <string>

#include "CircularQueue.hpp"
#include "LinkedQueue.hpp"
#include "LinkedStack.hpp"
#include "Parcel.hpp"
#include "ParcelRegistry.hpp"
#include "ParcelStorage.hpp"
#include "PriorityQueue.hpp"
#include "RecipientDirectory.hpp"
#include "Result.hpp"
using namespace std;

namespace task1 {

// What staff type when registering a parcel. Text fields are raw; the service validates and cleans them.
struct NewParcelInput {
    string parcelId;          // blank => the service generates one
    string recipientId;
    string recipientName;
    string deliveryCompany;
    ParcelType type = ParcelType::Standard;
    string arrivalDateTime;   // blank => now (UTC); also accepts "YYYY-MM-DD hh:mm[:ss]"
};

// What staff want to change on a parcel. Only the fields whose set... flag is true are touched; the
// other fields are ignored. The Parcel ID can never be edited.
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
    string arrival;   // also accepts "YYYY-MM-DD hh:mm[:ss]"
};

// A snapshot of the sizes of every data structure, for the "data-structure statistics" screen (menu 5.5).
struct StructureStats {
    int registrySize = 0;        // hash table: parcels stored
    int buckets = 0;             // hash table: bucket array size (a prime)
    int usedBuckets = 0;         // hash table: buckets holding at least one parcel
    int longestChain = 0;        // hash table: parcels in the fullest bucket
    double loadFactor = 0.0;     // hash table: size / buckets
    int intakeSize = 0;          // linked queue: parcels waiting to be sorted
    string intakeFrontId;        // linked queue: the next parcel to be sorted ("" if empty)
    int heapSize = 0;            // binary heap: pending parcels
    string heapTopId;            // binary heap: the most urgent pending parcel ("" if empty)
    int stackDepth = 0;          // linked stack: completed records
    string stackTopText;         // linked stack: the newest record, "P1007 Collected" ("" if empty)
    int recentCount = 0;         // circular queue: registrations held
    int recentCapacity = 0;      // circular queue: size of the buffer
};

class ParcelService {
public:
    ParcelService();
    ParcelService(const ParcelService&) = delete;
    ParcelService& operator=(const ParcelService&) = delete;

    // Registers a parcel (steps are numbered in ParcelService.cpp). On success `created` points to the
    // registry-owned parcel (status Received, route None); on failure it is nullptr and the message lists
    // every problem found, one per line. Nothing is changed on failure.
    OpResult registerParcel(const NewParcelInput& in, const Parcel*& created);

    // The next free team-style ID ("P1001", "P1002", ...). Skips IDs that already exist.
    string generateParcelId();

    const Parcel* findById(const string& id) const;   // O(1) average (hash table); nullptr if absent
    int totalParcels() const;                         // all registered parcels
    int intakeCount() const;                          // parcels waiting in the intake queue

    // ---- queries (R2). Each returns a ParcelList of non-owning pointers, in no particular order (sort it
    // with sortParcels). An empty list means "nothing found". Searches scan every parcel: O(n); only the
    // lookup by Parcel ID (findById) uses the hash table directly and is O(1) on average.
    ParcelList listAll() const;
    ParcelList searchByRecipientId(const string& recipientId) const;   // exact, ignoring case
    ParcelList searchByNameContains(const string& text) const;         // substring, ignoring case; blank text => empty list
    ParcelList searchByCompany(const string& company) const;           // exact, ignoring case
    ParcelList filterByStatus(ParcelStatus status) const;
    ParcelList filterByType(ParcelType type) const;

    // The last registrations, oldest first (index count-1 is the newest). Non-owning pointers.
    ParcelList recentRegistrations() const;

    // Removes p from the recent-registrations buffer (the registry is not touched). Phase 8 calls this
    // before deleting a parcel so the buffer never holds a dangling pointer. A circular queue cannot
    // delete from the middle, so the buffer is rebuilt without p: O(capacity). Public so the self-test can
    // reach it.
    void purgeFromRecent(Parcel* p);

    // ---- sort & process incoming parcels (R3, O2, O3, O4). Every status change goes through the one
    // private method transitionTo; each successful operation returns the O4 text "Parcel X: old -> new".

    // The parcel at the front of the intake queue (the next one to be sorted). Fails with
    // "No incoming parcels are waiting to be sorted." when the queue is empty.
    OpResult peekNextIncoming(const Parcel*& out) const;

    // Sorts the FRONT intake parcel. chosen == Route::None accepts the suggested route. Collection,
    // Delivery, SpecialHandling and ReturnToSender make it Pending (it joins the priority heap); Hold makes it
    // On Hold. ReturnToSender and Hold need a reason. Nothing changes if a check fails.
    OpResult sortNextIncoming(Route chosen, const string& reason);

    // Sorts every intake parcel in arrival order with its suggested route. Returns the number sorted;
    // routedCount = sent to the pending list, heldCount = put on hold (always 0 with suggested routes).
    int sortAllIncoming(int& routedCount, int& heldCount);

    // The pending parcels in processing order (most urgent first), O(n log n) on a copy of the heap (O2).
    ParcelList listPending() const;

    // Takes the most urgent pending parcel out of the heap (O(log n)) and makes it Processing (O3).
    // Fails with "There are no pending parcels to process." when the heap is empty.
    OpResult processNext(const Parcel*& selected);

    // Finishes a Processing parcel: Collection -> Ready for Collection, Delivery -> Out for Delivery,
    // SpecialHandling -> Ready for Collection (a handling note is required), ReturnToSender -> Returned.
    OpResult completeProcessing(const string& parcelId, const string& handlingNote);

    // Pending/Processing -> On Hold (reason required); On Hold -> Pending again (route suggested afresh,
    // except that a staff-chosen ReturnToSender is kept).
    OpResult holdParcel(const string& parcelId, const string& reason);
    OpResult releaseHold(const string& parcelId);

    // ---- update or remove records (R4, O4, O5). The status verbs below go through transitionTo, so each
    // success returns the O4 text "Parcel X: old -> new" and a final status is archived.

    // Changes the details of a parcel that is Received, Pending or On Hold. Everything is validated first
    // and applied only if it is all valid (nothing is half-changed). A changed recipient is checked like at
    // registration (against the directory, or against the other parcels of that recipient). If a Pending
    // parcel's type or arrival time changes, it is taken out of the heap and put back so its priority is
    // recomputed. Asking for no actual change succeeds with the message "No changes ...".
    OpResult updateParcelDetails(const string& parcelId, const ParcelEdit& edit);

    // Ready for Collection or Out for Delivery -> Collected ("collected" also means delivered). Note optional.
    OpResult markCollected(const string& parcelId, const string& note);
    // Ready / Out for Delivery / Processing / On Hold -> Returned. Reason required.
    OpResult markReturned(const string& parcelId, const string& reason);
    // Any parcel that is not finished -> Cancelled. Reason required.
    OpResult cancelParcel(const string& parcelId, const string& reason);
    // Any parcel that is not finished -> Missing. Note required.
    OpResult reportMissing(const string& parcelId, const string& note);

    // Success unless the parcel does not exist or is already in a final status (Collected, Returned, Missing,
    // Cancelled); then the message is the same "already ... (completed)" text transitionTo gives. The menus
    // ask this BEFORE they ask for a reason or note, so staff never type text for an action that cannot happen.
    OpResult checkNotFinished(const string& parcelId) const;

    // Hard delete, only for a Received parcel (mistaken entry) or a Cancelled one (clean-up). The parcel
    // leaves the registry, the intake queue and the recent buffer; its archive entry stays (a copy).
    OpResult removeRecord(const string& parcelId);
    // Success if removeRecord would be allowed for this parcel, otherwise the reason (including "not found").
    // The menu asks this BEFORE it asks for a confirmation. Changes nothing.
    OpResult canRemove(const string& parcelId) const;

    // ---- reports (O5)
    // The completed-records history copied into a new[] array, MOST RECENT FIRST (the caller delete[]s it).
    // Returns the number of entries (0 and outArray = nullptr when empty). The stack is walked with
    // forEachTopDown, which pops and restores it, so this is not const. O(n).
    int getArchiveEntries(ArchiveEntry*& outArray);
    ParcelList processedParcels() const;   // Ready for Collection or Out for Delivery (waiting for hand-over)
    ParcelList completedParcels() const;   // Collected, Returned, Missing, Cancelled; newest update first
    void statusCounts(int counts[PARCEL_STATUS_COUNT]) const;   // counts[i] = parcels in status number i

    // The sizes and top elements of all five structures. O(buckets + n) (the longest-chain scan).
    StructureStats structureStats() const;

    int pendingCount() const;   // parcels in the priority heap
    int onHoldCount() const;    // parcels with status On Hold (scans the registry, O(n))
    int archiveCount() const;   // records on the completed-records stack

    // The most recent completed-record (top of the stack). Returns false if the stack is empty.   O(1)
    bool latestArchiveEntry(ArchiveEntry& out) const;

    // Self-check of the invariants of DESIGN.md section 6: every Received parcel is in the intake queue
    // exactly as often as the queue says, every Pending parcel is in the heap, no other parcel is in either,
    // and the archive holds one entry per finished parcel plus one per deleted Cancelled record.
    // On failure `problem` says what is wrong. O(n^2) - meant for tests, not for the menu.
    bool checkInvariants(string& problem) const;

    // Registers 20 built-in sample parcels through registerParcel and returns how many were accepted.
    // Development aid: they use recipients REC001-REC006 of the supplied directory file.
    int loadBuiltInSamples();

    // ---- persistence (ParcelPersistence.cpp). The file is the native CSV of ParcelStorage.hpp.

    // Writes every parcel to `path` (temporary file, then replace). Fails with a message if the file cannot
    // be written; the old file is then still intact.
    OpResult saveToFile(const string& path) const;

    // Loads parcels from the native CSV. replace = true first discards the current data (but only once the
    // file has been opened, so an unreadable file changes nothing); false keeps it and skips rows whose
    // Parcel ID already exists. Every accepted row must pass the same recipient rule as registration.
    // Afterwards ALL structures are rebuilt from the registry: Received parcels -> intake queue in arrival
    // order, Pending -> priority heap, final statuses -> archive stack (oldest first, so the newest ends on
    // top), the last RECENT_BUFFER_CAPACITY arrivals -> recent buffer, and the Parcel ID counter moves past
    // the highest loaded number. A missing file is success with 0 rows. A Pending parcel whose route makes no
    // sense gets the suggested route (reported as a warning).
    OpResult loadFromFile(const string& path, bool replace, LoadReport& report);

    // Same, for the team workbook's Parcels sheet saved as CSV (see ParcelImporter.hpp). Fails if the file
    // cannot be opened or has no usable header.
    OpResult importWorkbook(const string& path, bool replace, LoadReport& report);

    // ---- recipient directory ----
    OpResult loadRecipients(const string& path, int& loaded, int& skipped);
    OpResult saveRecipients(const string& path) const;
    bool hasRecipientDirectory() const;
    OpResult addRecipient(const RecipientRecord& record);
    const RecipientRecord* findRecipient(const string& id) const;
    const RecipientDirectory& recipientDirectory() const;

private:
    ParcelRegistry m_registry;
    LinkedQueue<Parcel*> m_intakeQueue;
    PriorityQueue<Parcel*> m_processingQueue;
    LinkedStack<ArchiveEntry> m_archive;
    CircularQueue<Parcel*> m_recentRegistrations;
    RecipientDirectory m_recipients;
    long m_nextIdNumber;   // the next number generateParcelId will try
    int m_removedRecords;  // Cancelled records deleted by removeRecord (their archive entries remain)

    // THE ONLY CODE THAT ASSIGNS Parcel::status. Checks the status rules, moves the parcel out of the
    // structure it leaves and into the one it enters, stamps lastUpdated, records `note` in the remarks,
    // and pushes an archive entry for a final status. Returns "Parcel X: old -> new" on success.
    // alreadyOutOfHeap = true when the caller has just taken the parcel out of the heap itself
    // (processNext uses extractTop, which is O(log n); removing it again would cost O(n)).
    OpResult transitionTo(Parcel& parcel, ParcelStatus newStatus, const string& note, bool alreadyOutOfHeap = false);

    Parcel* findMutable(const string& parcelId) const;   // registry lookup by (normalised) ID

    // Writes the already-validated `updated` values into `parcel`, keeping the heap correct (see
    // updateParcelDetails). `changed` names the fields that differ, for the success message.
    OpResult applyEdit(Parcel& parcel, const Parcel& updated, const string& changed);

    static string notFoundMessage(const string& parcelId);
    static string finishedMessage(const Parcel& parcel);   // "Parcel X is already Y (completed); ..."   // "No parcel found with ID X."

    // Recipient check shared by registration and editing. `skip` is a parcel to leave out of the
    // consistency scan (the parcel being edited must not clash with its own old values).
    OpResult checkRecipient(const string& recipientId, const string& name, const Parcel* skip = nullptr) const;
    void noteIdUsed(const string& id);

    // ---- loading (ParcelPersistence.cpp)
    struct LoadContext;   // what the loader callback needs: this service and "clear before the first row"
    static bool acceptCallback(const Parcel& parcel, void* context, string& message);
    bool acceptLoaded(const Parcel& parcel, string& message);   // duplicate / recipient checks, then registry
    void clearAllParcels();                                     // registry, every structure, ID counter
    OpResult rebuildStructures();                               // queues, heap, archive, recent buffer
    OpResult finishLoad(const OpResult& readResult, const LoadReport& report, LoadContext& context);
};

}  // namespace task1
