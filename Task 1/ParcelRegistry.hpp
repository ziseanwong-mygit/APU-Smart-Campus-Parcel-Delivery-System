// ParcelRegistry.hpp
// The master store of all Parcel records: a hand-written HASH TABLE with SEPARATE CHAINING and the ONLY OWNER of
// Parcel objects (the queues and the heap hold non-owning pointers).
// How: the djb2 hash of the Parcel ID % bucket count picks a bucket (a linked chain). When the load factor passes
// 0.75 the bucket array grows to a larger prime and every node is re-linked (rehash).
// insert/find/remove are O(1) on average (O(n) worst case). The table keeps no order, so sorted lists use merge sort.
// IDs are matched case-insensitively.
#pragma once

#include <string>

#include "Config.hpp"
#include "Parcel.hpp"
using namespace std;

namespace task1 {

class ParcelRegistry {
public:
    explicit ParcelRegistry(int initialBuckets = HASH_INITIAL_BUCKETS);
    ~ParcelRegistry();   // deletes every Parcel and every node
    ParcelRegistry(const ParcelRegistry&) = delete;
    ParcelRegistry& operator=(const ParcelRegistry&) = delete;

    // Stores p and TAKES OWNERSHIP. False (the caller keeps p) if p is null or the ID already exists.   O(1) average
    bool insert(Parcel* p);

    // Returns the parcel with this ID (ignoring case), or nullptr if there is none.   O(1) average
    Parcel* find(const string& parcelId) const;

    // Deletes the parcel with this ID. Returns: false if there is none.   O(1) average
    bool remove(const string& parcelId);

    int size() const { return m_size; }
    bool isEmpty() const { return m_size == 0; }

    // Non-owning pointers to every stored parcel, in no particular order.   O(n + buckets)
    ParcelList snapshot() const;

    // Deletes every parcel; the bucket array is kept.   O(n + buckets)
    void clear();

    // ---- statistics (for the "data-structure statistics" screen and the Q&A) ----
    int bucketCount() const { return m_bucketCount; }
    double loadFactor() const;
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
