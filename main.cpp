// main.cpp
// Purpose: thin launcher. "--selftest" runs the unit checks ("--selftest --stress" adds the stress and fuzz
// suite); "--data <path>" makes the program use another parcel file instead of data/task1_parcels.csv
// (the scripted tests use it so they never touch the real data). The team's integration main will replace
// this file.
#include <string>

#include "task1/SelfTest.hpp"
#include "task1/Task1Api.hpp"

int main(int argc, char* argv[]) {
    bool selfTest = false;
    bool stress = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--selftest") {
            selfTest = true;
        } else if (arg == "--stress") {
            stress = true;
        } else if (arg == "--data" && i + 1 < argc) {
            task1::setDataFilePath(argv[++i]);
        }
    }
    if (selfTest) {
        return task1::runSelfTests(true, stress);
    }
    return task1::runTask1Module();
}
