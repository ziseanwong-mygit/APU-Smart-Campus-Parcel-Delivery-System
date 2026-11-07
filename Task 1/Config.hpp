/**
* const vs constexpr
* const: value is constant, but may be initialized at runtime (e.g., from a function call)
* suitable for user inputs or values read from a file, and cannot be changed after initialization
* constexpr: value is constant and must be initialized at compile time (e.g., from a literal or a constexpr function)
* suitable for absolute fixed constants, which cannot be manipulated after compilation
*/

// Config.hpp
// Purpose: every tunable constant of the Task 1 module in one place (no magic numbers elsewhere).
#pragma once

#include <cstddef>

namespace task1 {

// ---- ID formats -------------------------------------------------------------
constexpr char PARCEL_ID_PREFIX = 'P';      // Parcel ID  = 'P' + 6 digits + 2 uppercase letters
constexpr char RECIPIENT_ID_PREFIX = 'R';   // Recipient ID = 'R' + 6 digits

// ---- Field length limits ----------------------------------------------------
constexpr int MIN_NAME_LEN = 2;
constexpr int MAX_NAME_LEN = 50;
constexpr int MIN_COMPANY_LEN = 2;
constexpr int MAX_COMPANY_LEN = 30;
constexpr int MAX_REMARKS_LEN = 80;

// ---- Data-structure tuning --------------------------------------------------
constexpr int HASH_INITIAL_BUCKETS = 31;        // starting size of the registry hash table
constexpr double HASH_MAX_LOAD = 0.75;          // rehash (grow) when size / buckets exceeds this
constexpr int RECENT_BUFFER_CAPACITY = 10;      // circular queue: "last N registrations"

// ---- Display ----------------------------------------------------------------
constexpr int PAGE_SIZE = 15;                   // rows per page in long listings

// ---- Data files (relative to the working directory = project folder in VS) ---
constexpr const char* DATA_FILE_PATH = "data/task1_parcels.csv";
constexpr const char* SAMPLE_FILE_PATH = "data/task1_sample_parcels.csv";

// ---- Known delivery companies (shown as a menu; "Other" is typed by staff) ---
constexpr const char* const KNOWN_COMPANIES[] = {
    "DHL", "SPX", "J&T Express", "FedEx", "Pos Laju", "Ninja Van", "Flash Express", "GDEX", "City-Link"
};

constexpr int KNOWN_COMPANY_COUNT =
    static_cast<int>(sizeof(KNOWN_COMPANIES) / sizeof(KNOWN_COMPANIES[0]));

}  // namespace task1
