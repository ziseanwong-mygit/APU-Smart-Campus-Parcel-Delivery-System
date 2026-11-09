// Task1Api.cpp - the public entry point of the Task 1 module.
#include "Task1Api.hpp"

// The team's main.cpp includes only some Task 1 .cpp files and compiles everything as ONE file, so the rest of the
// module is included here to keep that build linking (Task1Api.cpp is included once, after the others).
#include "ParcelRegistry.cpp"
#include "ParcelRules.cpp"
#include "ParcelSort.cpp"
#include "ParcelStorage.cpp"
#include "ParcelService.cpp"
#include "ParcelProcessing.cpp"
#include "ParcelMaintenance.cpp"
#include "ParcelPersistence.cpp"
#include "ParcelDisplay.cpp"
#include "Task1MenuData.cpp"
#include "Task1MenuProcess.cpp"
#include "Task1MenuMaintain.cpp"
#include "Task1MenuReports.cpp"

#include "ParcelService.hpp"
#include "Task1Menu.hpp"
#include "Task1MenuData.hpp"

namespace task1 {

// setDataFilePath is implemented in Task1MenuData.cpp (it owns the data path).

ParcelService& sharedParcelService() {
    static ParcelService service;   // created on first use, lives until the program ends
    return service;
}

OpResult loadSharedParcels() {
    LoadReport report;
    return sharedParcelService().loadFromFile(dataFilePath(), true, report);
}

void saveSharedParcels() {
    autosave(sharedParcelService());
}

int runTask1Module() {
    runMainMenu(sharedParcelService());
    return 0;
}

}  // namespace task1
