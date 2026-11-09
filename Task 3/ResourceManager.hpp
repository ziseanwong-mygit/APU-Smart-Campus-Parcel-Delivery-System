// ResourceManager.hpp
// Purpose: all Task 3 business logic. Holds every resource inside ONE circular queue and
// allocates parcels / service requests to resources using round-robin.
// No console input/output here - the menu (Task3Menu) does that, so other modules can call
// these functions directly during integration.
#pragma once

#include <string>

#include "Resource.hpp"
#include "ResourceCircularQueue.hpp"
using namespace std;

namespace task3 {

// Result of an operation: ok == true on success, message explains what happened or why it failed.
struct OpResult {
    bool ok;
    string message;
};

class ResourceManager {
public:
    ResourceManager();

    // ---------- 1. Register and maintain resources ----------
    // Creates a new resource with an auto-generated unique ID (e.g. CC03).
    // 'presetId' is used when loading saved data (Resources.csv): the resource keeps its saved ID.
    OpResult registerResource(ResourceType type, const string& location, const string& presetId = "");
    // Changes the location of a resource.
    OpResult updateLocation(const string& resourceId, const string& newLocation);
    // Deletes a resource (not allowed while it is handling a parcel).
    OpResult removeResource(const string& resourceId);

    // ---------- 3. Assign a parcel or service request ----------
    // Round-robin: finds the NEXT available resource of the suitable type, starting from the front.
    OpResult assignAutomatic(const string& parcelId, const string& requestId, ServiceType service);
    // Staff picks the resource themselves.
    OpResult assignToChosen(const string& resourceId, const string& parcelId,
                            const string& requestId, ServiceType service);
    // The job is finished: resource becomes Available and its transaction count goes up.
    OpResult releaseResource(const string& resourceId);

    // ---------- 4. Update resource status ----------
    OpResult updateStatus(const string& resourceId, ResourceStatus newStatus);

    // ---------- Search ----------
    Resource* findById(const string& resourceId);
    Resource* findByParcel(const string& parcelId);
    Resource* findByRequest(const string& requestId);

    // ---------- Display helpers ----------
    const ResourceCircularQueue& getQueue() const;
    int countByStatus(ResourceStatus status) const;

    // Restores a resource's transaction count when loading saved data (e.g. Resources.csv).
    OpResult setTransactionsHandled(const string& resourceId, int count);

    // Adds a few ready-made resources for demonstration. Only works when no resources exist yet.
    OpResult loadSampleResources();

private:
    ResourceCircularQueue resources;          // THE data structure of Task 3
    int nextNumber[RESOURCE_TYPE_COUNT];      // next ID number per type (never reused)

    // Checks a new job: parcel ID format and duplicate active assignment.
    OpResult validateJob(const string& parcelId, const string& requestId);
    // Puts the job on the resource and marks it Occupied.
    void giveJob(Resource& resource, const string& parcelId, const string& requestId,
                 ServiceType service);
};

// Small helpers (also used by the menu).
string toUpperText(const string& text);
string trimText(const string& text);
// Parcel ID format agreed by the team: 'P' + 4 digits, e.g. P1001.
bool isValidParcelId(const string& parcelId);

}  // namespace task3
