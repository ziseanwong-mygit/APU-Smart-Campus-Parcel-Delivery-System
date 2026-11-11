#pragma once

#include <string>

#include "Resource.hpp"
#include "ResourceCircularQueue.hpp"
using namespace std;

namespace task3 {

struct OpResult {
    bool ok;
    string message;
};

class ResourceManager {
public:
    ResourceManager();

    OpResult registerResource(ResourceType type, const string& location, const string& presetId = "");
    OpResult updateLocation(const string& resourceId, const string& newLocation);
    OpResult removeResource(const string& resourceId);

    OpResult assignAutomatic(const string& parcelId, const string& requestId, ServiceType service);
    OpResult assignToChosen(const string& resourceId, const string& parcelId,
                            const string& requestId, ServiceType service);
    OpResult releaseResource(const string& resourceId);

    OpResult updateStatus(const string& resourceId, ResourceStatus newStatus);

    OpResult restoreStatus(const string& resourceId, ResourceStatus expectedNow, ResourceStatus previous,
                           const string& parcelId, const string& requestId, ServiceType service, bool apply);

    Resource* findById(const string& resourceId);
    Resource* findByParcel(const string& parcelId);
    Resource* findByRequest(const string& requestId);

    const ResourceCircularQueue& getQueue() const;
    int countByStatus(ResourceStatus status) const;

    OpResult setTransactionsHandled(const string& resourceId, int count);

    typedef ServiceType (*ServiceLookup)(const string& requestId, ResourceType type);

    OpResult loadFromCSV(const string& path, ServiceLookup lookup = nullptr);
    OpResult saveToCSV(const string& path) const;
    void clearAll();

    OpResult loadSampleResources();

private:
    ResourceCircularQueue resources;
    int nextNumber[RESOURCE_TYPE_COUNT];

    OpResult validateJob(const string& parcelId, const string& requestId);
    void giveJob(Resource& resource, const string& parcelId, const string& requestId,
                 ServiceType service);
};

string toUpperText(const string& text);
string trimText(const string& text);
bool isValidParcelId(const string& parcelId);

}
