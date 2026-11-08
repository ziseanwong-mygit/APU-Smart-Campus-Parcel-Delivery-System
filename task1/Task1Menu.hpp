// Task1Menu.hpp
// Purpose: console menus for Task 1 (top level only in Phase 0).
#pragma once

#include "ParcelService.hpp"

namespace task1 {

// Loads the saved data into `service`, then shows the main menu in a loop until the user chooses 0 or
// input ends (EOF). The data is saved on exit.
void runMainMenu(ParcelService& service);

}  // namespace task1
