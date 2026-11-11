// ParcelSort.hpp - ordering rules for parcel listings and sortParcels (the hand-written merge sort of Sorting.hpp).
// EVERY comparator ends with the unique Parcel ID, so the order is total and deterministic (descending is exactly the
// reverse of ascending).
#pragma once

#include "Parcel.hpp"
using namespace std;

namespace task1 {

// Each returns true when `a` belongs strictly BEFORE `b` in ascending order.
bool lessByArrival(Parcel* const& a, Parcel* const& b);   // earlier arrival first, then ID
bool lessById(Parcel* const& a, Parcel* const& b);        // Parcel ID
bool lessByName(Parcel* const& a, Parcel* const& b);      // recipient name ignoring case, then ID
bool lessByCompany(Parcel* const& a, Parcel* const& b);   // delivery company ignoring case, then ID
bool lessByStatus(Parcel* const& a, Parcel* const& b);    // status text A-Z (Cancelled ... Returned), then ID

enum class SortKey { Arrival, ParcelId, RecipientName, Company, Status };

// Sorts the list in place by the chosen key (only pointers move). Descending = ascending reversed in one extra pass.   O(n log n)
void sortParcels(ParcelList& list, SortKey key, bool ascending);

}  // namespace task1
