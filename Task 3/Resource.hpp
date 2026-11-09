// Resource.hpp
// Purpose: the Task 3 data model - resource types, statuses, service types and the Resource record.
#pragma once

#include <string>
using namespace std;

namespace task3 {

// The four kinds of resource the campus delivery centre has.
enum class ResourceType {
    CollectionCounter,
    DeliveryDesk,
    SpecialHandlingCounter,
    DeliveryPersonnel
};

// What a resource is doing right now.
enum class ResourceStatus {
    Available,     // free, can take a parcel
    Occupied,      // busy handling a parcel / request
    Unavailable,   // e.g. staff on break, counter closed
    Maintenance    // e.g. counter machine broken
};

// The service a parcel / request needs (same list as Task 2).
enum class ServiceType {
    RecipientCollection,
    CampusDelivery,
    SpecialHandling,
    ReturnToSender,
    Redelivery
};

constexpr int RESOURCE_TYPE_COUNT = 4;

// One collection counter or delivery resource.
struct Resource {
    string resourceId;                                  // e.g. CC01, DP02 (unique)
    ResourceType type = ResourceType::CollectionCounter;
    string location;                                    // e.g. "Block A, Level 1"
    ResourceStatus status = ResourceStatus::Available;
    string currentParcelId;                             // "" when not handling anything
    string currentRequestId;                            // "" when there is no service request
    ServiceType currentService = ServiceType::RecipientCollection;
    int transactionsHandled = 0;                        // jobs finished by this resource
    string lastParcelId;                                // parcel of the most recently finished job
    string lastRequestId;                               // request of the most recently finished job
};

// Text shown on screen, e.g. "Collection Counter", "Maintenance".
string toText(ResourceType type);
string toText(ResourceStatus status);
string toText(ServiceType service);

// Two-letter ID prefix for each resource type: CC, DD, SH, DP.
string idPrefix(ResourceType type);

// ALLOCATION RULE: which resource type is suitable for each service.
//   Recipient Collection          -> Collection Counter
//   Campus Delivery / Re-delivery -> Delivery Personnel
//   Special Handling              -> Special-Handling Counter
//   Return to Sender              -> Delivery Desk
ResourceType requiredResourceFor(ServiceType service);

}  // namespace task3
