// ParcelProcessing.cpp
// Purpose: the sort-and-process part of ParcelService (R3): the single status-change method
// transitionTo, sorting incoming parcels, the priority heap, processing and completing parcels,
// holding, and the invariant self-check. Same class as ParcelService.cpp, split to keep files short.
//
// Structure rules (DESIGN.md section 6), kept by transitionTo and nothing else:
//   I2  status Received  <=> the parcel is in the intake queue
//   I3  status Pending   <=> the parcel is in the priority heap
//   I4  any other status <=> in neither
//   I5  entering a final status pushes one archive entry
#include "ParcelService.hpp"

#include "Config.hpp"
#include "DateTimeUtil.hpp"
#include "ParcelRules.hpp"
#include "StatusRules.hpp"
#include "StringUtil.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

// Adds `note` after the existing remarks ("old; note"). If the result would be longer than the limit, the
// old text is REPLACED by the note (cut to fit) rather than overflowing the field.
string appendRemark(const string& existing, const string& note) {
    if (note.empty()) {
        return existing;
    }
    const string combined = existing.empty() ? note : existing + "; " + note;
    if (static_cast<int>(combined.size()) <= MAX_REMARKS_LEN) {
        return combined;
    }
    return note.substr(0, MAX_REMARKS_LEN);
}

}  // namespace

string ParcelService::finishedMessage(const Parcel& parcel) {
    return "Parcel " + parcel.parcelId + " is already " + toDisplay(parcel.status) +
           " (completed); no further processing is possible.";
}

OpResult ParcelService::checkNotFinished(const string& parcelId) const {
    const Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    return isTerminal(parcel->status) ? OpResult::fail(finishedMessage(*parcel)) : OpResult::success();
}

string ParcelService::notFoundMessage(const string& parcelId) {
    return "No parcel found with ID " + truncate(normalizeParcelId(parcelId), MAX_ECHO_LEN) + ".";
}

Parcel* ParcelService::findMutable(const string& parcelId) const {
    return m_registry.find(normalizeParcelId(parcelId));
}

// ---------------------------------------------------------------- the single transition method
OpResult ParcelService::transitionTo(Parcel& parcel, ParcelStatus newStatus, const string& note,
                                     bool alreadyOutOfHeap) {
    const ParcelStatus oldStatus = parcel.status;
    // 1. A parcel in a final status can never change again ("processing an already completed parcel", R5).
    if (isTerminal(oldStatus)) {
        return OpResult::fail(finishedMessage(parcel));
    }
    // 2. The status table must allow the move.
    if (!isTransitionAllowed(oldStatus, newStatus)) {
        return OpResult::fail("Cannot change Parcel " + parcel.parcelId + " from " + toDisplay(oldStatus) +
                              " to " + toDisplay(newStatus) + ". Allowed: " + allowedTargetsText(oldStatus) + ".");
    }
    // 3. Leave the structure that holds the parcel in its old status.
    if (oldStatus == ParcelStatus::Received) {
        m_intakeQueue.remove(&parcel);       // O(1) when it is at the front, which is the normal case
    } else if (oldStatus == ParcelStatus::Pending && !alreadyOutOfHeap) {
        m_processingQueue.remove(&parcel);   // O(n) find + O(log n) repair
    }
    // 4. Update the record.
    const string oldRemarks = parcel.remarks;
    const string oldUpdated = parcel.lastUpdated;
    const string now = nowUtcIso();
    parcel.status = newStatus;
    parcel.lastUpdated = now;
    parcel.remarks = appendRemark(parcel.remarks, note);
    // 5. Enter the structure that holds the parcel in its new status.
    bool entered = true;
    if (newStatus == ParcelStatus::Received) {
        entered = m_intakeQueue.enqueue(&parcel);
    } else if (newStatus == ParcelStatus::Pending) {
        entered = m_processingQueue.insert(&parcel);
    }
    if (!entered) {
        // Only possible when memory runs out. Undo the record change and put the parcel back where it was
        // (best effort: a parcel that was in the middle of the intake queue rejoins at the back).
        parcel.status = oldStatus;
        parcel.lastUpdated = oldUpdated;
        parcel.remarks = oldRemarks;
        if (oldStatus == ParcelStatus::Received) {
            m_intakeQueue.enqueue(&parcel);
        } else if (oldStatus == ParcelStatus::Pending) {
            m_processingQueue.insert(&parcel);
        }
        return OpResult::fail("Parcel " + parcel.parcelId + " could not be changed (out of memory).");
    }
    // 6. A final status is recorded on the completed-records stack (a copy, never a pointer).
    if (isTerminal(newStatus)) {
        m_archive.push(ArchiveEntry{parcel.parcelId, newStatus, now, note});
    }
    // 7. This text is output O4.
    return OpResult::success("Parcel " + parcel.parcelId + ": " + toDisplay(oldStatus) + " -> " + toDisplay(newStatus));
}

