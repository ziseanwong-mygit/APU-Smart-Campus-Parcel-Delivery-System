// ParcelRegistry.hpp
// Purpose: the master store of all Parcel records, keyed by Parcel ID. It is a hand-written HASH TABLE
// with SEPARATE CHAINING and the ONLY OWNER of Parcel objects.
//
// How it works: an array of buckets; each bucket is a singly linked chain of nodes. A Parcel ID is
// turned into a number by the djb2 hash and "% bucket count" picks the bucket. Two IDs that land in
// the same bucket simply share a chain. When the table gets too full (load factor over 0.75) the
// bucket array grows to a larger prime size and every node is re-linked ("rehash").
//
// Complexity: insert, find and remove are O(1) on average (chains stay short because the table grows)
// and O(n) in the worst case (every ID in one chain). Rehash is O(n + buckets) but happens only when
// the size doubles, so inserts stay O(1) amortised. The table keeps NO order, so a sorted listing needs
// the merge sort of Sorting.hpp.
//
// Ownership: insert() takes ownership of the Parcel. remove(), clear() and the destructor delete the
// Parcel objects and the chain nodes. Everything else (queues, heap, lists) only holds non-owning
// pointers to parcels that live here.
//
// IDs are matched case-insensitively. The registry knows nothing about statuses, queues or menus.
// Its interface is deliberately narrow (insert / find / remove / snapshot) so that it could be swapped
// for a different structure (see DESIGN.md decision D1).
#pragma once

#include <string>

#include "Config.hpp"
#include "Parcel.hpp"
using namespace std;

namespace task1 {

class ParcelRegistry {
public:
    // initialBuckets is rounded UP to the next prime number (a prime bucket count spreads hash values
    // more evenly over the buckets).
    explicit ParcelRegistry(int initialBuckets = HASH_INITIAL_BUCKETS);
    ~ParcelRegistry();   // deletes every Parcel and every node
    ParcelRegistry(const ParcelRegistry&) = delete;
    ParcelRegistry& operator=(const ParcelRegistry&) = delete;

    // Stores p and TAKES OWNERSHIP of it. Returns: false (the caller keeps ownership of p) if p is
    // null or a parcel with the same ID (ignoring case) is already stored.   O(1) average
    bool insert(Parcel* p);

    // Returns the parcel with this ID (ignoring case), or nullptr if there is none.   O(1) average
    Parcel* find(const string& parcelId) const;

    // Deletes the parcel with this ID. Returns: false if there is none.   O(1) average
    bool remove(const string& parcelId);

    int size() const { return m_size; }            // O(1)
    bool isEmpty() const { return m_size == 0; }   // O(1)

    // A list of non-owning pointers to every stored parcel, in no particular order. The list must not
    // be used after the parcels it points to were removed.   O(n + buckets)
    ParcelList snapshot() const;

    // Deletes every parcel; the bucket array is kept.   O(n + buckets)
    void clear();

    // ---- statistics (for the "data-structure statistics" screen and the Q&A) ----
    int bucketCount() const { return m_bucketCount; }   // size of the bucket array (a prime)
    double loadFactor() const;                          // size / bucketCount
    int longestChain() const;                           // nodes in the fullest bucket   O(buckets + n)
    int usedBuckets() const;                            // buckets holding at least one node   O(buckets)
    int bucketIndexOf(const string& parcelId) const;    // which bucket this ID would use

private:
    struct Node {
        Parcel* parcel;   // owned by the registry
        Node* next;
    };

    Node** m_buckets;     // array of m_bucketCount chain heads (nullptr = empty bucket)
    int m_bucketCount;
    int m_size;

    unsigned hashOf(const string& parcelId) const;
    void rehash(int newBucketCount);
    static int nextPrimeAtLeast(int n);
};

}  // namespace task1
