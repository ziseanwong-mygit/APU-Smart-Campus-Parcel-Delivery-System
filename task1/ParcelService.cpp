// ParcelService.cpp
// Purpose: registration and the supporting operations of ParcelService (see ParcelService.hpp).
#include "ParcelService.hpp"

#include "Config.hpp"
#include "DateTimeUtil.hpp"
#include "StringUtil.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

// Adds one problem to the error text (one problem per line).
void appendError(string& errors, const OpResult& result) {
    if (result.ok) {
        return;
    }
    if (!errors.empty()) {
        errors += "\n";
    }
    errors += result.message;
}

// Checks every field and collects ALL problems, so staff see everything wrong in one go.
// A blank Parcel ID or arrival time is allowed: the service fills them in.
OpResult validateInput(const NewParcelInput& in) {
    string errors;
    if (!isBlank(in.parcelId)) {
        appendError(errors, validateParcelId(in.parcelId));
    }
    appendError(errors, validateRecipientId(in.recipientId));
    appendError(errors, validateRecipientName(in.recipientName));
    appendError(errors, validateCompany(in.deliveryCompany));
    if (!isBlank(in.arrivalDateTime)) {
        appendError(errors, validateArrival(in.arrivalDateTime));
    }
    return errors.empty() ? OpResult::success() : OpResult::fail(errors);
}

// Collects the parcels of `all` for which match(const Parcel&) is true into a new list of exactly the
// right size (count first, then fill). O(n).
template <typename Match>
ParcelList collectMatching(const ParcelList& all, Match match) {
    int matches = 0;
    for (int i = 0; i < all.count; ++i) {
        if (match(*all.at(i))) {
            ++matches;
        }
    }
    ParcelList result(matches);
    int next = 0;
    for (int i = 0; i < all.count; ++i) {
        if (match(*all.at(i))) {
            result.items[next++] = all.at(i);
        }
    }
    return result;
}

// Built-in sample data (development aid). Six recipients of the supplied directory, one of them (REC001)
// with three parcels; all five parcel types; arrival times over four days.
struct SampleParcel {
    const char* recipientId;
    const char* recipientName;
    const char* company;
    ParcelType type;
    const char* arrival;
};

const SampleParcel SAMPLES[] = {
    {"REC001", "Alicia Tan", "Campus Express", ParcelType::Standard, "2025-01-04T08:00:00Z"},
    {"REC002", "Daniel Lim", "Pos Laju", ParcelType::Fragile, "2025-01-04T08:30:00Z"},
    {"REC003", "Mei Wong", "J&T Express", ParcelType::Document, "2025-01-04T09:00:00Z"},
    {"REC004", "Jason Lee", "DHL eCommerce", ParcelType::Large, "2025-01-04T09:45:00Z"},
    {"REC005", "Nur Izzah", "Ninja Van", ParcelType::SpecialHandling, "2025-01-04T10:15:00Z"},
    {"REC006", "Ryan Chong", "City-Link Express", ParcelType::Standard, "2025-01-04T11:00:00Z"},
    {"REC001", "Alicia Tan", "Flash Express", ParcelType::Document, "2025-01-05T08:10:00Z"},
    {"REC002", "Daniel Lim", "GDEX", ParcelType::Standard, "2025-01-05T09:20:00Z"},
    {"REC003", "Mei Wong", "Best Express", ParcelType::Fragile, "2025-01-05T10:05:00Z"},
    {"REC004", "Jason Lee", "ABX Express", ParcelType::Standard, "2025-01-05T11:30:00Z"},
    {"REC005", "Nur Izzah", "SPX", ParcelType::Large, "2025-01-05T13:00:00Z"},
    {"REC006", "Ryan Chong", "Pos Laju", ParcelType::Document, "2025-01-05T14:40:00Z"},
    {"REC001", "Alicia Tan", "J&T Express", ParcelType::Fragile, "2025-01-06T08:00:00Z"},
    {"REC002", "Daniel Lim", "DHL eCommerce", ParcelType::SpecialHandling, "2025-01-06T09:10:00Z"},
    {"REC003", "Mei Wong", "Campus Express", ParcelType::Standard, "2025-01-06T10:50:00Z"},
    {"REC004", "Jason Lee", "Ninja Van", ParcelType::Document, "2025-01-06T12:25:00Z"},
    {"REC005", "Nur Izzah", "City-Link Express", ParcelType::Standard, "2025-01-07T08:45:00Z"},
    {"REC006", "Ryan Chong", "Flash Express", ParcelType::Large, "2025-01-07T09:35:00Z"},
    {"REC002", "Daniel Lim", "GDEX", ParcelType::Fragile, "2025-01-07T11:15:00Z"},
    {"REC003", "Mei Wong", "Best Express", ParcelType::Document, "2025-01-07T15:00:00Z"},
};
const int SAMPLE_COUNT = static_cast<int>(sizeof(SAMPLES) / sizeof(SAMPLES[0]));

}  // namespace