// ---------------------------------------------------------------- used by the other modules
OpResult ParcelService::checkStatusChange(const string& parcelId, ParcelStatus newStatus) const {
    const Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    if (parcel->status == newStatus) {
        return OpResult::success();
    }
    if (isTerminal(parcel->status)) {
        return OpResult::fail(finishedMessage(*parcel));
    }
    if (isTransitionAllowed(parcel->status, newStatus)) {
        return OpResult::success();
    }
    if (isTransitionAllowed(parcel->status, ParcelStatus::Processing) &&
        isTransitionAllowed(ParcelStatus::Processing, newStatus)) {
        return OpResult::success();   // takes the Processing stop on the way
    }
    return OpResult::fail("Cannot change Parcel " + parcel->parcelId + " from " + toDisplay(parcel->status) +
                          " to " + toDisplay(newStatus) + ". Allowed: " + allowedTargetsText(parcel->status) + ".");
}

OpResult ParcelService::changeStatus(const string& parcelId, ParcelStatus newStatus, const string& note) {
    const OpResult allowed = checkStatusChange(parcelId, newStatus);
    if (!allowed.ok) {
        return allowed;
    }
    Parcel* parcel = findMutable(parcelId);
    if (parcel->status == newStatus) {
        return OpResult::success("Parcel " + parcel->parcelId + " is already " + toDisplay(newStatus));
    }
    if (!isTransitionAllowed(parcel->status, newStatus)) {
        const OpResult stop = transitionTo(*parcel, ParcelStatus::Processing, "");   // checked above
        if (!stop.ok) {
            return stop;
        }
    }
    const Route oldRoute = parcel->route;
    if (newStatus == ParcelStatus::Pending && (oldRoute == Route::None || oldRoute == Route::Hold)) {
        parcel->route = suggestRoute(*parcel);   // a Pending parcel must have a real route
    }
    const OpResult result = transitionTo(*parcel, newStatus, note);
    if (!result.ok) {
        parcel->route = oldRoute;
    }
    return result;
}

OpResult ParcelService::restoreStatus(const string& parcelId, ParcelStatus expectedNow, ParcelStatus previous,
                                      bool apply) {
    Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    if (parcel->status != expectedNow) {
        return OpResult::fail("Parcel " + parcel->parcelId + " is now " + toDisplay(parcel->status) + ", not " +
                              toDisplay(expectedNow) + ".");
    }
    if (!apply || previous == expectedNow) {
        return OpResult::success();
    }
    parcel->status = previous;
    parcel->lastUpdated = nowUtcIso();
    if (previous == ParcelStatus::Received) {
        parcel->route = Route::None;
    } else if (previous == ParcelStatus::Pending && (parcel->route == Route::None || parcel->route == Route::Hold)) {
        parcel->route = suggestRoute(*parcel);
    }
    const OpResult rebuilt = rebuildStructures();
    if (!rebuilt.ok) {
        return rebuilt;
    }
    return OpResult::success("Parcel " + parcel->parcelId + " restored to " + toDisplay(previous));
}

ParcelList ParcelService::allParcels() const {
    return m_registry.snapshot();
}

// ---------------------------------------------------------------- sorting incoming parcels
OpResult ParcelService::peekNextIncoming(const Parcel*& out) const {
    out = nullptr;
    Parcel* front = nullptr;
    if (!m_intakeQueue.peek(front)) {
        return OpResult::fail("No incoming parcels are waiting to be sorted.");
    }
    out = front;
    return OpResult::success();
}

OpResult ParcelService::sortNextIncoming(Route chosen, const string& reason) {
    Parcel* front = nullptr;
    if (!m_intakeQueue.peek(front)) {
        return OpResult::fail("No incoming parcels are waiting to be sorted.");
    }
    const Route route = (chosen == Route::None) ? suggestRoute(*front) : chosen;
    const bool needsReason = (route == Route::Hold || route == Route::ReturnToSender);
    if (needsReason) {
        const OpResult reasonOk = validateReason(reason);
        if (!reasonOk.ok) {
            return reasonOk;   // nothing has changed: the parcel stays at the front
        }
    }
    front->route = route;
    const ParcelStatus target = (route == Route::Hold) ? ParcelStatus::OnHold : ParcelStatus::Pending;
    const OpResult result = transitionTo(*front, target, needsReason ? trim(reason) : "");
    if (!result.ok) {
        front->route = Route::None;
    }
    return result;
}

int ParcelService::sortAllIncoming(int& routedCount, int& heldCount) {
    routedCount = 0;
    heldCount = 0;
    int sorted = 0;
    const Parcel* front = nullptr;
    // Always the FRONT parcel, so the intake queue is emptied in arrival order (FIFO).
    while (peekNextIncoming(front).ok && sortNextIncoming(Route::None, "").ok) {
        if (front->status == ParcelStatus::OnHold) {
            ++heldCount;
        } else {
            ++routedCount;
        }
        ++sorted;
    }
    return sorted;
}

