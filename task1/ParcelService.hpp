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

    // Registers 20 built-in sample parcels through registerParcel and returns how many were accepted.
    // Development aid: they use recipients REC001-REC006 of the supplied directory file.
    int loadBuiltInSamples();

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

    // PLACEHOLDER (Phase 7): arrival order only. Phase 7 replaces it with the real priority rule.
    static bool higherPriority(Parcel* const& a, Parcel* const& b);

    OpResult checkRecipient(const string& recipientId, const string& name) const;
    void noteIdUsed(const string& id);
};

}  // namespace task1
