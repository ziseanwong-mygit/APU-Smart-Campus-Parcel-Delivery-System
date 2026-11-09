// Task1Menu.hpp - the console menus of Task 1 (main menu).
#pragma once

#include "ParcelService.hpp"

namespace task1 {

// Loads the saved data into `service`, then shows the main menu in a loop until the user chooses 0 or
// input ends (EOF). The data is saved on exit.
void runMainMenu(ParcelService& service);

}  // namespace task1