ParcelService::ParcelService()
    : m_registry(HASH_INITIAL_BUCKETS),
      m_processingQueue(&ParcelService::higherPriority),
      m_recentRegistrations(RECENT_BUFFER_CAPACITY),
      m_nextIdNumber(FIRST_GENERATED_PARCEL_NUMBER) {}

bool ParcelService::higherPriority(Parcel* const& a, Parcel* const& b) {
    // PLACEHOLDER (Phase 7): earlier arrival first, then the smaller ID so the order is total.
    const int byArrival = compareIso(a->arrivalDateTime, b->arrivalDateTime);
    return byArrival != 0 ? byArrival < 0 : a->parcelId < b->parcelId;
}

// ---------------------------------------------------------------- registration (R1, O1)
//
// registerParcel, step by step:
//   1. Validate every field and collect ALL errors (a blank ID or arrival time is allowed).
//   2. Clean the values: upper-case IDs, collapsed name and company, ISO arrival time.
//   3. Duplicate check: the registry must not already hold this Parcel ID.
//   4. Recipient check: against the recipient directory, or - with no directory - against parcels
//      already registered for the same Recipient ID.
//   5. Create the Parcel (status Received, route None) and insert it into the registry (the owner).
//   6. Append it to the intake queue and to the recent-registrations circular queue.
//   7. Return success; `created` points to the registry-owned parcel.
OpResult ParcelService::registerParcel(const NewParcelInput& in, const Parcel*& created) {
    created = nullptr;
    const OpResult valid = validateInput(in);                                    // 1
    if (!valid.ok) {
        return valid;
    }
    const string id = isBlank(in.parcelId) ? generateParcelId() : normalizeParcelId(in.parcelId);   // 2
    const string recipientId = normalizeRecipientId(in.recipientId);
    const string name = normalizeName(in.recipientName);
    if (m_registry.find(id) != nullptr) {                                        // 3
        return OpResult::fail("Parcel ID " + id + " is already registered");
    }
    const OpResult recipientOk = checkRecipient(recipientId, name);              // 4
    if (!recipientOk.ok) {
        return recipientOk;
    }
    const string now = nowUtcIso();
    Parcel* parcel = new Parcel();                                               // 5
    parcel->parcelId = id;
    parcel->recipientId = recipientId;
    const RecipientRecord* known = m_recipients.find(recipientId);
    parcel->recipientName = known != nullptr ? known->recipientName : name;      // directory spelling wins
    parcel->deliveryCompany = collapseSpaces(in.deliveryCompany);
    parcel->type = in.type;
    parcel->arrivalDateTime = now;
    if (!isBlank(in.arrivalDateTime)) {
        normalizeDateTimeInput(in.arrivalDateTime, parcel->arrivalDateTime);     // validated in step 1
    }
    parcel->lastUpdated = now;
    if (!m_registry.insert(parcel)) {
        delete parcel;   // cannot happen after step 3, but never leak
        return OpResult::fail("Parcel " + id + " could not be stored");
    }
    m_intakeQueue.enqueue(parcel);                                               // 6
    m_recentRegistrations.enqueueOverwrite(parcel);
    noteIdUsed(id);
    created = parcel;                                                            // 7
    return OpResult::success("Parcel " + id + " registered");
}

OpResult ParcelService::checkRecipient(const string& recipientId, const string& name) const {
    if (m_recipients.size() > 0) {
        const RecipientRecord* record = m_recipients.find(recipientId);
        if (record == nullptr) {
            return OpResult::fail("Recipient " + recipientId + " is not in the recipient directory");
        }
        if (!equalsIgnoreCase(record->recipientName, name)) {
            return OpResult::fail("Recipient " + recipientId + " is registered as '" + record->recipientName +
                                  "', not '" + name + "'");
        }
        return OpResult::success();
    }
    // No directory loaded: the next best check is consistency with parcels already registered.
    // This scans every parcel, O(n); acceptable because it only runs in this fallback case.
    const ParcelList all = m_registry.snapshot();
    for (int i = 0; i < all.count; ++i) {
        const Parcel* other = all.at(i);
        if (equalsIgnoreCase(other->recipientId, recipientId) && !equalsIgnoreCase(other->recipientName, name)) {
            return OpResult::fail("Recipient " + recipientId + " is already registered as '" +
                                  other->recipientName + "', not '" + name + "'");
        }
    }
    return OpResult::success();
}

