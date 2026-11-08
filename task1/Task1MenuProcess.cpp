// Task1MenuProcess.cpp
// Purpose: menu 3 "Sort & process incoming": sort the next or all incoming parcels, list the pending
// parcels in priority order, process the next one, complete processing, hold and release.
// The menu only asks and prints; every change is made by ParcelService (and every status change prints
// the "Parcel X: old -> new" line, output O4).
#include "Task1MenuProcess.hpp"

#include <iostream>

#include "InputHelper.hpp"
#include "ParcelDisplay.hpp"
#include "ParcelRules.hpp"
#include "StringUtil.hpp"
#include "Task1MenuData.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

// Prints the outcome of a service call: the O4 line on success, the reason on failure.
void report(const OpResult& result) {
    if (result.ok) {
        printStatusChange(result.message);
    } else {
        printError(result.message);
    }
}

bool askParcelId(string& id) {
    if (!readValidated("Parcel ID (x = cancel): ", validateParcelId, id, true)) {
        return false;
    }
    id = normalizeParcelId(id);
    return true;
}

// Menu choice 1..6 of "sort next" -> the route to apply (index = choice; Route::None = accept the suggestion).
const Route CHOICE_ROUTES[] = {Route::None, Route::None, Route::Collection, Route::Delivery,
                               Route::SpecialHandling, Route::ReturnToSender, Route::Hold};

void sortNextFlow(ParcelService& service) {
    const Parcel* front = nullptr;
    const OpResult peeked = service.peekNextIncoming(front);
    if (!peeked.ok) {
        printInfo(peeked.message);   // empty intake queue: R5 "processing an empty collection"
        return;
    }
    printSortProposal(*front, suggestRoute(*front));
    cout << "  1. Accept the suggested route\n  2. Collection\n  3. Delivery\n  4. Special handling\n"
         << "  5. Return to sender (reason needed)\n  6. Hold for investigation (reason needed)\n"
         << "  0. Skip (nothing changes)\n";
    int choice = 0;
    if (!readMenuChoice("Enter choice [0-6]: ", 0, 6, choice) || choice == 0) {
        printInfo("Skipped. The parcel stays at the front of the queue.");
        return;
    }
    string reason;
    if ((choice == 5 || choice == 6) && !readValidated("Reason (x = cancel): ", validateReason, reason, true)) {
        printInfo("Cancelled. The parcel stays at the front of the queue.");
        return;
    }
    report(service.sortNextIncoming(CHOICE_ROUTES[choice], reason));
}

void sortAllFlow(ParcelService& service) {
    if (service.intakeCount() == 0) {
        printInfo("No incoming parcels are waiting to be sorted.");
        return;
    }
    bool yes = false;
    if (!confirm("Sort all " + to_string(service.intakeCount()) + " incoming parcels with their suggested routes?", yes) ||
        !yes) {
        printInfo("Nothing was sorted.");
        return;
    }
    int routed = 0;
    int held = 0;
    const int sorted = service.sortAllIncoming(routed, held);
    printOk("Sorted " + to_string(sorted) + " parcels: " + to_string(routed) + " sent to the pending list, " +
              to_string(held) + " put on hold. Pending parcels now: " + to_string(service.pendingCount()) + ".");
}

void listPendingFlow(const ParcelService& service) {
    const ParcelList pending = service.listPending();
    if (pending.count == 0) {
        printInfo("There are no pending parcels.");
        return;
    }
    printPendingList(pending);
}

// Completes a Processing parcel. A special-handling parcel needs a handling note, so ask for it first.
void completeFlow(ParcelService& service, const string& id) {
    string note;
    const Parcel* parcel = service.findById(id);
    if (parcel != nullptr && parcel->status == ParcelStatus::Processing && parcel->route == Route::SpecialHandling &&
        !readValidated("Handling note (required, x = cancel): ", validateHandlingNote, note, true)) {
        printInfo("Cancelled. The parcel is still in Processing.");
        return;
    }
    report(service.completeProcessing(id, note));
}

void processNextFlow(ParcelService& service) {
    const Parcel* selected = nullptr;
    const OpResult result = service.processNext(selected);
    if (!result.ok) {
        printInfo(result.message);   // empty heap
        return;
    }
    printSelectedForProcessing(*selected);
    printStatusChange(result.message);
    bool completeNow = false;
    if (confirm("Complete processing now?", completeNow) && completeNow) {
        completeFlow(service, selected->parcelId);
    }
}

void completeByIdFlow(ParcelService& service) {
    string id;
    if (askParcelId(id)) {
        completeFlow(service, id);
    }
}

void holdReleaseFlow(ParcelService& service) {
    cout << "  1. Put a parcel on hold\n  2. Release a parcel from hold\n  0. Cancel\n";
    int choice = 0;
    string id;
    if (!readMenuChoice("Enter choice [0-2]: ", 0, 2, choice) || choice == 0 || !askParcelId(id)) {
        return;
    }
    if (choice == 2) {
        report(service.releaseHold(id));
        return;
    }
    const OpResult open = service.checkNotFinished(id);
    if (!open.ok) {
        printError(open.message);   // a finished or unknown parcel: no reason is asked for
        return;
    }
    string reason;
    if (readValidated("Reason (x = cancel): ", validateReason, reason, true)) {
        report(service.holdParcel(id, reason));
    }
}

}  // namespace

void runProcessMenu(ParcelService& service) {
    while (true) {
        printHeader("SORT & PROCESS INCOMING");
        cout << "1. Sort next incoming parcel\n2. Sort ALL incoming parcels (suggested routes)\n"
             << "3. List pending parcels (priority order)\n4. Process next parcel\n"
             << "5. Complete processing (by Parcel ID)\n6. Hold / release hold\n0. Back\n";
        int choice = 0;
        if (!readMenuChoice("Enter choice [0-6]: ", 0, 6, choice) || choice == 0) {
            return;
        }
        if (choice == 3) {
            listPendingFlow(service);   // only reads: nothing to save
            continue;
        }
        if (choice == 1) {
            sortNextFlow(service);
        } else if (choice == 2) {
            sortAllFlow(service);
        } else if (choice == 4) {
            processNextFlow(service);
        } else if (choice == 5) {
            completeByIdFlow(service);
        } else {
            holdReleaseFlow(service);
        }
        autosave(service);   // every other action may have changed a parcel
    }
}

}  // namespace task1
