// Task1MenuReports.hpp
// Purpose: menu 5 "Reports & records" (kept in its own file so the other menu files stay short).
#pragma once

#include "ParcelService.hpp"

namespace task1 {

// 5.1 pending parcels, 5.2 processed parcels, 5.3 completed-records history (filterable), 5.4 summary counts,
// 5.5 data-structure statistics. Returns when staff choose 0 (back) or the input ends. Only reads data.
void runReportsMenu(ParcelService& service);

}  // namespace task1
