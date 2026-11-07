// Task1MenuMaintain.hpp
// Purpose: menu 4 "Update / remove parcels" and the first reports of menu 5 (kept in their own file so
// Task1Menu.cpp stays short).
#pragma once

#include "ParcelService.hpp"

namespace task1 {

// Edit details, collected/delivered, return, cancel, report missing, remove record.
void runMaintainMenu(ParcelService& service);

// Reports: processed parcels, the completed-records history (stack, newest first) and the status counts.
// (The pending list and the data-structure statistics are added in Phase 11.)
void runReportsMenu(ParcelService& service);

}  // namespace task1
