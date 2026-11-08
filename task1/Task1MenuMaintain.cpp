// Task1MenuMaintain.cpp
// Purpose: menu 4 (edit details, collected/delivered, return, cancel, report missing, remove record)
// and the reports 5.2-5.4. The menu only asks and prints; every change is made by ParcelService.
// Each action: ask for the Parcel ID -> show the parcel -> ask for what is needed -> confirm destructive
// actions -> call the service -> print the result ("Parcel X: old -> new" for a status change).
#include "Task1MenuMaintain.hpp"

#include <iostream>

#include "InputHelper.hpp"
#include "ParcelDisplay.hpp"
#include "ParcelSort.hpp"
#include "StringUtil.hpp"
#include "Task1MenuData.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

// ---------------------------------------------------------------- helpers

// readValidated needs validators that accept a blank answer meaning "keep the current value".
OpResult optionalName(const string& value) {
    return isBlank(value) ? OpResult::success() : validateRecipientName(value);
}

OpResult optionalRecipientId(const string& value) {
    return isBlank(value) ? OpResult::success() : validateRecipientId(value);
}

OpResult optionalCompany(const string& value) {
    return isBlank(value) ? OpResult::success() : validateCompany(value);
}

OpResult optionalArrival(const string& value) {
    return isBlank(value) ? OpResult::success() : validateArrival(value);
}

// The O4 line for a status change, or the reason it was refused.
void reportStatusChange(const OpResult& result) {
    if (result.ok) {
        printStatusChange(result.message);
    } else {
        printError(result.message);
    }
}

// Asks for a Parcel ID, looks the parcel up and shows it. Returns nullptr (after a message) when staff
// cancel or the ID does not exist.
const Parcel* askExistingParcel(const ParcelService& service) {
    string id;
    if (!readValidated("Parcel ID (x = cancel): ", validateParcelId, id, true)) {
        return nullptr;
    }
    id = normalizeParcelId(id);
    const Parcel* parcel = service.findById(id);
    if (parcel == nullptr) {
        printInfo("No parcel found with ID " + id + ".");
        return nullptr;
    }
    printParcelDetail(*parcel);
    return parcel;
}

// Shared first part of collect / return / cancel / missing: the parcel, a text (reason or note) and, for a
// destructive action, a yes/no confirmation. Returns false if staff cancel (nothing has changed then).
bool askStatusChange(const ParcelService& service, const string& textPrompt,
                     OpResult (*validator)(const string&), const string& confirmVerb, string& id, string& text) {
    const Parcel* parcel = askExistingParcel(service);
    if (parcel == nullptr) {
        return false;
    }
    id = parcel->parcelId;
    const OpResult open = service.checkNotFinished(id);
    if (!open.ok) {
        printError(open.message);   // refuse BEFORE asking for a reason or a confirmation
        return false;
    }
    bool yes = true;
    if (!readValidated(textPrompt, validator, text, true) ||
        (!confirmVerb.empty() && (!confirm(confirmVerb + " " + id + "?", yes) || !yes))) {
        printInfo("Cancelled. Nothing was changed.");
        return false;
    }
    return true;
}

// ---------------------------------------------------------------- 4.1 edit details

// New parcel type for an edit; 0 keeps the current type. Returns false at the end of the input.
bool askNewType(int& choice) {
    for (int i = 0; i < PARCEL_TYPE_COUNT; ++i) {
        cout << "  " << (i + 1) << ". " << toDisplay(static_cast<ParcelType>(i)) << "\n";
    }
    cout << "  0. Keep the current type\n";
    return readMenuChoice("New parcel type [0-" + to_string(PARCEL_TYPE_COUNT) + "]: ", 0, PARCEL_TYPE_COUNT, choice);
}

void editFlow(ParcelService& service) {
    const Parcel* parcel = askExistingParcel(service);
    if (parcel == nullptr) {
        return;
    }
    const string id = parcel->parcelId;
    // An edit that changes nothing is a harmless test of whether this parcel may be edited at all, so a
    // finished parcel is refused BEFORE staff type five answers.
    const OpResult editable = service.updateParcelDetails(id, ParcelEdit());
    if (!editable.ok) {
        printError(editable.message);
        return;
    }
    string name;
    string recipientId;
    string company;
    string arrival;
    int typeChoice = 0;
    if (!readValidated("New recipient name (Enter = keep, x = cancel): ", optionalName, name, true) ||
        !readValidated("New recipient ID (Enter = keep, x = cancel): ", optionalRecipientId, recipientId, true) ||
        !readValidated("New delivery company (Enter = keep, x = cancel): ", optionalCompany, company, true) ||
        !askNewType(typeChoice) ||
        !readValidated("New arrival date/time (Enter = keep, x = cancel): ", optionalArrival, arrival, true)) {
        printInfo("Cancelled. Nothing was changed.");
        return;
    }
    ParcelEdit edit;
    edit.setName = !name.empty();
    edit.name = name;
    edit.setRecipientId = !recipientId.empty();
    edit.recipientId = recipientId;
    edit.setCompany = !company.empty();
    edit.company = company;
    edit.setType = typeChoice != 0;
    edit.type = static_cast<ParcelType>(typeChoice == 0 ? 0 : typeChoice - 1);
    edit.setArrival = !arrival.empty();
    edit.arrival = arrival;
    bool apply = false;
    if (!confirm("Apply these changes to " + id + "?", apply) || !apply) {
        printInfo("Cancelled. Nothing was changed.");
        return;
    }
    const OpResult result = service.updateParcelDetails(id, edit);
    if (result.ok) {
        printInfo(result.message);
    } else {
        printError(result.message);
    }
}

