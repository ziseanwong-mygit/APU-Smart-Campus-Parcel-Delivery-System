// Task1Menu.cpp
// Purpose: top-level menu shell. Options 1-6 are placeholders until their phases are built.
#include "Task1Menu.hpp"

#include <iostream>

#include "InputHelper.hpp"

namespace task1 {

namespace {

void printMainMenu() {
    printHeader("TASK 1: PARCEL INTAKE, SORTING & PROCESSING");
    std::cout << "1. Register a new parcel\n"
              << "2. Maintain & locate parcels\n"
              << "3. Sort & process incoming\n"
              << "4. Update / remove parcels\n"
              << "5. Reports & records\n"
              << "6. Data & tools\n"
              << "0. Exit\n";
}

// Maps a menu choice 1-6 to the phase that will implement it. Returns 0 for any other choice.
int phaseForChoice(int choice) {
    switch (choice) {
        case 1: return 5;
        case 2: return 6;
        case 3: return 7;
        case 4: return 8;
        case 5: return 11;
        case 6: return 9;
        default: return 0;
    }
}

}  // namespace

void runMainMenu() {
    while (true) {
        printMainMenu();
        int choice = 0;
        if (!readMenuChoice("Choice: ", 0, 6, choice)) {
            std::cout << "\n(end of input) Exiting.\n";
            return;
        }
        if (choice == 0) {
            std::cout << "Goodbye.\n";
            return;
        }
        std::cout << "Not implemented yet (Phase " << phaseForChoice(choice) << ")\n";
    }
}

}  // namespace task1
