// ParcelRules.cpp
// Purpose: implementation of the routing and priority rules, each with its justification.
#include "ParcelRules.hpp"

#include "DateTimeUtil.hpp"
using namespace std;

namespace task1 {

Route suggestRoute(const Parcel& parcel) {
    switch (parcel.type) {
        case ParcelType::Fragile:
        case ParcelType::SpecialHandling:
            return Route::SpecialHandling;   // needs trained, careful handling, not the normal counter
        case ParcelType::Large:
            return Route::Delivery;          // too bulky to be carried away from a collection counter
        case ParcelType::Standard:
        case ParcelType::Document:
            return Route::Collection;        // ordinary items: the recipient collects them
    }
    return Route::Collection;
}

int priorityLevel(const Parcel& parcel) {
    // Checked FIRST: a parcel going back to the sender is not time-critical, whatever its type.
    if (parcel.route == Route::ReturnToSender) {
        return 5;
    }
    switch (parcel.type) {
        case ParcelType::Fragile:
        case ParcelType::SpecialHandling:
            return 1;   // fragile or special items risk damage and loss if they wait
        case ParcelType::Document:
            return 2;   // documents are usually time-sensitive
        case ParcelType::Large:
            return 3;   // bulky but sturdy
        case ParcelType::Standard:
            return 4;   // ordinary parcels can wait
    }
    return 4;
}

bool higherPriority(Parcel* const& a, Parcel* const& b) {
    const int levelA = priorityLevel(*a);
    const int levelB = priorityLevel(*b);
    if (levelA != levelB) {
        return levelA < levelB;   // lower number = more urgent
    }
    const int byArrival = compareIso(a->arrivalDateTime, b->arrivalDateTime);
    if (byArrival != 0) {
        return byArrival < 0;     // inside one level, first come first served (fair)
    }
    return a->parcelId < b->parcelId;   // the unique ID makes the order total, so it is deterministic
}

string describeRoute(Route route) {
    switch (route) {
        case Route::None:            return "Not yet sorted";
        case Route::Collection:      return "Prepare for recipient collection";
        case Route::Delivery:        return "Assign for campus delivery";
        case Route::SpecialHandling: return "Send for special handling";
        case Route::ReturnToSender:  return "Process for return to sender";
        case Route::Hold:            return "Place on hold for investigation";
    }
    return "Unknown";
}

string priorityLabel(int level) {
    switch (level) {
        case 1: return "1 - Fragile / special";
        case 2: return "2 - Document";
        case 3: return "3 - Large";
        case 4: return "4 - Standard";
        case 5: return "5 - Return to sender";
    }
    return to_string(level);
}

}  // namespace task1
