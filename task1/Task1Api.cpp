// Task1Api.cpp
// Purpose: implements the public entry point and the small query API of the Task 1 module.
#include "Task1Api.hpp"

#include "Config.hpp"
#include "ParcelRules.hpp"
#include "ParcelService.hpp"
#include "ParcelSort.hpp"
#include "Sorting.hpp"
#include "Task1ApiInternal.hpp"
#include "Task1Menu.hpp"
#include "Task1MenuData.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

// The module's one ParcelService, created on first use (a function-local static, so there is no global
// to initialise before main). The data is loaded here quietly for the query functions; runTask1Module
// loads again with messages and then runs the menu on the same object.
ParcelService& service() {
    static ParcelService instance;
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        int recipients = 0;
        int skipped = 0;
        LoadReport report;
        instance.loadRecipients(RECIPIENT_FILE_PATH, recipients, skipped);
        instance.loadFromFile(dataFilePath(), true, report);   // a missing file simply means no parcels yet
    }
    return instance;
}

}  // namespace

bool parcelExistsIn(const ParcelService& service, const string& id) {
    return service.findById(normalizeParcelId(id)) != nullptr;
}

bool getParcelStatusIn(const ParcelService& service, const string& id, string& outStatus) {
    const Parcel* parcel = service.findById(normalizeParcelId(id));
    if (parcel == nullptr) {
        return false;
    }
    outStatus = toDisplay(parcel->status);
    return true;
}

bool getParcelSummaryIn(const ParcelService& service, const string& id, string& outLine) {
    const Parcel* parcel = service.findById(normalizeParcelId(id));
    if (parcel == nullptr) {
        return false;
    }
    outLine = parcel->parcelId + " | " + parcel->recipientName + " (" + parcel->recipientId + ") | " +
              toDisplay(parcel->type) + " | " + toDisplay(parcel->status) + " | " + toDisplay(parcel->route);
    return true;
}

int copyAllParcelsIn(const ParcelService& service, Parcel*& outArray) {
    outArray = nullptr;
    ParcelList all = service.listAll();
    if (all.count == 0) {
        return 0;
    }
    mergeSort(all.items, all.count, lessByArrival);   // a stable order for the caller (the registry has none)
    outArray = new Parcel[all.count];
    for (int i = 0; i < all.count; ++i) {
        outArray[i] = *all.at(i);   // a value copy: the caller owns it, the registry's parcel is untouched
    }
    return all.count;
}

bool getParcelCopyIn(const ParcelService& service, const string& id, Parcel& out) {
    const Parcel* parcel = service.findById(normalizeParcelId(id));
    if (parcel == nullptr) {
        return false;
    }
    out = *parcel;
    return true;
}

int runTask1Module() {
    runMainMenu(service());
    return 0;
}

bool parcelExists(const string& id) {
    return parcelExistsIn(service(), id);
}

bool getParcelStatus(const string& id, string& outStatus) {
    return getParcelStatusIn(service(), id, outStatus);
}

bool getParcelSummary(const string& id, string& outLine) {
    return getParcelSummaryIn(service(), id, outLine);
}

int copyAllParcels(Parcel*& outArray) {
    return copyAllParcelsIn(service(), outArray);
}

bool getParcelCopy(const string& id, Parcel& out) {
    return getParcelCopyIn(service(), id, out);
}

}  // namespace task1
