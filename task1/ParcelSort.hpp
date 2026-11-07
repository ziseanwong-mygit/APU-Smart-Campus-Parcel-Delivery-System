// ParcelSort.hpp
// Purpose: ordering rules for parcel listings (pure functions, no I/O) and sortParcels, which sorts a
// ParcelList with the hand-written merge sort of Sorting.hpp.
//
// EVERY comparator ends with the unique Parcel ID, so two different parcels are never "equal": the order
// is a total order and the sorted result is the same on every run (and descending is exactly the reverse
// of ascending).
#pragma once

#include "Parcel.hpp"
using namespace std;

namespace task1 {

// Each returns true when `a` belongs strictly BEFORE `b` in ascending order.
bool lessByArrival(Parcel* const& a, Parcel* const& b);   // earlier arrival first, then ID
bool lessById(Parcel* const& a, Parcel* const& b);        // Parcel ID
bool lessByName(Parcel* const& a, Parcel* const& b);      // recipient name ignoring case, then ID
bool lessByCompany(Parcel* const& a, Parcel* const& b);   // delivery company ignoring case, then ID
bool lessByStatus(Parcel* const& a, Parcel* const& b);    // status in enum order (Received ... OnHold), then ID

// For the completed-records report: the most recently updated parcel comes first, then by ID.
bool lessByNewestUpdate(Parcel* const& a, Parcel* const& b);

enum class SortKey { Arrival, ParcelId, RecipientName, Company, Status };

// Sorts the list in place by the chosen key. Only the pointers move; no parcel is touched.
// Descending is the ascending order reversed in one extra pass, which is exact because of the total order.
// O(n log n) (merge sort) + O(n) for the reversal.
void sortParcels(ParcelList& list, SortKey key, bool ascending);

}  // namespace task1
