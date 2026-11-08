// Task1MenuReports.cpp
// Purpose: menu 5 "Reports & records" (output O2 pending list, O5 processed and completed records).
// The menu only asks and prints; the data comes from ParcelService.
#include "Task1MenuReports.hpp"

#include <iostream>

#include "InputHelper.hpp"
#include "ParcelDisplay.hpp"
#include "ParcelSort.hpp"
using namespace std;

namespace task1 {

namespace {

void pendingReport(const ParcelService& service) {
    const ParcelList pending = service.listPending();
    if (pending.count == 0) {
        printInfo("There are no pending parcels.");
        return;
    }
    printPendingList(pending);
}

void processedReport(const ParcelService& service) {
    ParcelList processed = service.processedParcels();
    if (processed.count == 0) {
        printInfo("No parcels are waiting for hand-over (Ready for Collection / Out for Delivery).");
        return;
    }
    sortParcels(processed, SortKey::Arrival, true);
    printParcelTable(processed, 0, processed.count);
}

// Which final status to show: all, or one of the four. Returns false if staff cancel.
bool askRecordFilter(bool& all, ParcelStatus& status) {
    cout << "  1. All\n  2. Collected\n  3. Returned\n  4. Missing\n  5. Cancelled\n  0. Cancel\n";
    int choice = 0;
    if (!readMenuChoice("Show which records [0-5]: ", 0, 5, choice) || choice == 0) {
        return false;
    }
    const ParcelStatus statuses[] = {ParcelStatus::Collected, ParcelStatus::Returned, ParcelStatus::Missing,
                                     ParcelStatus::Cancelled};
    all = (choice == 1);
    status = all ? ParcelStatus::Collected : statuses[choice - 2];
    return true;
}

void recordsReport(ParcelService& service) {
    ArchiveEntry* entries = nullptr;
    const int count = service.getArchiveEntries(entries);   // most recent first
    if (count == 0) {
        printInfo("No parcel has been completed, returned, reported missing or cancelled yet.");
        return;
    }
    bool all = true;
    ParcelStatus status = ParcelStatus::Collected;
    if (askRecordFilter(all, status)) {
        ArchiveEntry* shown = new ArchiveEntry[count];   // the entries to print, in the same order
        int shownCount = 0;
        for (int i = 0; i < count; ++i) {
            if (all || entries[i].finalStatus == status) {
                shown[shownCount++] = entries[i];
            }
        }
        if (shownCount == 0) {
            printEmptyResult("final status " + toDisplay(status));
        } else {
            printArchiveTable(shown, shownCount);
        }
        delete[] shown;
    }
    delete[] entries;   // getArchiveEntries hands the array to the caller
}

void summaryReport(const ParcelService& service) {
    if (service.totalParcels() == 0) {
        printInfo("No parcels have been registered yet.");
        return;
    }
    int counts[PARCEL_STATUS_COUNT];
    service.statusCounts(counts);
    printStatusSummary(counts, service.totalParcels());
    cout << "Queues: intake " << service.intakeCount() << " | pending " << service.pendingCount() << " | on hold "
         << service.onHoldCount() << " | archive " << service.archiveCount() << "\n";
}

}  // namespace

void runReportsMenu(ParcelService& service) {
    while (true) {
        printHeader("REPORTS & RECORDS");
        cout << "1. Pending parcels (priority order)\n2. Processed parcels (ready / out for delivery)\n"
             << "3. Completed / returned / missing / cancelled records\n4. Summary counts by status\n"
             << "5. Data-structure statistics\n0. Back\n";
        int choice = 0;
        if (!readMenuChoice("Enter choice [0-5]: ", 0, 5, choice) || choice == 0) {
            return;
        }
        if (choice == 1) {
            pendingReport(service);
        } else if (choice == 2) {
            processedReport(service);
        } else if (choice == 3) {
            recordsReport(service);
        } else if (choice == 4) {
            summaryReport(service);
        } else {
            printStructureStats(service.structureStats());
        }
    }
}

}  // namespace task1
