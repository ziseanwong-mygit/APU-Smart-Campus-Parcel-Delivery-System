// ParcelRules.hpp
// Purpose: the routing and priority rules of Task 1 (DESIGN.md section 4), as pure functions.
// Each rule has its justification next to it in ParcelRules.cpp (examiners ask "why this order?").
#pragma once

#include <string>

#include "Parcel.hpp"
using namespace std;

namespace task1 {

// The route staff are offered when a parcel is sorted (staff may override it).
Route suggestRoute(const Parcel& parcel);

// Urgency level, 1 (most urgent) to 5 (least urgent).
int priorityLevel(const Parcel& parcel);

// The heap comparator: true when `a` must be processed BEFORE `b`. Lower level first, then the earlier
// arrival time, then the smaller Parcel ID - a total order, so the processing order is deterministic.
bool higherPriority(Parcel* const& a, Parcel* const& b);

// Screen text for a route as an action ("Prepare for recipient collection") and for a level ("1 - Urgent ...").
string describeRoute(Route route);
string priorityLabel(int level);

}  // namespace task1
