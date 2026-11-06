// Task5Menu.hpp
// Purpose: the console menu of Task 5 (Parcel Category Organisation).
// The integrated system owns the ParcelBST (one shared tree for all tasks) and calls this menu.
#ifndef TASK5_MENU_HPP
#define TASK5_MENU_HPP

#include "ParcelBST.hpp"

// Runs the Task 5 menu on the given tree until the user chooses 0 (Exit) or input ends.
// The tree is passed by reference: never copy it, other modules share the same tree.
void runTask5Menu(ParcelBST& tree);

#endif
