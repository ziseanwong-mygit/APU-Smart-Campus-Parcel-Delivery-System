// ResourceManager.cpp
// Purpose: Task 3 business logic - registration, round-robin allocation, release, status updates
// and every exception case listed in the brief.
#include "ResourceManager.hpp"

#include <cctype>
#include <fstream>

namespace task3 {

// ======================================================================
// Small text helpers
// ======================================================================

string toUpperText(const string& text) {
    string result = text;
    for (char& c : result) {
        c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    }
    return result;
}

string trimText(const string& text) {
    int start = 0;
    int end = static_cast<int>(text.size()) - 1;
    while (start <= end && isspace(static_cast<unsigned char>(text[start]))) start++;
    while (end >= start && isspace(static_cast<unsigned char>(text[end]))) end--;
    return text.substr(start, end - start + 1);
}

bool isValidParcelId(const string& parcelId) {
    // Team format: 'P' + 4 digits, e.g. P1001.
    if (parcelId.size() != 5 || parcelId[0] != 'P') {
        return false;
    }
    for (size_t i = 1; i < parcelId.size(); i++) {
        if (!isdigit(static_cast<unsigned char>(parcelId[i]))) return false;
    }
    return true;
}

// Builds an ID like "CC01" from a prefix and a number.
static string makeId(const string& prefix, int number) {
    string digits = to_string(number);
    if (number < 10) digits = "0" + digits;
    return prefix + digits;
}

// ======================================================================
// Constructor
// ======================================================================

ResourceManager::ResourceManager() {
    for (int i = 0; i < RESOURCE_TYPE_COUNT; i++) {
        nextNumber[i] = 1;
    }
}

// ======================================================================
// 1. Register and maintain resources
// ======================================================================

OpResult ResourceManager::registerResource(ResourceType type, const string& location, const string& presetId) {
    // Boundary condition: the circular array has a fixed capacity.
    if (resources.isFull()) {
        return {false, "Cannot register: maximum of " + to_string(MAX_RESOURCES) +
                       " resources reached (circular queue is full)."};
    }

    string place = trimText(location);
    if (place.empty()) {
        if (type == ResourceType::DeliveryPersonnel) {
            place = "Mobile (campus-wide)";   // location only "where applicable"
        } else {
            return {false, "Location is required for a " + toText(type) + "."};
        }
    }

    // Auto-generate a unique ID such as CC01, CC02 ... Numbers are never reused,
    // and we still double-check so a duplicate ID can never be created.
    int typeIndex = static_cast<int>(type);
    string newId;
    if (!presetId.empty()) {
        // Loading saved data: keep the saved ID (never a duplicate) and keep the counter ahead of it.
        newId = presetId;
        if (findById(newId) != nullptr) {
            return {false, "Cannot register: Resource ID " + newId + " already exists."};
        }
        if (newId.size() > 2 && newId.compare(0, 2, idPrefix(type)) == 0) {
            int number = atoi(newId.c_str() + 2);
            if (number >= nextNumber[typeIndex]) nextNumber[typeIndex] = number + 1;
        }
    } else {
        newId = makeId(idPrefix(type), nextNumber[typeIndex]);
        while (findById(newId) != nullptr) {
            nextNumber[typeIndex]++;
            newId = makeId(idPrefix(type), nextNumber[typeIndex]);
        }
        nextNumber[typeIndex]++;
    }

    Resource newResource;
    newResource.resourceId = newId;
    newResource.type = type;
    newResource.location = place;
    newResource.status = ResourceStatus::Available;
    newResource.transactionsHandled = 0;

    resources.enqueue(newResource);   // new resource joins at the rear of the rotation
    return {true, "Registered " + newId + " (" + toText(type) + ") at " + place + "."};
}

OpResult ResourceManager::updateLocation(const string& resourceId, const string& newLocation) {
    Resource* resource = findById(resourceId);
    if (resource == nullptr) {
        return {false, "Invalid Resource ID: " + resourceId + " does not exist."};
    }
    string place = trimText(newLocation);
    if (place.empty()) {
        return {false, "Location cannot be empty."};
    }
    resource->location = place;
    return {true, resourceId + " location updated to " + place + "."};
}

OpResult ResourceManager::removeResource(const string& resourceId) {
    if (resources.isEmpty()) {
        return {false, "No resources registered."};
    }
    Resource* resource = findById(resourceId);
    if (resource == nullptr) {
        return {false, "Invalid Resource ID: " + resourceId + " does not exist."};
    }
    if (resource->status == ResourceStatus::Occupied) {
        return {false, "Cannot remove " + resourceId + ": it is handling parcel " +
                       resource->currentParcelId + ". Release it first."};
    }

    // Remove from a queue: take every item out once and put back all except the one to delete.
    // Order of the other resources stays the same.   O(n)
    int total = resources.size();
    for (int i = 0; i < total; i++) {
        Resource temp;
        resources.dequeue(temp);
        if (temp.resourceId != resourceId) {
            resources.enqueue(temp);
        }
    }
    return {true, "Resource " + resourceId + " removed."};
}

// ======================================================================
// 3. Assign a parcel or service request
// ======================================================================

#ifdef INTEGRATED_SYSTEM_BUILD
// Implemented in main.cpp: confirms with Task 1 (parcel) and Task 2 (request) that the job is real.
// Returns "" when the job is acceptable, otherwise the reason.
string externalJobCheck(const string& parcelId, const string& requestId);
#endif

OpResult ResourceManager::validateJob(const string& parcelId, const string& requestId) {
    if (parcelId.empty()) {
        return {false, "Parcel ID is required."};
    }
    if (!isValidParcelId(parcelId)) {
        return {false, "Invalid Parcel ID '" + parcelId + "'. Format: P + 4 digits, e.g. P1001."};
    }
#ifdef INTEGRATED_SYSTEM_BUILD
    {
        string why = externalJobCheck(parcelId, requestId);
        if (!why.empty()) {
            return {false, why};
        }
    }
#endif

    // Duplicate active assignment: the same parcel / request cannot be at two resources.
    Resource* holder = findByParcel(parcelId);
    if (holder != nullptr) {
        return {false, "Duplicate assignment: parcel " + parcelId + " is already being handled by " +
                       holder->resourceId + "."};
    }
    if (!requestId.empty()) {
        holder = findByRequest(requestId);
        if (holder != nullptr) {
            return {false, "Duplicate assignment: request " + requestId + " is already being handled by " +
                           holder->resourceId + "."};
        }
    }
    return {true, ""};
}

void ResourceManager::giveJob(Resource& resource, const string& parcelId, const string& requestId,
                              ServiceType service) {
    resource.status = ResourceStatus::Occupied;
    resource.currentParcelId = parcelId;
    resource.currentRequestId = requestId;
    resource.currentService = service;
    // The integrated system (main.cpp) logs the "Resource Assignment" activity and updates the request
    // and parcel when the Task 3 menu returns; this class only changes the resource.
}

OpResult ResourceManager::assignAutomatic(const string& parcelId, const string& requestId,
                                          ServiceType service) {
    OpResult check = validateJob(parcelId, requestId);
    if (!check.ok) {
        return check;
    }
    if (resources.isEmpty()) {
        return {false, "No resources registered. Please register a resource first."};
    }

    ResourceType needed = requiredResourceFor(service);
    bool suitableTypeExists = false;

    // ROUND-ROBIN: look at the front resource; if it cannot take the job, rotate it to the rear
    // and look at the next one. We check at most size() resources (one full circle).
    int total = resources.size();
    for (int i = 0; i < total; i++) {
        Resource* candidate = resources.peekFront();

        if (candidate->type == needed) {
            suitableTypeExists = true;
            if (candidate->status == ResourceStatus::Available) {
                giveJob(*candidate, parcelId, requestId, service);
                string chosenId = candidate->resourceId;
                string place = candidate->location;
                resources.rotate();   // chosen resource goes to the rear -> next job goes to someone else
                return {true, "Parcel " + parcelId + (requestId.empty() ? "" : " (request " + requestId + ")") +
                              " assigned to " + chosenId + " - " + toText(needed) + " at " + place + "."};
            }
        }
        resources.rotate();
    }
    // After a full circle with no success the queue is back in its original order.

    if (!suitableTypeExists) {
        return {false, "No suitable resource: no " + toText(needed) + " is registered for " +
                       toText(service) + "."};
    }
    if (countByStatus(ResourceStatus::Available) == 0) {
        return {false, "All resources are currently occupied or unavailable. Parcel " + parcelId +
                       " must wait - please try again after a resource is released."};
    }
    return {false, "No suitable resource available: every " + toText(needed) +
                   " is occupied or unavailable. Please try again later."};
}

OpResult ResourceManager::assignToChosen(const string& resourceId, const string& parcelId,
                                         const string& requestId, ServiceType service) {
    Resource* resource = findById(resourceId);
    if (resource == nullptr) {
        return {false, "Invalid Resource ID: " + resourceId + " does not exist."};
    }
    OpResult check = validateJob(parcelId, requestId);
    if (!check.ok) {
        return check;
    }
    // Selection of an unavailable resource.
    if (resource->status != ResourceStatus::Available) {
        return {false, "Cannot select " + resourceId + ": it is currently " + toText(resource->status) + "."};
    }
    // Allocation rule must still be followed.
    ResourceType needed = requiredResourceFor(service);
    if (resource->type != needed) {
        return {false, resourceId + " is a " + toText(resource->type) + ", but " + toText(service) +
                       " needs a " + toText(needed) + "."};
    }
    giveJob(*resource, parcelId, requestId, service);
    return {true, "Parcel " + parcelId + " assigned to " + resourceId + "."};
}

OpResult ResourceManager::releaseResource(const string& resourceId) {
    Resource* resource = findById(resourceId);
    if (resource == nullptr) {
        return {false, "Invalid Resource ID: " + resourceId + " does not exist."};
    }
    // Invalid release: there is nothing to release.
    if (resource->status != ResourceStatus::Occupied) {
        return {false, "Invalid release: " + resourceId + " is " + toText(resource->status) +
                       " and is not handling any parcel."};
    }
    string finishedParcel = resource->currentParcelId;
    resource->lastParcelId = resource->currentParcelId;     // remembered so other modules can see
    resource->lastRequestId = resource->currentRequestId;   // which job was just finished
    resource->transactionsHandled++;
    resource->status = ResourceStatus::Available;
    resource->currentParcelId = "";
    resource->currentRequestId = "";
    // The integrated system (main.cpp) completes the request in Task 2 when it sees this release.
    return {true, resourceId + " released. Parcel " + finishedParcel + " finished. " + resourceId +
                  " has now handled " + to_string(resource->transactionsHandled) + " transaction(s)."};
}

// ======================================================================
// 4. Update resource status
// ======================================================================

OpResult ResourceManager::updateStatus(const string& resourceId, ResourceStatus newStatus) {
    Resource* resource = findById(resourceId);
    if (resource == nullptr) {
        return {false, "Invalid Resource ID: " + resourceId + " does not exist."};
    }
    if (resource->status == newStatus) {
        return {false, resourceId + " is already " + toText(newStatus) + "."};
    }
    // Consistency rule: "Occupied" must always come with a parcel, so it is only set by assigning.
    if (newStatus == ResourceStatus::Occupied) {
        return {false, "To mark " + resourceId + " Occupied, assign a parcel to it (menu option 3 or 4)."};
    }
    // Occupied -> Available means the job is done, so treat it as a release.
    if (resource->status == ResourceStatus::Occupied && newStatus == ResourceStatus::Available) {
        return releaseResource(resourceId);
    }

    // Resource becomes unavailable DURING processing: move its parcel to another resource.
    if (resource->status == ResourceStatus::Occupied) {
        string parcelId = resource->currentParcelId;
        string requestId = resource->currentRequestId;
        ServiceType service = resource->currentService;

        resource->status = newStatus;
        resource->currentParcelId = "";
        resource->currentRequestId = "";

        string message = resourceId + " is now " + toText(newStatus) + ". ";
        OpResult reassign = assignAutomatic(parcelId, requestId, service);   // may rotate the queue
        if (reassign.ok) {
            message += "Its parcel was moved: " + reassign.message;
        } else {
            message += "WARNING: parcel " + parcelId + " could not be re-assigned (" + reassign.message +
                       ") Please assign it again later.";
        }
        return {true, message};
    }

    // Simple change between Available / Unavailable / Maintenance.
    string oldStatus = toText(resource->status);
    resource->status = newStatus;
    return {true, resourceId + " changed from " + oldStatus + " to " + toText(newStatus) + "."};
}

OpResult ResourceManager::restoreStatus(const string& resourceId, ResourceStatus expectedNow, ResourceStatus previous,
                                        const string& parcelId, const string& requestId, ServiceType service,
                                        bool apply) {
    Resource* resource = findById(resourceId);
    if (resource == nullptr) {
        return {false, "Invalid Resource ID: " + resourceId + " does not exist."};
    }
    if (resource->status != expectedNow) {
        return {false, resourceId + " is now " + toText(resource->status) + ", not " + toText(expectedNow) + "."};
    }
    if (expectedNow == previous) {
        return {true, ""};
    }
    bool leavingJob = expectedNow == ResourceStatus::Occupied;    // undoing an assignment
    bool enteringJob = previous == ResourceStatus::Occupied;      // undoing a release
    if ((leavingJob && previous != ResourceStatus::Available) ||
        (enteringJob && expectedNow != ResourceStatus::Available)) {
        return {false, "The change of " + resourceId + " from " + toText(previous) + " to " + toText(expectedNow) +
                       " moved a job to another resource and cannot be undone safely."};
    }
    if (enteringJob) {
        OpResult check = validateJob(parcelId, requestId);   // the job must not be handled elsewhere by now
        if (!check.ok) return check;
    }
    if (!apply) {
        return {true, ""};
    }
    if (leavingJob) {
        resource->status = ResourceStatus::Available;
        resource->currentParcelId = "";
        resource->currentRequestId = "";
    } else if (enteringJob) {
        resource->status = ResourceStatus::Occupied;
        resource->currentParcelId = parcelId;
        resource->currentRequestId = requestId;
        resource->currentService = service;
        if (resource->transactionsHandled > 0) resource->transactionsHandled--;
    } else {
        resource->status = previous;
    }
    return {true, resourceId + " restored to " + toText(previous) + "."};
}

// ======================================================================
// Search (linear search through the queue - O(n), n is at most MAX_RESOURCES)
// ======================================================================

Resource* ResourceManager::findById(const string& resourceId) {
    for (int i = 0; i < resources.size(); i++) {
        if (resources.at(i)->resourceId == resourceId) {
            return resources.at(i);
        }
    }
    return nullptr;
}

Resource* ResourceManager::findByParcel(const string& parcelId) {
    for (int i = 0; i < resources.size(); i++) {
        if (resources.at(i)->status == ResourceStatus::Occupied &&
            resources.at(i)->currentParcelId == parcelId) {
            return resources.at(i);
        }
    }
    return nullptr;
}

Resource* ResourceManager::findByRequest(const string& requestId) {
    for (int i = 0; i < resources.size(); i++) {
        if (resources.at(i)->status == ResourceStatus::Occupied &&
            resources.at(i)->currentRequestId == requestId) {
            return resources.at(i);
        }
    }
    return nullptr;
}

// ======================================================================
// Display helpers
// ======================================================================

const ResourceCircularQueue& ResourceManager::getQueue() const {
    return resources;
}

int ResourceManager::countByStatus(ResourceStatus status) const {
    int total = 0;
    for (int i = 0; i < resources.size(); i++) {
        if (resources.at(i)->status == status) {
            total++;
        }
    }
    return total;
}

OpResult ResourceManager::setTransactionsHandled(const string& resourceId, int count) {
    Resource* resource = findById(resourceId);
    if (resource == nullptr) {
        return {false, "Invalid Resource ID: " + resourceId + " does not exist."};
    }
    if (count < 0) {
        return {false, "Transaction count cannot be negative."};
    }
    resource->transactionsHandled = count;
    return {true, resourceId + " transaction count set to " + to_string(count) + "."};
}

// ======================================================================
// Resources.csv
// ======================================================================

namespace {

// Splits one CSV line into fields (supports "quoted, fields"). Returns the number of fields found (<= maxFields).
int splitCsvLine(const string& line, string fields[], int maxFields) {
    int count = 0;
    string current;
    bool quoted = false;
    for (size_t i = 0; i <= line.size(); i++) {
        char c = (i < line.size()) ? line[i] : ',';
        if (quoted) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') { current += '"'; i++; }
            else if (c == '"') quoted = false;
            else current += c;
        } else if (c == '"') {
            quoted = true;
        } else if (c == ',') {
            if (count < maxFields) fields[count] = current;
            count++;
            current.clear();
        } else if (c != '\r') {
            current += c;
        }
    }
    return count < maxFields ? count : maxFields;
}

string csvField(const string& text) {
    if (text.find_first_of(",\"") == string::npos) return text;
    string out = "\"";
    for (char c : text) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    return out + "\"";
}

bool parseResourceType(const string& text, ResourceType& out) {
    for (int i = 0; i < RESOURCE_TYPE_COUNT; i++) {
        if (trimText(text) == toText(static_cast<ResourceType>(i))) {
            out = static_cast<ResourceType>(i);
            return true;
        }
    }
    return false;
}

bool parseResourceStatus(const string& text, ResourceStatus& out) {
    for (int i = 0; i < 4; i++) {
        if (trimText(text) == toText(static_cast<ResourceStatus>(i))) {
            out = static_cast<ResourceStatus>(i);
            return true;
        }
    }
    return false;
}

ServiceType defaultServiceFor(ResourceType type) {
    switch (type) {
        case ResourceType::CollectionCounter:      return ServiceType::RecipientCollection;
        case ResourceType::DeliveryDesk:           return ServiceType::ReturnToSender;
        case ResourceType::SpecialHandlingCounter: return ServiceType::SpecialHandling;
        case ResourceType::DeliveryPersonnel:      return ServiceType::CampusDelivery;
    }
    return ServiceType::RecipientCollection;
}

}  // namespace

