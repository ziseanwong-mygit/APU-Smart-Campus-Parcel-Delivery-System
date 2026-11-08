// Task1Demo.cpp
// Purpose: the quick demo (see Task1Demo.hpp). It talks to a local ParcelService exactly like the menus
// do, so every line it prints is real output of the real operations; only the typing is scripted.
#include "Task1Demo.hpp"

#include <iostream>

#include "InputHelper.hpp"
#include "ParcelDisplay.hpp"
#include "ParcelService.hpp"
using namespace std;

namespace task1 {

namespace {

struct DemoParcel {
    const char* recipientId;
    const char* name;
    const char* company;
    ParcelType type;
    const char* arrival;
};

const DemoParcel DEMO_PARCELS[] = {
    {"REC001", "Alicia Tan", "Campus Express", ParcelType::Standard, "2025-01-04 08:00"},
    {"REC002", "Daniel Lim", "Pos Laju", ParcelType::Fragile, "2025-01-04 08:30"},
    {"REC003", "Mei Wong", "J&T Express", ParcelType::Document, "2025-01-04 09:00"},
    {"REC004", "Jason Lee", "DHL eCommerce", ParcelType::Large, "2025-01-04 09:30"},
    {"REC005", "Nur Izzah", "Ninja Van", ParcelType::Standard, "2025-01-04 10:00"},
};
const int DEMO_COUNT = static_cast<int>(sizeof(DEMO_PARCELS) / sizeof(DEMO_PARCELS[0]));

void step(int number, const string& caption) {
    cout << "\n--- STEP " << number << ": " << caption << " ---\n";
}

void showResult(const OpResult& result) {
    if (result.ok) {
        printStatusChange(result.message);
    } else {
        printError(result.message);
    }
}

void registerStep(ParcelService& demo) {
    step(1, "Register 5 parcels (output O1: the registration record of the first one)");
    for (int i = 0; i < DEMO_COUNT; ++i) {
        NewParcelInput input;
        input.recipientId = DEMO_PARCELS[i].recipientId;
        input.recipientName = DEMO_PARCELS[i].name;
        input.deliveryCompany = DEMO_PARCELS[i].company;
        input.type = DEMO_PARCELS[i].type;
        input.arrivalDateTime = DEMO_PARCELS[i].arrival;
        const Parcel* created = nullptr;
        const OpResult result = demo.registerParcel(input, created);
        if (!result.ok) {
            printError(result.message);
        } else if (i == 0) {
            printRegistrationRecord(*created);
        } else {
            printOk("Registered " + created->parcelId + " for " + created->recipientName + " (" +
                    toDisplay(created->type) + ")");
        }
    }
}

// Steps 2-4: the intake queue is emptied in arrival order, then the heap gives the most urgent parcel.
void sortAndProcessSteps(ParcelService& demo, string& processedId) {
    step(2, "Sort all incoming parcels (linked queue, first in first out)");
    int routed = 0;
    int held = 0;
    const int sorted = demo.sortAllIncoming(routed, held);
    printOk("Sorted " + to_string(sorted) + " parcels; " + to_string(demo.pendingCount()) + " are now pending.");
    step(3, "List the pending parcels in priority order (output O2: binary heap)");
    printPendingList(demo.listPending());
    step(4, "Process the next parcel (output O3; output O4 shows the status change)");
    const Parcel* selected = nullptr;
    const OpResult result = demo.processNext(selected);
    if (result.ok) {
        printSelectedForProcessing(*selected);
        processedId = selected->parcelId;
    }
    showResult(result);
}

void finishSteps(ParcelService& demo, const string& processedId) {
    step(5, "Complete processing (a special-handling parcel needs a handling note)");
    showResult(demo.completeProcessing(processedId, "Handled with care"));
    step(6, "Mark the parcel as collected");
    showResult(demo.markCollected(processedId, "Collected at the counter"));
    step(7, "Report the next pending parcel as missing");
    const ParcelList pending = demo.listPending();
    if (pending.count > 0) {
        showResult(demo.reportMissing(pending.at(0)->parcelId, "Not found at the counter"));
    }
    step(8, "Try to process the collected parcel again (exception R5: already completed)");
    showResult(demo.completeProcessing(processedId, "Again"));
}

void recordsStep(ParcelService& demo) {
    step(9, "Show the completed-records history, newest first (output O5: linked stack)");
    ArchiveEntry* entries = nullptr;
    const int count = demo.getArchiveEntries(entries);
    if (count > 0) {
        printArchiveTable(entries, count);
    }
    delete[] entries;
    int counts[PARCEL_STATUS_COUNT];
    demo.statusCounts(counts);
    printStatusSummary(counts, demo.totalParcels());
}

}  // namespace

void runQuickDemo() {
    printHeader("QUICK DEMO");
    printInfo("The demo uses a temporary, empty set of data. Your saved parcels are not touched.");
    bool yes = false;
    if (!confirm("Run the demo now?", yes) || !yes) {
        printInfo("Demo cancelled.");
        return;
    }
    ParcelService demo;   // fresh and in memory only: nothing is loaded and nothing is saved
    string processedId;
    registerStep(demo);
    sortAndProcessSteps(demo, processedId);
    finishSteps(demo, processedId);
    recordsStep(demo);
    printOk("Demo finished. Your own data was not changed.");
}

}  // namespace task1
