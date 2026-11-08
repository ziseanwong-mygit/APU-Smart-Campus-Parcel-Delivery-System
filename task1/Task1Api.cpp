// Task1Api.cpp
// Purpose: implements the public entry point of the Task 1 module.
#include "Task1Api.hpp"

#include "ParcelService.hpp"
#include "Task1Menu.hpp"
#include "Task1MenuData.hpp"

namespace task1 {

// setDataFilePath is implemented in Task1MenuData.cpp (it owns the data path).

int runTask1Module() {
    ParcelService service;   // the one service for this run: it owns every data structure
    runMainMenu(service);    // loads the saved data first and saves on exit
    return 0;
}

}  // namespace task1