void ResourceManager::clearAll() {
    Resource ignored;
    while (resources.dequeue(ignored)) {
    }
    for (int i = 0; i < RESOURCE_TYPE_COUNT; i++) {
        nextNumber[i] = 1;
    }
}

OpResult ResourceManager::loadFromCSV(const string& path, ServiceLookup lookup) {
    ifstream file(path.c_str());
    if (!file) {
        return {true, "No resource file found (" + path + "): starting with no resources."};
    }
    clearAll();
    string line;
    string f[7];
    int loaded = 0;
    int skipped = 0;
    getline(file, line);   // header row
    while (getline(file, line)) {
        if (trimText(line).empty()) continue;
        if (splitCsvLine(line, f, 7) < 7) { skipped++; continue; }
        for (int i = 0; i < 7; i++) f[i] = trimText(f[i]);
        ResourceType type;
        ResourceStatus status;
        if (!parseResourceType(f[1], type) || !parseResourceStatus(f[3], status)) { skipped++; continue; }
        if (!registerResource(type, f[2], f[0]).ok) { skipped++; continue; }
        loaded++;
        if (status == ResourceStatus::Occupied && !f[4].empty()) {
            ServiceType service = lookup != nullptr ? lookup(f[5], type) : defaultServiceFor(type);
            if (!assignToChosen(f[0], f[4], f[5], service).ok) skipped++;
        } else if (status != ResourceStatus::Available && status != ResourceStatus::Occupied) {
            updateStatus(f[0], status);
        }
        setTransactionsHandled(f[0], atoi(f[6].c_str()));
    }
    string message = "Loaded " + to_string(loaded) + " resources from " + path + ".";
    if (skipped > 0) message += " " + to_string(skipped) + " row(s) skipped.";
    return {true, message};
}

