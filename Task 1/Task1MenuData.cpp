// Task1MenuData.cpp - automatic persistence for the menus: start-up load and autosave (no menu; ParcelService does the work).
#include "Task1MenuData.hpp"

#include <fstream>
#include <iostream>

#include "Config.hpp"
#include "ParcelDisplay.hpp"
using namespace std;

namespace task1 {

namespace {

// The data file in use: DATA_FILE_PATH unless main() was given --data <path> (a function-local static, so no global).
string& currentDataPath() {
    static string path = DATA_FILE_PATH;
    return path;
}

constexpr int MAX_WARNINGS_SHOWN = 5;   // warnings printed after a load (the report keeps up to 20)

// Copies a file byte for byte, to keep the original of a parcel file that had unreadable rows (the next autosave rewrites it).
bool copyFile(const string& from, const string& to) {
    ifstream in(from.c_str(), ios::binary);
    ofstream out(to.c_str(), ios::binary);
    if (!in || !out) {
        return false;
    }
    out << in.rdbuf();
    out.flush();
    return static_cast<bool>(out) || in.peek() == EOF;
}

}  // namespace

const string& dataFilePath() {
    return currentDataPath();
}

void setDataFilePath(const string& path) {
    currentDataPath() = path;
}

void autosave(const ParcelService& service) {
    const OpResult result = service.saveToFile(dataFilePath());
    if (!result.ok) {
        printError("Autosave failed - the latest changes exist only in memory.\n" + result.message);
    }
}

void loadStartupData(ParcelService& service) {
    LoadReport report;
    const OpResult parcels = service.loadFromFile(dataFilePath(), true, report);
    if (!parcels.ok) {
        printError(parcels.message);
    } else if (!report.fileFound) {
        printInfo(parcels.message);
    } else if (report.skipped == 0) {
        printInfo("Loaded " + to_string(report.loaded) + " parcels from " + dataFilePath() + ".");
    } else {
        printLoadReport("Loaded parcels from " + dataFilePath(), report, MAX_WARNINGS_SHOWN);
        const string backup = dataFilePath() + ".bad";
        printInfo(copyFile(dataFilePath(), backup)
                      ? "The skipped rows are kept: the original file was copied to " + backup + "."
                      : "Could not keep a copy of the original file; the skipped rows will be lost at the next save.");
    }
}

}  // namespace task1