// ---------------------------------------------------------------- pending list and processing
ParcelList ParcelService::listPending() const {
    int count = 0;
    Parcel** sorted = m_processingQueue.toSortedArray(count);   // a copy: the heap itself is not touched
    ParcelList list(count);
    for (int i = 0; i < count; ++i) {
        list.items[i] = sorted[i];
    }
    delete[] sorted;
    return list;
}

OpResult ParcelService::processNext(const Parcel*& selected) {
    selected = nullptr;
    Parcel* top = nullptr;
    if (!m_processingQueue.extractTop(top)) {
        return OpResult::fail("There are no pending parcels to process.");
    }
    // extractTop already took the parcel out of the heap, so transitionTo must not remove it again.
    const OpResult result = transitionTo(*top, ParcelStatus::Processing, "", true);
    if (!result.ok) {
        m_processingQueue.insert(top);   // cannot normally happen; keep the parcel pending if it does
        return result;
    }
    selected = top;
    return result;
}

OpResult ParcelService::completeProcessing(const string& parcelId, const string& handlingNote) {
    Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    const string name = "Parcel " + parcel->parcelId;
    if (isTerminal(parcel->status)) {
        return OpResult::fail(finishedMessage(*parcel));
    }
    if (parcel->status == ParcelStatus::ReadyForCollection || parcel->status == ParcelStatus::OutForDelivery) {
        return OpResult::fail(name + " is already " + toDisplay(parcel->status) + ": processing is complete.");
    }
    if (parcel->status != ParcelStatus::Processing) {
        string advice = "process it first";                       // Pending
        if (parcel->status == ParcelStatus::Received) {
            advice = "sort and process it first";
        } else if (parcel->status == ParcelStatus::OnHold) {
            advice = "release it from hold first";
        }
        return OpResult::fail(name + " is " + toDisplay(parcel->status) + ", not in Processing - " + advice + ".");
    }
    ParcelStatus target = ParcelStatus::ReadyForCollection;
    if (parcel->route == Route::Delivery) {
        target = ParcelStatus::OutForDelivery;
    } else if (parcel->route == Route::ReturnToSender) {
        target = ParcelStatus::Returned;
    } else if (parcel->route != Route::Collection && parcel->route != Route::SpecialHandling) {
        return OpResult::fail(name + " has no route to complete.");
    }
    const OpResult noteOk = (parcel->route == Route::SpecialHandling) ? validateHandlingNote(handlingNote)
                                                                      : validateRemarks(handlingNote);
    if (!noteOk.ok) {
        return noteOk;   // special-handling parcels need a note about how they were handled
    }
    return transitionTo(*parcel, target, trim(handlingNote));
}

// ---------------------------------------------------------------- hold and release
OpResult ParcelService::holdParcel(const string& parcelId, const string& reason) {
    Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    if (parcel->status != ParcelStatus::Pending && parcel->status != ParcelStatus::Processing) {
        return OpResult::fail("Parcel " + parcel->parcelId + " is " + toDisplay(parcel->status) +
                              "; only Pending or Processing parcels can be put on hold (a Received parcel "
                              "is held while it is being sorted).");
    }
    const OpResult reasonOk = validateReason(reason);
    if (!reasonOk.ok) {
        return reasonOk;
    }
    const Route oldRoute = parcel->route;
    if (oldRoute != Route::ReturnToSender) {
        parcel->route = Route::Hold;   // a staff-chosen return to sender is kept so release can restore it
    }
    const OpResult result = transitionTo(*parcel, ParcelStatus::OnHold, trim(reason));
    if (!result.ok) {
        parcel->route = oldRoute;
    }
    return result;
}

OpResult ParcelService::releaseHold(const string& parcelId) {
    Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    if (parcel->status != ParcelStatus::OnHold) {
        return OpResult::fail("Parcel " + parcel->parcelId + " is " + toDisplay(parcel->status) + ", not On Hold.");
    }
    const Route oldRoute = parcel->route;
    if (oldRoute != Route::ReturnToSender) {
        parcel->route = suggestRoute(*parcel);   // the Hold route ends here; the parcel is sorted again
    }
    const OpResult result = transitionTo(*parcel, ParcelStatus::Pending, "");
    if (!result.ok) {
        parcel->route = oldRoute;
    }
    return result;
}

// ---------------------------------------------------------------- counts and the self-check
int ParcelService::pendingCount() const {
    return m_processingQueue.size();
}

int ParcelService::onHoldCount() const {
    return filterByStatus(ParcelStatus::OnHold).count;
}

int ParcelService::archiveCount() const {
    return m_archive.size();
}

}  // namespace task1