OpResult ResourceManager::saveToCSV(const string& path) const {
    ofstream file(path.c_str());
    if (!file) {
        return {false, "Cannot write the resource file: " + path};
    }
    file << "ResourceID,ResourceType,Location,CurrentStatus,CurrentParcelID,CurrentRequestID,TransactionsHandled" << "\n";
    for (int i = 0; i < resources.size(); i++) {
        const Resource* r = resources.at(i);
        file << csvField(r->resourceId) << ',' << csvField(toText(r->type)) << ',' << csvField(r->location) << ','
             << toText(r->status) << ',' << csvField(r->currentParcelId) << ',' << csvField(r->currentRequestId) << ','
             << r->transactionsHandled << "\n";
    }
    file.flush();
    if (!file) {
        return {false, "Writing the resource file failed: " + path};
    }
    return {true, "Saved " + to_string(resources.size()) + " resources to " + path + "."};
}

OpResult ResourceManager::loadSampleResources() {
    // Sample data is only for an EMPTY system (e.g. running Task 3 on its own).
    // When the team dataset (Resources.csv) is already loaded, do nothing so the
    // real resources are not mixed with fake ones.
    if (!resources.isEmpty()) {
        return {false, "Resources are already loaded (" + to_string(resources.size()) +
                       "). Sample data can only be loaded into an empty system."};
    }

    struct Sample {
        ResourceType type;
        const char* location;
    };
    const Sample samples[] = {
        {ResourceType::CollectionCounter,      "Block A, Level 1"},
        {ResourceType::CollectionCounter,      "Block B, Level 1"},
        {ResourceType::CollectionCounter,      "Block E, Ground Floor"},
        {ResourceType::DeliveryDesk,           "Main Delivery Centre"},
        {ResourceType::SpecialHandlingCounter, "Main Delivery Centre, Room 2"},
        {ResourceType::DeliveryPersonnel,      ""},
        {ResourceType::DeliveryPersonnel,      ""},
    };
    int added = 0;
    for (const Sample& s : samples) {
        if (registerResource(s.type, s.location).ok) {
            added++;
        }
    }
    if (added == 0) {
        return {false, "No sample resources added (queue is full)."};
    }
    return {true, to_string(added) + " sample resource(s) loaded."};
}

}  // namespace task3
