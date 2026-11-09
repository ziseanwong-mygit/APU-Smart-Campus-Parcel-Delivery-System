#pragma once

#include <string>
using namespace std;

namespace task3 {

enum class ResourceType {
    CollectionCounter,
    DeliveryDesk,
    SpecialHandlingCounter,
    DeliveryPersonnel
};

enum class ResourceStatus {
    Available,
    Occupied,
    Unavailable,
    Maintenance
};

enum class ServiceType {
    RecipientCollection,
    CampusDelivery,
    SpecialHandling,
    ReturnToSender,
    Redelivery
};

constexpr int RESOURCE_TYPE_COUNT = 4;

struct Resource {
    string resourceId;
    ResourceType type = ResourceType::CollectionCounter;
    string location;
    ResourceStatus status = ResourceStatus::Available;
    string currentParcelId;
    string currentRequestId;
    ServiceType currentService = ServiceType::RecipientCollection;
    int transactionsHandled = 0;
    string lastParcelId;
    string lastRequestId;
};

string toText(ResourceType type);
string toText(ResourceStatus status);
string toText(ServiceType service);

string idPrefix(ResourceType type);

ResourceType requiredResourceFor(ServiceType service);

}
