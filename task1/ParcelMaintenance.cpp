// ParcelMaintenance.cpp
// Purpose: the update-or-remove part of ParcelService (R4): editing parcel details, the status verbs
// (collect, return, cancel, report missing) and removing a record. Same class as ParcelService.cpp.
// The status verbs only decide whether the request makes sense; the change itself is made by
// transitionTo (ParcelProcessing.cpp), so no status is ever assigned here.
#include "ParcelService.hpp"

#include "DateTimeUtil.hpp"
#include "ParcelRules.hpp"
#include "StatusRules.hpp"
#include "StringUtil.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

// Checks every field the edit wants to change and collects ALL problems.
OpResult validateEdit(const ParcelEdit& edit) {
    string errors;
    if (edit.setName) {
        appendError(errors, validateRecipientName(edit.name));
    }
    if (edit.setRecipientId) {
        appendError(errors, validateRecipientId(edit.recipientId));
    }
    if (edit.setCompany) {
        appendError(errors, validateCompany(edit.company));
    }
    if (edit.setArrival) {
        appendError(errors, validateArrival(edit.arrival));
    }
    return errors.empty() ? OpResult::success() : OpResult::fail(errors);
}

// A copy of `parcel` with the requested (already validated) changes applied and cleaned.
// The original is not touched, so nothing is half-changed if a later check fails.
Parcel buildUpdated(const Parcel& parcel, const ParcelEdit& edit) {
    Parcel updated = parcel;
    if (edit.setName) {
        updated.recipientName = normalizeName(edit.name);
    }
    if (edit.setRecipientId) {
        updated.recipientId = normalizeRecipientId(edit.recipientId);
    }
    if (edit.setCompany) {
        updated.deliveryCompany = collapseSpaces(edit.company);
    }
    if (edit.setType) {
        updated.type = edit.type;
    }
    if (edit.setArrival) {
        normalizeDateTimeInput(edit.arrival, updated.arrivalDateTime);
    }
    return updated;
}

// The fields an edit may change. The ID, status, route and remarks are never copied here.
void copyEditableFields(Parcel& to, const Parcel& from) {
    to.recipientId = from.recipientId;
    to.recipientName = from.recipientName;
    to.deliveryCompany = from.deliveryCompany;
    to.type = from.type;
    to.arrivalDateTime = from.arrivalDateTime;
    to.lastUpdated = from.lastUpdated;
}

// Names of the fields that differ between two versions, e.g. "name, company" ("" if none differ).
string changedFields(const Parcel& before, const Parcel& after) {
    string names;
    const bool differs[] = {before.recipientName != after.recipientName, before.recipientId != after.recipientId,
                            before.deliveryCompany != after.deliveryCompany, before.type != after.type,
                            before.arrivalDateTime != after.arrivalDateTime};
    const char* const labels[] = {"name", "recipient ID", "company", "type", "arrival"};
    for (int i = 0; i < 5; ++i) {
        if (differs[i]) {
            names += (names.empty() ? "" : ", ");
            names += labels[i];
        }
    }
    return names;
}

}  // namespace

// ---------------------------------------------------------------- editing
OpResult ParcelService::updateParcelDetails(const string& parcelId, const ParcelEdit& edit) {
    Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    const ParcelStatus status = parcel->status;
    if (status != ParcelStatus::Received && status != ParcelStatus::Pending && status != ParcelStatus::OnHold) {
        return OpResult::fail("Parcel " + parcel->parcelId + " is " + toDisplay(status) +
                              "; details can only be edited while a parcel is Received, Pending or On Hold.");
    }
    const OpResult valid = validateEdit(edit);
    if (!valid.ok) {
        return valid;
    }
    Parcel updated = buildUpdated(*parcel, edit);
    if (edit.setName || edit.setRecipientId) {
        // Same recipient rules as registration, but the parcel being edited must not clash with itself.
        const OpResult recipientOk = checkRecipient(updated.recipientId, updated.recipientName, parcel);
        if (!recipientOk.ok) {
            return recipientOk;
        }
        const RecipientRecord* known = m_recipients.find(updated.recipientId);
        if (known != nullptr) {
            updated.recipientName = known->recipientName;   // the directory's spelling wins
        }
    }
    const string changed = changedFields(*parcel, updated);
    if (changed.empty()) {
        return OpResult::success("No changes: the new values are the same as the current ones.");
    }
    return applyEdit(*parcel, updated, changed);
}

