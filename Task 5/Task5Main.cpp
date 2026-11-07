// Task5Main.cpp
// Purpose: stand-alone launcher for testing Task 5 alone. The team's integration main replaces
// this file: it creates ONE ParcelBST and passes it to runTask5Menu(tree) and to the other tasks.
#include <iostream>
#include <string>

#include "ParcelBST.hpp"
#include "Task5Menu.hpp"
using namespace std;

int main() {
    cout << "=== Task 5: Parcel Category Organisation Module ===" << endl;
    cout << "Use AVL self-balancing tree? (y = AVL, n = plain BST): ";
    string mode;
    getline(cin, mode);
    ParcelBST tree(!(mode == "n" || mode == "N"));
    runTask5Menu(tree);
    return 0;
}
