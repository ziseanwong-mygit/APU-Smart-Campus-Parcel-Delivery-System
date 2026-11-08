// ParcelRegistry.cpp
// Purpose: implementation of the hash-table parcel registry (see ParcelRegistry.hpp for the overview).
#include "ParcelRegistry.hpp"

#include <new>   // std::bad_alloc, caught only in rehash()

#include "Config.hpp"
#include "StringUtil.hpp"
using namespace std;

namespace task1 {

namespace {

// djb2 (Daniel J. Bernstein): start at 5381, then h = h * 33 + character for every character.
// It is tiny, fast and spreads text keys such as "P1001" well, which is all a registry needs.
constexpr unsigned DJB2_SEED = 5381u;
constexpr unsigned DJB2_MULTIPLIER = 33u;

bool isPrime(int n) {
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

}  // namespace

int ParcelRegistry::nextPrimeAtLeast(int n) {
    if (n < 2) {
        n = 2;
    }
    while (!isPrime(n)) {
        ++n;
    }
    return n;
}

ParcelRegistry::ParcelRegistry(int initialBuckets)
    : m_buckets(nullptr), m_bucketCount(nextPrimeAtLeast(initialBuckets)), m_size(0) {
    m_buckets = new Node*[m_bucketCount]();   // () sets every bucket to nullptr (empty chain)
}

ParcelRegistry::~ParcelRegistry() {
    clear();
    delete[] m_buckets;
}

unsigned ParcelRegistry::hashOf(const string& parcelId) const {
    // Hash the UPPER-CASE ID so "p1001" and "P1001" are the same key. unsigned arithmetic wraps
    // around on overflow by definition, which is exactly what a hash function wants.
    const string key = toUpper(parcelId);
    unsigned hash = DJB2_SEED;
    for (size_t i = 0; i < key.size(); ++i) {
        hash = hash * DJB2_MULTIPLIER + static_cast<unsigned char>(key[i]);
    }
    return hash;
}

int ParcelRegistry::bucketIndexOf(const string& parcelId) const {
    return static_cast<int>(hashOf(parcelId) % static_cast<unsigned>(m_bucketCount));
}

bool ParcelRegistry::insert(Parcel* p) {
    if (p == nullptr || find(p->parcelId) != nullptr) {
        return false;   // duplicate IDs are refused; the caller still owns p
    }
    // Grow BEFORE the table gets too full: with load factor <= 0.75 the average chain stays shorter
    // than one node. Doubling (plus 1, then rounded up to a prime) means a rehash only happens after
    // the number of parcels has about doubled, so the O(n) cost averages out to O(1) per insert.
    if (static_cast<double>(m_size + 1) > HASH_MAX_LOAD * m_bucketCount) {
        rehash(nextPrimeAtLeast(2 * m_bucketCount + 1));
    }
    const int bucket = bucketIndexOf(p->parcelId);
    m_buckets[bucket] = new Node{p, m_buckets[bucket]};   // insert at the head of the chain: O(1)
    ++m_size;
    return true;
}

Parcel* ParcelRegistry::find(const string& parcelId) const {
    for (Node* node = m_buckets[bucketIndexOf(parcelId)]; node != nullptr; node = node->next) {
        if (equalsIgnoreCase(node->parcel->parcelId, parcelId)) {
            return node->parcel;
        }
    }
    return nullptr;
}

bool ParcelRegistry::remove(const string& parcelId) {
    const int bucket = bucketIndexOf(parcelId);
    Node* previous = nullptr;
    Node* current = m_buckets[bucket];
    while (current != nullptr && !equalsIgnoreCase(current->parcel->parcelId, parcelId)) {
        previous = current;
        current = current->next;
    }
    if (current == nullptr) {
        return false;
    }
    if (previous == nullptr) {
        m_buckets[bucket] = current->next;   // removing the head of the chain
    } else {
        previous->next = current->next;      // removing from the middle or the tail
    }
    delete current->parcel;   // the registry owns the parcel
    delete current;
    --m_size;
    return true;
}

ParcelList ParcelRegistry::snapshot() const {
    ParcelList list(m_size);
    int index = 0;
    for (int bucket = 0; bucket < m_bucketCount; ++bucket) {
        for (Node* node = m_buckets[bucket]; node != nullptr; node = node->next) {
            list.items[index++] = node->parcel;
        }
    }
    return list;   // handed over by ParcelList's move constructor
}

void ParcelRegistry::clear() {
    for (int bucket = 0; bucket < m_bucketCount; ++bucket) {
        Node* node = m_buckets[bucket];
        while (node != nullptr) {
            Node* next = node->next;
            delete node->parcel;
            delete node;
            node = next;
        }
        m_buckets[bucket] = nullptr;
    }
    m_size = 0;
}

void ParcelRegistry::rehash(int newBucketCount) {
    // The bucket array changes size, so every parcel needs a new bucket index. Only the NODES are
    // moved (re-linked into the new array); no Parcel is copied or deleted, so pointers to parcels
    // stay valid. If memory runs out the old table is simply kept: it still works, only more slowly.
    Node** bigger = nullptr;
    try {
        bigger = new Node*[newBucketCount]();
    } catch (const bad_alloc&) {
        return;
    }
    for (int bucket = 0; bucket < m_bucketCount; ++bucket) {
        Node* node = m_buckets[bucket];
        while (node != nullptr) {
            Node* next = node->next;
            const int target = static_cast<int>(hashOf(node->parcel->parcelId) % static_cast<unsigned>(newBucketCount));
            node->next = bigger[target];
            bigger[target] = node;
            node = next;
        }
    }
    delete[] m_buckets;
    m_buckets = bigger;
    m_bucketCount = newBucketCount;
}

double ParcelRegistry::loadFactor() const {
    return static_cast<double>(m_size) / m_bucketCount;
}

int ParcelRegistry::longestChain() const {
    int longest = 0;
    for (int bucket = 0; bucket < m_bucketCount; ++bucket) {
        int length = 0;
        for (Node* node = m_buckets[bucket]; node != nullptr; node = node->next) {
            ++length;
        }
        if (length > longest) {
            longest = length;
        }
    }
    return longest;
}

int ParcelRegistry::usedBuckets() const {
    int used = 0;
    for (int bucket = 0; bucket < m_bucketCount; ++bucket) {
        if (m_buckets[bucket] != nullptr) {
            ++used;
        }
    }
    return used;
}

}  // namespace task1
