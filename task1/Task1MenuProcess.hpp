// Task1MenuProcess.hpp
// Purpose: menu 3 "Sort & process incoming" (kept in its own file so Task1Menu.cpp stays short).
#pragma once

#include "ParcelService.hpp"

namespace task1 {

// Shows the sort-and-process submenu until staff choose 0 (back) or input ends.
void runProcessMenu(ParcelService& service);

}  // namespace task1