// ---------------------------------------------------------------- IDs
string ParcelService::generateParcelId() {
    while (m_registry.find(formatParcelId(m_nextIdNumber)) != nullptr) {
        ++m_nextIdNumber;   // skip IDs that exist already (e.g. typed by hand)
    }
    return formatParcelId(m_nextIdNumber);
}

void ParcelService::noteIdUsed(const string& id) {
    // A team-style ID at or above the counter moves it past that number, so the next generated ID
    // is "highest team-style number + 1". Brief-style IDs (P000001AA) have no number and change nothing.
    long number = 0;
    if (extractParcelNumber(id, number) && number >= m_nextIdNumber) {
        m_nextIdNumber = number + 1;
    }
}

// ---------------------------------------------------------------- queries
const Parcel* ParcelService::findById(const string& id) const {
    return m_registry.find(id);
}

int ParcelService::totalParcels() const {
    return m_registry.size();
}

int ParcelService::intakeCount() const {
    return m_intakeQueue.size();
}

ParcelList ParcelService::listAll() const {
    return m_registry.snapshot();
}

ParcelList ParcelService::searchByRecipientId(const string& recipientId) const {
    const string wanted = trim(recipientId);
    return collectMatching(m_registry.snapshot(),
                           [&](const Parcel& p) { return equalsIgnoreCase(p.recipientId, wanted); });
}

ParcelList ParcelService::searchByNameContains(const string& text) const {
    const string wanted = trim(text);
    if (wanted.empty()) {
        return ParcelList(0);   // a blank text would match every name: treat it as "no search"
    }
    return collectMatching(m_registry.snapshot(),
                           [&](const Parcel& p) { return containsIgnoreCase(p.recipientName, wanted); });
}

ParcelList ParcelService::searchByCompany(const string& company) const {
    const string wanted = collapseSpaces(company);
    return collectMatching(m_registry.snapshot(),
                           [&](const Parcel& p) { return equalsIgnoreCase(p.deliveryCompany, wanted); });
}

ParcelList ParcelService::filterByStatus(ParcelStatus status) const {
    return collectMatching(m_registry.snapshot(), [&](const Parcel& p) { return p.status == status; });
}

ParcelList ParcelService::filterByType(ParcelType type) const {
    return collectMatching(m_registry.snapshot(), [&](const Parcel& p) { return p.type == type; });
}

ParcelList ParcelService::recentRegistrations() const {
    ParcelList list(m_recentRegistrations.size());
    for (int i = 0; i < list.count; ++i) {
        m_recentRegistrations.getAt(i, list.items[i]);
    }
    return list;
}

void ParcelService::purgeFromRecent(Parcel* p) {
    CircularQueue<Parcel*> kept(m_recentRegistrations.capacity());
    Parcel* item = nullptr;
    while (m_recentRegistrations.dequeue(item)) {
        if (item != p) {
            kept.enqueue(item);   // everything except p, in the original order
        }
    }
    while (kept.dequeue(item)) {
        m_recentRegistrations.enqueue(item);
    }
}

int ParcelService::loadBuiltInSamples() {
    int registered = 0;
    for (int i = 0; i < SAMPLE_COUNT; ++i) {
        NewParcelInput input;
        input.recipientId = SAMPLES[i].recipientId;
        input.recipientName = SAMPLES[i].recipientName;
        input.deliveryCompany = SAMPLES[i].company;
        input.type = SAMPLES[i].type;
        input.arrivalDateTime = SAMPLES[i].arrival;
        const Parcel* created = nullptr;
        if (registerParcel(input, created).ok) {
            ++registered;
        }
    }
    return registered;
}

// ---------------------------------------------------------------- recipient directory
OpResult ParcelService::loadRecipients(const string& path, int& loaded, int& skipped) {
    return m_recipients.loadFromCsv(path, loaded, skipped);
}

OpResult ParcelService::saveRecipients(const string& path) const {
    return m_recipients.saveToCsv(path);
}

bool ParcelService::hasRecipientDirectory() const {
    return m_recipients.size() > 0;
}

OpResult ParcelService::addRecipient(const RecipientRecord& record) {
    return m_recipients.add(record);
}

const RecipientRecord* ParcelService::findRecipient(const string& id) const {
    return m_recipients.find(id);
}

const RecipientDirectory& ParcelService::recipientDirectory() const {
    return m_recipients;
}

}  // namespace task1