// ---------------------------------------------------------------- 4.2 - 4.6 status actions and removal
void collectFlow(ParcelService& service) {
    string id;
    string note;
    if (askStatusChange(service, "Collection / delivery note (Enter = none, x = cancel): ", validateRemarks, "", id, note)) {
        reportStatusChange(service.markCollected(id, note));
    }
}

void returnFlow(ParcelService& service) {
    string id;
    string reason;
    if (askStatusChange(service, "Reason for the return (x = cancel): ", validateReason, "", id, reason)) {
        reportStatusChange(service.markReturned(id, reason));
    }
}

void cancelFlow(ParcelService& service) {
    string id;
    string reason;
    if (askStatusChange(service, "Reason for the cancellation (x = cancel): ", validateReason, "Cancel parcel", id, reason)) {
        reportStatusChange(service.cancelParcel(id, reason));
    }
}

void missingFlow(ParcelService& service) {
    string id;
    string note;
    if (askStatusChange(service, "Note about the missing parcel (x = cancel): ", validateNote, "Report as missing", id, note)) {
        reportStatusChange(service.reportMissing(id, note));
    }
}

void removeFlow(ParcelService& service) {
    const Parcel* parcel = askExistingParcel(service);
    if (parcel == nullptr) {
        return;
    }
    const string id = parcel->parcelId;   // the parcel is deleted by the service, so keep the ID
    const OpResult allowed = service.canRemove(id);
    if (!allowed.ok) {
        printError(allowed.message);   // refuse BEFORE asking for a confirmation that could not be honoured
        return;
    }
    bool yes = false;
    if (!confirm("Permanently remove the record shown above? This cannot be undone", yes) || !yes) {
        printInfo("Cancelled. The record was not removed.");
        return;
    }
    const OpResult result = service.removeRecord(id);
    if (result.ok) {
        printInfo(result.message);
    } else {
        printError(result.message);
    }
}

// ---------------------------------------------------------------- reports
void processedReport(const ParcelService& service) {
    ParcelList processed = service.processedParcels();
    if (processed.count == 0) {
        printInfo("No parcels are waiting for hand-over (Ready for Collection / Out for Delivery).");
        return;
    }
    sortParcels(processed, SortKey::Arrival, true);
    printParcelTable(processed, 0, processed.count);
}

void recordsReport(ParcelService& service) {
    ArchiveEntry* entries = nullptr;
    const int count = service.getArchiveEntries(entries);
    if (count == 0) {
        printInfo("No parcel has been completed, returned, reported missing or cancelled yet.");
        return;
    }
    printArchiveTable(entries, count);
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
}

}  // namespace

void runMaintainMenu(ParcelService& service) {
    while (true) {
        printHeader("UPDATE / REMOVE PARCELS");
        cout << "1. Edit parcel details\n2. Mark collected / delivered\n3. Return to sender\n"
             << "4. Cancel a parcel\n5. Report a parcel missing\n6. Remove a record\n0. Back\n";
        int choice = 0;
        if (!readMenuChoice("Choice: ", 0, 6, choice) || choice == 0) {
            return;
        }
        if (service.totalParcels() == 0) {
            printInfo("No parcels have been registered yet.");   // R5: empty collection
            continue;
        }
        if (choice == 1) {
            editFlow(service);
        } else if (choice == 2) {
            collectFlow(service);
        } else if (choice == 3) {
            returnFlow(service);
        } else if (choice == 4) {
            cancelFlow(service);
        } else if (choice == 5) {
            missingFlow(service);
        } else {
            removeFlow(service);
        }
        autosave(service);   // every action above may have changed or removed a parcel
    }
}

void runReportsMenu(ParcelService& service) {
    while (true) {
        printHeader("REPORTS & RECORDS");
        cout << "1. Pending parcels (priority order)\n2. Processed parcels (ready / out for delivery)\n"
             << "3. Completed / returned / missing / cancelled records\n4. Summary counts by status\n"
             << "5. Data-structure statistics\n0. Back\n";
        int choice = 0;
        if (!readMenuChoice("Choice: ", 0, 5, choice) || choice == 0) {
            return;
        }
        if (choice == 2) {
            processedReport(service);
        } else if (choice == 3) {
            recordsReport(service);
        } else if (choice == 4) {
            summaryReport(service);
        } else {
            printInfo("Not implemented yet.");   // 5.1 and 5.5 come in Phase 11
        }
    }
}

}  // namespace task1
