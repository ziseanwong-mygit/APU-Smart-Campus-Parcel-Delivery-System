// Resource.cpp
// Purpose: enum -> text conversions and the allocation rule.
#include "Resource.hpp"

namespace task3 {

string toText(ResourceType type) {
    switch (type) {
        case ResourceType::CollectionCounter:      return "Collection Counter";
        case ResourceType::DeliveryDesk:           return "Delivery Desk";
        case ResourceType::SpecialHandlingCounter: return "Special-Handling Counter";
        case ResourceType::DeliveryPersonnel:      return "Delivery Personnel";
    }
    return "Unknown";
}

string toText(ResourceStatus status) {
    switch (status) {
        case ResourceStatus::Available:   return "Available";
        case ResourceStatus::Occupied:    return "Occupied";
        case ResourceStatus::Unavailable: return "Unavailable";
        case ResourceStatus::Maintenance: return "Maintenance";
    }
    return "Unknown";
}

string toText(ServiceType service) {
    switch (service) {
        case ServiceType::RecipientCollection: return "Recipient Collection";
        case ServiceType::CampusDelivery:      return "Campus Delivery";
        case ServiceType::SpecialHandling:     return "Special Handling";
        case ServiceType::ReturnToSender:      return "Return to Sender";
        case ServiceType::Redelivery:          return "Re-delivery";
    }
    return "Unknown";
}

string idPrefix(ResourceType type) {
    switch (type) {
        case ResourceType::CollectionCounter:      return "CC";
        case ResourceType::DeliveryDesk:           return "DD";
        case ResourceType::SpecialHandlingCounter: return "SH";
        case ResourceType::DeliveryPersonnel:      return "DP";
    }
    return "XX";
}

ResourceType requiredResourceFor(ServiceType service) {
    switch (service) {
        case ServiceType::RecipientCollection: return ResourceType::CollectionCounter;
        case ServiceType::CampusDelivery:      return ResourceType::DeliveryPersonnel;
        case ServiceType::Redelivery:          return ResourceType::DeliveryPersonnel;
        case ServiceType::SpecialHandling:     return ResourceType::SpecialHandlingCounter;
        case ServiceType::ReturnToSender:      return ResourceType::DeliveryDesk;
    }
    return ResourceType::CollectionCounter;
}

}  // namespace task3
