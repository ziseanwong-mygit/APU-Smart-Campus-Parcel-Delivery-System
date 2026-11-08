// ParcelPersistence.cpp
// Purpose: the save / load / import part of ParcelService (same class as ParcelService.cpp). The file
// formats are handled by ParcelStorage and ParcelImporter; this file decides which loaded parcels are
// accepted and rebuilds every data structure from the registry.
//
// Loading RESTORES a recorded state, so it does not call transitionTo (see the note in ParcelStorage.cpp).
// The structures are always rebuilt from the registry in one place (rebuildStructures), so a load and a
// merge end in exactly the same, consistent state:
//   Received parcels  -> intake queue, in arrival order (the queue is FIFO)
//   Pending parcels   -> priority heap (the heap orders itself)
//   final statuses    -> archive stack, oldest update first, so the newest ends on top
//   last N arrivals   -> recent-registrations circular queue
#include "ParcelService.hpp"

#include "Config.hpp"
#include "DateTimeUtil.hpp"
#include "ParcelImporter.hpp"
#include "ParcelRules.hpp"
#include "ParcelSort.hpp"
#include "Sorting.hpp"
#include "StatusRules.hpp"
#include "StringUtil.hpp"
using namespace std;

namespace task1 {

namespace {

// Archive order: oldest update first, then Parcel ID (a total order, so the rebuilt stack is the same
// every time).
bool lessByOldestUpdate(Parcel* const& a, Parcel* const& b) {
    const int byTime = compareIso(a->lastUpdated, b->lastUpdated);
    return byTime != 0 ? byTime < 0 : a->parcelId < b->parcelId;
}

// A Pending parcel must have a route that sorting could have given it; a Received parcel has no route yet.
// Anything else in a file is repaired and reported. Returns the warning text, or "" if nothing was wrong.
string repairRoute(Parcel& parcel) {
    if (parcel.status == ParcelStatus::Pending) {
        const Route r = parcel.route;
        if (r == Route::Collection || r == Route::Delivery || r == Route::SpecialHandling ||
            r == Route::ReturnToSender) {
            return "";
        }
        parcel.route = suggestRoute(parcel);
        return "Parcel " + parcel.parcelId + " is Pending with route " + toDisplay(r) + "; set to " +
               toDisplay(parcel.route);
    }
    if (parcel.status == ParcelStatus::Received && parcel.route != Route::None) {
        parcel.route = Route::None;
        return "Parcel " + parcel.parcelId + " is Received, so its route was cleared";
    }
    return "";
}

}  // namespace

struct ParcelService::LoadContext {
    ParcelService* service;
    bool clearFirst;   // true until the first row arrives: replace-mode loads clear the old data lazily
};

// ---------------------------------------------------------------- saving
OpResult ParcelService::saveToFile(const string& path) const {
    ParcelList all = m_registry.snapshot();
    mergeSort(all.items, all.count, lessByArrival);   // a stable, readable file order (oldest arrival first)
    return saveParcels(path, all);
}

// ---------------------------------------------------------------- loading and importing
bool ParcelService::acceptCallback(const Parcel& parcel, void* context, string& message) {
    LoadContext* load = static_cast<LoadContext*>(context);
    if (load->clearFirst) {
        // The file opened and has at least one valid row, so replacing the data is now safe.
        load->service->clearAllParcels();
        load->clearFirst = false;
    }
    return load->service->acceptLoaded(parcel, message);
}

bool ParcelService::acceptLoaded(const Parcel& parcel, string& message) {
    if (m_registry.find(parcel.parcelId) != nullptr) {
        message = "Parcel ID " + parcel.parcelId + " is already registered";
        return false;
    }
    const OpResult recipientOk = checkRecipient(parcel.recipientId, parcel.recipientName);
    if (!recipientOk.ok) {
        message = recipientOk.message;
        return false;
    }
    Parcel* stored = new Parcel(parcel);   // the registry takes ownership below
    const RecipientRecord* known = m_recipients.find(stored->recipientId);
    if (known != nullptr) {
        stored->recipientName = known->recipientName;   // the directory's spelling wins, as at registration
    }
    message = repairRoute(*stored);
    if (!m_registry.insert(stored)) {
        delete stored;   // cannot happen after the duplicate check, but never leak
        message = "Parcel " + parcel.parcelId + " could not be stored";
        return false;
    }
    noteIdUsed(stored->parcelId);   // keeps the ID counter ahead of every loaded P####
    return true;
}

void ParcelService::clearAllParcels() {
    // The structures only hold pointers, so they are emptied BEFORE the registry deletes the parcels.
    m_intakeQueue.clear();
    m_processingQueue.clear();
    m_archive.clear();
    m_recentRegistrations.clear();
    m_registry.clear();
    m_nextIdNumber = FIRST_GENERATED_PARCEL_NUMBER;
    m_removedRecords = 0;
}

OpResult ParcelService::rebuildStructures() {
    m_intakeQueue.clear();
    m_processingQueue.clear();
    m_archive.clear();
    m_recentRegistrations.clear();
    m_removedRecords = 0;   // deleted records are not remembered in a file, so the archive restarts from the parcels
    bool ok = true;
    int finalCount = 0;
    ParcelList all = m_registry.snapshot();
    mergeSort(all.items, all.count, lessByArrival);   // arrival, then ID: the same total order as intake
    for (int i = 0; i < all.count; ++i) {
        Parcel* p = all.at(i);
        m_recentRegistrations.enqueueOverwrite(p);   // overwrites the oldest, so the last N arrivals remain
        if (p->status == ParcelStatus::Received) {
            ok = m_intakeQueue.enqueue(p) && ok;
        } else if (p->status == ParcelStatus::Pending) {
            ok = m_processingQueue.insert(p) && ok;
        } else if (isTerminal(p->status)) {
            ++finalCount;
        }
    }
    ParcelList finished(finalCount);
    int next = 0;
    for (int i = 0; i < all.count; ++i) {
        if (isTerminal(all.at(i)->status)) {
            finished.items[next++] = all.at(i);
        }
    }
    mergeSort(finished.items, finished.count, lessByOldestUpdate);
    for (int i = 0; i < finished.count; ++i) {
        const Parcel* p = finished.at(i);
        ok = m_archive.push(ArchiveEntry{p->parcelId, p->status, p->lastUpdated, p->remarks}) && ok;
    }
    return ok ? OpResult::success() : OpResult::fail("Out of memory while rebuilding the queues.");
}

OpResult ParcelService::finishLoad(const OpResult& readResult, const LoadReport& report, LoadContext& context) {
    if (!readResult.ok) {
        return readResult;   // nothing was cleared unless a row had already been accepted
    }
    if (context.clearFirst && report.fileFound) {
        clearAllParcels();   // the file was readable but held no valid row: "replace" still means "start empty"
    }
    const OpResult rebuilt = rebuildStructures();
    return rebuilt.ok ? readResult : rebuilt;   // readResult may carry the "no file yet" message
}

OpResult ParcelService::loadFromFile(const string& path, bool replace, LoadReport& report) {
    LoadContext context = {this, replace};
    const OpResult read = loadParcels(path, &acceptCallback, &context, report);
    return finishLoad(read, report, context);
}

OpResult ParcelService::importWorkbook(const string& path, bool replace, LoadReport& report) {
    LoadContext context = {this, replace};
    const OpResult read = importWorkbookCsv(path, &acceptCallback, &context, report);
    return finishLoad(read, report, context);
}

}  // namespace task1
