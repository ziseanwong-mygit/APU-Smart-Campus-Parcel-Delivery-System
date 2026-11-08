// Task1MenuData.cpp
// Purpose: menu 6 "Data & tools", start-up loading and autosave (see Task1MenuData.hpp). The menu only
// asks and prints; saving, loading and importing are done by ParcelService.
#include "Task1MenuData.hpp"

#include <fstream>
#include <iostream>

#include "Config.hpp"
#include "InputHelper.hpp"
#include "ParcelDisplay.hpp"
#include "SelfTest.hpp"
#include "StringUtil.hpp"
#include "Task1Demo.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

// The data file in use: DATA_FILE_PATH unless main() was given --data <path>. A function-local static, so there
// is no global variable to initialise before main.
string& currentDataPath() {
    static string path = DATA_FILE_PATH;
    return path;
}

constexpr int MAX_WARNINGS_SHOWN = 5;   // warnings printed after a load (the report keeps up to 20)

// ---------------------------------------------------------------- recipient directory (menu 6.7)

// Adds a recipient to the directory and saves the directory file. Blank is allowed for the three
// extra columns, which Task 1 does not use for any rule.
void addRecipientFlow(ParcelService& service) {
    RecipientRecord record;
    if (!readValidated("Recipient ID (x = cancel): ", validateRecipientId, record.recipientId, true) ||
        !readValidated("Recipient name (x = cancel): ", validateRecipientName, record.recipientName, true) ||
        !readLine("Student/staff ID (may be blank): ", record.studentOrStaffId) ||
        !readLine("Recipient type, e.g. Student or Staff (may be blank): ", record.recipientType) ||
        !readLine("Contact email (may be blank): ", record.contactEmail)) {
        printInfo("Cancelled. Nothing was added.");
        return;
    }
    OpResult result = service.addRecipient(record);
    if (result.ok) {
        result = service.saveRecipients(RECIPIENT_FILE_PATH);   // keep the file in step with the list
    }
    if (result.ok) {
        printOk("Recipient added and saved.");
    } else {
        printError(result.message);
    }
}

void findRecipientFlow(const ParcelService& service) {
    string id;
    if (!readValidated("Recipient ID (x = cancel): ", validateRecipientId, id, true)) {
        return;
    }
    const RecipientRecord* record = service.findRecipient(normalizeRecipientId(id));
    if (record == nullptr) {
        printInfo("No recipient found with ID " + normalizeRecipientId(id) + ".");
    } else {
        printRecipientDetail(*record);
    }
}

void runRecipientMenu(ParcelService& service) {
    while (true) {
        printHeader("RECIPIENT DIRECTORY");
        cout << "1. List all recipients\n2. Find a recipient by ID\n3. Add a recipient\n0. Back\n";
        int choice = 0;
        if (!readMenuChoice("Enter choice [0-3]: ", 0, 3, choice) || choice == 0) {
            return;
        }
        if (choice == 1) {
            printRecipientTable(service.recipientDirectory());
        } else if (choice == 2) {
            findRecipientFlow(service);
        } else {
            addRecipientFlow(service);
        }
    }
}

// ---------------------------------------------------------------- save, reload, sample data, import

void saveNowFlow(const ParcelService& service) {
    const OpResult result = service.saveToFile(dataFilePath());
    if (result.ok) {
        printOk("Saved " + to_string(service.totalParcels()) + " parcels to " + dataFilePath() + ".");
    } else {
        printError(result.message);
    }
}

void reloadFlow(ParcelService& service) {
    printInfo("Every change is saved automatically, so there are no unsaved changes to lose.");
    bool yes = false;
    if (!confirm("Re-read " + dataFilePath() + " now (this replaces what is in memory)?", yes) || !yes) {
        printInfo("Nothing was reloaded.");
        return;
    }
    LoadReport report;
    const OpResult result = service.loadFromFile(dataFilePath(), true, report);
    if (!result.ok) {
        printError(result.message);
    } else if (!report.fileFound) {
        printInfo(result.message);   // nothing was changed
    } else {
        printLoadReport("Reloaded", report, MAX_WARNINGS_SHOWN);
    }
}

