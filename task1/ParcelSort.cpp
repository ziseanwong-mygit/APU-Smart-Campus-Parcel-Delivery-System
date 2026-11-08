// ParcelSort.cpp
// Purpose: implementation of the parcel comparators and sortParcels (see ParcelSort.hpp).
#include "ParcelSort.hpp"

#include "DateTimeUtil.hpp"
#include "Sorting.hpp"
#include "StringUtil.hpp"
using namespace std;

namespace task1 {

namespace {

// primary < 0 / > 0 decides the order; when it is 0 (a tie) the unique Parcel ID breaks the tie.
bool decide(int primary, const Parcel* a, const Parcel* b) {
    return primary != 0 ? primary < 0 : a->parcelId < b->parcelId;
}

int compareIgnoringCase(const string& a, const string& b) {
    return toLower(a).compare(toLower(b));
}

}  // namespace

bool lessByArrival(Parcel* const& a, Parcel* const& b) {
    return decide(compareIso(a->arrivalDateTime, b->arrivalDateTime), a, b);
}

bool lessById(Parcel* const& a, Parcel* const& b) {
    return a->parcelId < b->parcelId;
}

bool lessByName(Parcel* const& a, Parcel* const& b) {
    return decide(compareIgnoringCase(a->recipientName, b->recipientName), a, b);
}

bool lessByCompany(Parcel* const& a, Parcel* const& b) {
    return decide(compareIgnoringCase(a->deliveryCompany, b->deliveryCompany), a, b);
}

bool lessByStatus(Parcel* const& a, Parcel* const& b) {
    // Alphabetical by the status text staff see on screen (Cancelled, Collected, Missing, ...). The enum order
    // is the workflow order, which looks unsorted in a table that shows the words.
    return decide(compareIgnoringCase(toDisplay(a->status), toDisplay(b->status)), a, b);
}

bool lessByNewestUpdate(Parcel* const& a, Parcel* const& b) {
    // compareIso(b, a) < 0 means b is EARLIER than a, i.e. a is newer and must come first.
    return decide(compareIso(b->lastUpdated, a->lastUpdated), a, b);
}

void sortParcels(ParcelList& list, SortKey key, bool ascending) {
    switch (key) {
        case SortKey::Arrival:       mergeSort(list.items, list.count, lessByArrival); break;
        case SortKey::ParcelId:      mergeSort(list.items, list.count, lessById); break;
        case SortKey::RecipientName: mergeSort(list.items, list.count, lessByName); break;
        case SortKey::Company:       mergeSort(list.items, list.count, lessByCompany); break;
        case SortKey::Status:        mergeSort(list.items, list.count, lessByStatus); break;
    }
    if (!ascending) {
        for (int low = 0, high = list.count - 1; low < high; ++low, --high) {
            Parcel* temp = list.items[low];
            list.items[low] = list.items[high];
            list.items[high] = temp;
        }
    }
}

}  // namespace task1
