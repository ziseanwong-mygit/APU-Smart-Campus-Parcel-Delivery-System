// Task1MenuMaintain.hpp
// Purpose: menu 4 "Update / remove parcels" (kept in its own file so Task1Menu.cpp stays short).
#pragma once

#include "ParcelService.hpp"

namespace task1 {

// Edit details, collected/delivered, return, cancel, report missing, remove record.
void runMaintainMenu(ParcelService& service);

}  // namespace task1