// Merge or replace? Returns false if staff cancel (or the input ends). A replace needs a confirmation.
bool askLoadMode(bool& replace) {
    cout << "  1. Merge with the current parcels (rows with an existing Parcel ID are skipped)\n"
         << "  2. Replace all current parcels\n  0. Cancel\n";
    int choice = 0;
    if (!readMenuChoice("Enter choice [0-2]: ", 0, 2, choice) || choice == 0) {
        return false;
    }
    replace = (choice == 2);
    bool yes = true;
    return !replace || (confirm("This discards every parcel now in memory. Continue?", yes) && yes);
}

// Runs the unit checks (they use temporary files under tests/outputs, never the real data file).
void selfTestFlow() {
    bool yes = false;
    if (!confirm("Run the self-tests now (about 2800 checks, a few seconds)?", yes) || !yes) {
        printInfo("Self-tests not run.");
        return;
    }
    const int failed = runSelfTests(false);
    if (failed == 0) {
        printOk("All self-tests passed.");
    } else {
        printError("Some self-tests FAILED - see the lines starting with FAIL above.");
    }
}

void loadSampleFlow(ParcelService& service) {
    bool replace = false;
    if (!askLoadMode(replace)) {
        printInfo("Nothing was loaded.");
        return;
    }
    LoadReport report;
    const OpResult result = service.loadFromFile(SAMPLE_FILE_PATH, replace, report);
    if (!result.ok) {
        printError(result.message);
    } else if (!report.fileFound) {
        printError(string("The sample file was not found: ") + SAMPLE_FILE_PATH);
    } else {
        printLoadReport("Sample data", report, MAX_WARNINGS_SHOWN);
        autosave(service);
    }
}

void importFlow(ParcelService& service) {
    string path;
    if (!readLine(string("Workbook CSV file (Enter = ") + WORKBOOK_IMPORT_DEFAULT_PATH + "): ", path)) {
        return;
    }
    path = path.empty() ? WORKBOOK_IMPORT_DEFAULT_PATH : trim(path);
    bool replace = false;
    if (!askLoadMode(replace)) {
        printInfo("Nothing was imported.");
        return;
    }
    LoadReport report;
    const OpResult result = service.importWorkbook(path, replace, report);
    if (!result.ok) {
        printError(result.message);   // unreadable file, no header, missing column: nothing was changed
        return;
    }
    printLoadReport("Imported " + path, report, MAX_WARNINGS_SHOWN);
    autosave(service);
}

// Copies a file byte for byte. Used to keep the original of a parcel file that had unreadable rows, because
// the next autosave rewrites the file without them. Returns false if the copy could not be made.
bool copyFile(const string& from, const string& to) {
    ifstream in(from.c_str(), ios::binary);
    ofstream out(to.c_str(), ios::binary);
    if (!in || !out) {
        return false;
    }
    out << in.rdbuf();
    out.flush();
    return static_cast<bool>(out) || in.peek() == EOF;   // an empty source copies as an empty file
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
    int loaded = 0;
    int skipped = 0;
    const OpResult directory = service.loadRecipients(RECIPIENT_FILE_PATH, loaded, skipped);
    if (!directory.ok) {
        printError(directory.message);
    } else if (!service.hasRecipientDirectory()) {
        printInfo(string("No recipient directory found (") + RECIPIENT_FILE_PATH +
                  "): recipients will only be checked for consistency.");
    } else {
        printInfo("Recipient directory loaded: " + to_string(loaded) + " recipients" +
                  (skipped > 0 ? ", " + to_string(skipped) + " rows skipped" : "") + ".");
    }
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

void runDataMenu(ParcelService& service) {
    while (true) {
        printHeader("DATA & TOOLS");
        cout << "1. Save now\n2. Reload from file\n3. Load sample data\n"
             << "4. Run self-tests\n5. Quick demo\n6. Import workbook CSV\n7. Recipient directory\n0. Back\n";
        int choice = 0;
        if (!readMenuChoice("Enter choice [0-7]: ", 0, 7, choice) || choice == 0) {
            return;
        }
        if (choice == 1) {
            saveNowFlow(service);
        } else if (choice == 2) {
            reloadFlow(service);
        } else if (choice == 3) {
            loadSampleFlow(service);
        } else if (choice == 4) {
            selfTestFlow();
        } else if (choice == 5) {
            runQuickDemo();
        } else if (choice == 6) {
            importFlow(service);
        } else {
            runRecipientMenu(service);
        }
    }
}

}  // namespace task1
