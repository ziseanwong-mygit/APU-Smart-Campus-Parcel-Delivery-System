// Parcel.cpp
// Purpose: enum <-> text tables and the ParcelList holder. Each enum has two parallel arrays
// (display text, CSV token) indexed by the enum's integer value, so the order must match the enum.
#include "Parcel.hpp"

#include "StringUtil.hpp"
using namespace std;

namespace task1 {

namespace {

const char* const TYPE_DISPLAY[PARCEL_TYPE_COUNT] = {
    "Standard Parcel", "Large Parcel", "Fragile Parcel", "Document", "Special-Handling Parcel"
};

const char* const TYPE_TOKEN[PARCEL_TYPE_COUNT] = {
    "STANDARD", "LARGE", "FRAGILE", "DOCUMENT", "SPECIAL_HANDLING"
};

const char* const STATUS_DISPLAY[PARCEL_STATUS_COUNT] = {
    "Received", "Pending", "Processing", "Ready for Collection", "Out for Delivery", "Collected", "Returned", "Missing", "Cancelled", "On Hold"
};

const char* const STATUS_TOKEN[PARCEL_STATUS_COUNT] = {
    "RECEIVED", "PENDING", "PROCESSING", "READY_FOR_COLLECTION", "OUT_FOR_DELIVERY", "COLLECTED", "RETURNED", "MISSING", "CANCELLED", "ON_HOLD"
};

const char* const ROUTE_DISPLAY[ROUTE_COUNT] = {
    "None", "Collection", "Delivery", "Special Handling", "Return to Sender", "Hold"
};

const char* const ROUTE_TOKEN[ROUTE_COUNT] = {
    "NONE", "COLLECTION", "DELIVERY", "SPECIAL_HANDLING", "RETURN_TO_SENDER", "HOLD"
};

// Returns names[index] or "Unknown" when index is out of range (defensive; should not happen).
string nameAt(const char* const* names, int count, int index) {
    if (index < 0 || index >= count) {
        return "Unknown";
    }
    return names[index];
}

// Finds the position of 'token' in the table, ignoring case and surrounding spaces.
bool findToken(const char* const* tokens, int count, const string& token, int& index) {
    const string wanted = trim(token);
    for (int i = 0; i < count; ++i) {
        if (equalsIgnoreCase(wanted, tokens[i])) {
            index = i;
            return true;
        }
    }
    return false;
}

}  // namespace

string toDisplay(ParcelType t) { 
    return nameAt(TYPE_DISPLAY, PARCEL_TYPE_COUNT, static_cast<int>(t)); 
}
string toDisplay(ParcelStatus s) { 
    return nameAt(STATUS_DISPLAY, PARCEL_STATUS_COUNT, static_cast<int>(s)); 
}
string toDisplay(Route r) { 
    return nameAt(ROUTE_DISPLAY, ROUTE_COUNT, static_cast<int>(r)); 
}

string toToken(ParcelType t) { 
    return nameAt(TYPE_TOKEN, PARCEL_TYPE_COUNT, static_cast<int>(t)); 
}
string toToken(ParcelStatus s) { 
    return nameAt(STATUS_TOKEN, PARCEL_STATUS_COUNT, static_cast<int>(s)); 
}
string toToken(Route r) { 
    return nameAt(ROUTE_TOKEN, ROUTE_COUNT, static_cast<int>(r)); 
}

bool fromToken(const string& token, ParcelType& out) {
    int index = 0;
    if (!findToken(TYPE_TOKEN, PARCEL_TYPE_COUNT, token, index)) {
        return false;
    }
    out = static_cast<ParcelType>(index);
    return true;
}

bool fromToken(const string& token, ParcelStatus& out) {
    int index = 0;
    if (!findToken(STATUS_TOKEN, PARCEL_STATUS_COUNT, token, index)) {
        return false;
    }
    out = static_cast<ParcelStatus>(index);
    return true;
}

bool fromToken(const string& token, Route& out) {
    int index = 0;
    if (!findToken(ROUTE_TOKEN, ROUTE_COUNT, token, index)) {
        return false;
    }
    out = static_cast<Route>(index);
    return true;
}

ParcelList::ParcelList(int n) : items(nullptr), count(n > 0 ? n : 0) {
    if (count > 0) {
        items = new Parcel*[count]();   // () sets every pointer to nullptr
    }
}

ParcelList::~ParcelList() {
    delete[] items;   // frees the pointer array only; the Parcel objects are not ours
}

Parcel* ParcelList::at(int i) const {
    if (i < 0 || i >= count) {
        return nullptr;
    }
    return items[i];
}

}  // namespace task1
