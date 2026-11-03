// main.cpp
// Purpose: thin launcher. "--selftest" runs the unit checks; otherwise starts the Task 1 menu.
// The team's integration main will replace this file.
#include <string>

#include "task1/SelfTest.hpp"
#include "task1/Task1Api.hpp"

int main(int argc, char* argv[]) {
    if (argc > 1 && argv[1] == std::string("--selftest")) {
        return task1::runSelfTests();
    }
    return task1::runTask1Module();
}