OpResult ParcelService::applyEdit(Parcel& parcel, const Parcel& updated, const string& changed) {
    // A heap puts each element in its place when it is inserted, using its priority at that moment. A Pending
    // parcel's priority depends on its type and arrival time, so editing those IN PLACE would leave the parcel
    // in the wrong position and later extractions would come out in the wrong order. So the parcel is taken
    // out of the heap first and inserted again afterwards, which recomputes its position.
    const bool priorityChanges = parcel.status == ParcelStatus::Pending &&
                                 (updated.type != parcel.type || updated.arrivalDateTime != parcel.arrivalDateTime);
    // The route follows a new type only if it is the route the rules would have SUGGESTED for the old type
    // (a Standard parcel sent to collection becomes a Fragile one sent to special handling). A route that staff
    // chose themselves (e.g. a forced delivery, a return, a hold) is never changed by an edit.
    const bool routeFollowsType = updated.type != parcel.type && parcel.route != Route::None &&
                                  parcel.route == suggestRoute(parcel);
    const Parcel before = parcel;
    if (priorityChanges) {
        m_processingQueue.remove(&parcel);
    }
    copyEditableFields(parcel, updated);
    parcel.lastUpdated = nowUtcIso();
    if (routeFollowsType) {
        parcel.route = suggestRoute(parcel);
    }
    if (priorityChanges && !m_processingQueue.insert(&parcel)) {
        copyEditableFields(parcel, before);       // out of memory: undo the edit and put the parcel back
        parcel.route = before.route;
        m_processingQueue.insert(&parcel);
        return OpResult::fail("Parcel " + parcel.parcelId + " could not be edited (out of memory).");
    }
    return OpResult::success("Parcel " + parcel.parcelId + " updated (" + changed + ").");
}

// ---------------------------------------------------------------- status verbs
OpResult ParcelService::markCollected(const string& parcelId, const string& note) {
    Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    const ParcelStatus status = parcel->status;
    // A parcel that is already finished is left to transitionTo, which gives the "already ... (completed)" text.
    if (!isTerminal(status) && status != ParcelStatus::ReadyForCollection && status != ParcelStatus::OutForDelivery) {
        return OpResult::fail("Parcel " + parcel->parcelId + " is " + toDisplay(status) +
                              "; only a parcel that is Ready for Collection or Out for Delivery can be collected or delivered.");
    }
    const OpResult noteOk = validateRemarks(note);
    if (!noteOk.ok) {
        return noteOk;
    }
    return transitionTo(*parcel, ParcelStatus::Collected, trim(note));
}

OpResult ParcelService::markReturned(const string& parcelId, const string& reason) {
    Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    const OpResult reasonOk = validateReason(reason);
    if (!reasonOk.ok) {
        return reasonOk;
    }
    const OpResult result = transitionTo(*parcel, ParcelStatus::Returned, trim(reason));   // the table decides who may be returned
    if (result.ok) {
        parcel->route = Route::ReturnToSender;   // keep route and status consistent for reports and saved files
    }
    return result;
}

OpResult ParcelService::cancelParcel(const string& parcelId, const string& reason) {
    Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    const OpResult reasonOk = validateReason(reason);
    if (!reasonOk.ok) {
        return reasonOk;
    }
    return transitionTo(*parcel, ParcelStatus::Cancelled, trim(reason));   // leaves the queue or heap it was in
}

OpResult ParcelService::reportMissing(const string& parcelId, const string& note) {
    Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    const OpResult noteOk = validateNote(note);
    if (!noteOk.ok) {
        return noteOk;
    }
    return transitionTo(*parcel, ParcelStatus::Missing, trim(note));
}

// ---------------------------------------------------------------- removing a record
OpResult ParcelService::canRemove(const string& parcelId) const {
    const Parcel* parcel = findMutable(parcelId);
    if (parcel == nullptr) {
        return OpResult::fail(notFoundMessage(parcelId));
    }
    if (parcel->status != ParcelStatus::Received && parcel->status != ParcelStatus::Cancelled) {
        return OpResult::fail("Parcel " + parcel->parcelId + " is " + toDisplay(parcel->status) +
                              "; only Received (mistaken entry) or Cancelled records can be removed.");
    }
    return OpResult::success();
}

OpResult ParcelService::removeRecord(const string& parcelId) {
    const OpResult allowed = canRemove(parcelId);
    if (!allowed.ok) {
        return allowed;
    }
    Parcel* parcel = findMutable(parcelId);
    const string id = parcel->parcelId;   // the registry deletes the parcel, so keep the ID for the message
    if (parcel->status == ParcelStatus::Received) {
        m_intakeQueue.remove(parcel);
    } else {
        ++m_removedRecords;   // a Cancelled record keeps its archive entry (a copy), so the count must remember it
    }
    purgeFromRecent(parcel);  // the circular queue must not keep a dangling pointer
    m_registry.remove(id);
    return OpResult::success("Parcel " + id + " removed.");
}

}  // namespace task1
