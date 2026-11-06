// main.cpp
// Purpose: thin launcher for the Task 3 module. The team's integration main will replace this file
// and simply call task3::runTask3Module(manager).
#include "task3/Task3Menu.hpp"

int main() {
    task3::ResourceManager manager;
    return task3::runTask3Module(manager);
}
