// ParcelDisplay.hpp
// Purpose: ALL printing of parcels, tables and messages (ASCII only: tables use + - |). Functions here
// only read data and write to the console; they never change anything.
#pragma once

#include <string>

#include "Parcel.hpp"
#include "RecipientDirectory.hpp"
using namespace std;

namespace task1 {

// The boxed registration receipt (output O1): ID, recipient, company, type, arrival, status, time.
void printRegistrationRecord(const Parcel& parcel);

// Compact table of recent registrations. `recent` is oldest first (as the service returns it); the
// table shows the NEWEST first.
void printRecentRegistrations(const ParcelList& recent);

// Table of every recipient in the directory, and a detail view of one record.
void printRecipientTable(const RecipientDirectory& directory);
void printRecipientDetail(const RecipientRecord& record);

// One-line messages. printError puts "[ERROR] " in front of every line of a multi-line message.
void printError(const string& message);
void printInfo(const string& message);

}  // namespace task1
