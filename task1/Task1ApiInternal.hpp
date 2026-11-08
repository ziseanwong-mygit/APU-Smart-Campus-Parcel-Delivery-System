// Task1ApiInternal.hpp
// Purpose: the same query functions as Task1Api.hpp but working on a ParcelService that the caller
// passes in. The public functions call these with the module's own service; the self-tests call them with
// a service they filled themselves, so the tests never depend on the real data file.
// Not part of the public interface.
#pragma once

#include <string>

#include "Parcel.hpp"
#include "ParcelService.hpp"

namespace task1 {

bool parcelExistsIn(const ParcelService& service, const std::string& id);
bool getParcelStatusIn(const ParcelService& service, const std::string& id, std::string& outStatus);
bool getParcelSummaryIn(const ParcelService& service, const std::string& id, std::string& outLine);
int copyAllParcelsIn(const ParcelService& service, Parcel*& outArray);
bool getParcelCopyIn(const ParcelService& service, const std::string& id, Parcel& out);

}  // namespace task1
