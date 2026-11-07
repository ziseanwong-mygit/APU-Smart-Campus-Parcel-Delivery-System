// Task2Menu.hpp
// Purpose: Public console menu entry point for Task 2 (called by the team's integration main).
// Author: Lim Shu Ye (TP077096)
#ifndef TASK2_MENU_HPP
#define TASK2_MENU_HPP

#include "ServiceRequestManager.hpp"

namespace task2 {

bool promptLine(const string& label, string& out);
bool promptNumber(const string& label, int minVal, int maxVal, int& out);

// Runs the interactive Task 2 menu on the given manager.
void runTask2Menu(ServiceRequestManager& manager);

} // namespace task2

#endif
