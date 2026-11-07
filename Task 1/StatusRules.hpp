// StatusRules.hpp
// Purpose: the parcel status machine (DESIGN.md section 3). isTransitionAllowed is the single
// source of truth for which status changes are legal. Pure functions, no I/O.
#pragma once

#include <string>

#include "Parcel.hpp"
using namespace std;

namespace task1 {

// True when a parcel may move from status 'from' to status 'to'. O(1) table lookup.
bool isTransitionAllowed(ParcelStatus from, ParcelStatus to);

// True for Collected, Returned, Missing, Cancelled (no further changes allowed).
bool isTerminal(ParcelStatus s);

// Human-readable list of the statuses reachable from 'from', e.g. "Pending, On Hold, Cancelled, Missing",
// or "none (terminal)" when there are none.
string allowedTargetsText(ParcelStatus from);

}  // namespace task1
