// Task1Menu.cpp
// Purpose: top-level menu shell. Options 1-6 are placeholders until their phases are built.
#include <iostream>

#include "Task1Menu.hpp"
#include "InputHelper.hpp"
using namespace std;

namespace task1 {

namespace {

void printMainMenu() {
    printHeader("TASK 1: PARCEL INTAKE, SORTING & PROCESSING");
    cout << "1. Register a new parcel\n"
         << "2. Maintain & locate parcels\n"
         << "3. Sort & process incoming\n"
         << "4. Update / remove parcels\n"
         << "5. Reports & records\n"
         << "6. Data & tools\n"
         << "0. Exit\n";
}

}  // namespace

void runMainMenu() {
    while (true) {
        printMainMenu();
        int choice = 0;
        if (!readMenuChoice("Choice: ", 0, 6, choice)) {
            cout << "\n(end of input) Exiting.\n";
            return;
        }
        if (choice == 0) {
            cout << "Goodbye.\n";
            return;
        }
        cout << "Not implemented yet.\n";
    }
}

}  // namespace task1
