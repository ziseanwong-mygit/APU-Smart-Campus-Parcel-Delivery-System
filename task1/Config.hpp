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
// Two styles are accepted (docs/DATASET_MAPPING.md section 2):
//   team style  : Parcel P1001 (P + 4-6 digits), Recipient REC001 (REC + 3-6 digits)
//   brief style : Parcel P000000AA (P + 6 digits + 2 letters), Recipient R000000 (R + 6 digits)
constexpr char PARCEL_ID_PREFIX = 'P';
constexpr char RECIPIENT_ID_PREFIX = 'R';                    // brief style
constexpr const char* RECIPIENT_ID_TEAM_PREFIX = "REC";      // team style
constexpr int TEAM_PARCEL_MIN_DIGITS = 4;
constexpr int TEAM_PARCEL_MAX_DIGITS = 6;
constexpr int TEAM_RECIPIENT_MIN_DIGITS = 3;
constexpr int TEAM_RECIPIENT_MAX_DIGITS = 6;
constexpr int BRIEF_ID_DIGITS = 6;                           // P000000AA and R000000
constexpr int BRIEF_PARCEL_LETTERS = 2;                      // the "AA" in P000000AA
constexpr int MIN_PARCEL_ID_DIGITS_GENERATED = 4;            // formatParcelId pads to P0007, never P7

// ---- Field length limits ----------------------------------------------------
constexpr int MIN_NAME_LEN = 2;
constexpr int MAX_NAME_LEN = 50;
constexpr int MIN_COMPANY_LEN = 2;
constexpr int MAX_COMPANY_LEN = 30;
constexpr int MAX_REMARKS_LEN = 80;
constexpr int MAX_ECHO_LEN = 40;   // longest piece of user input repeated back in a message (long input is cut with "...")

// ---- Data-structure tuning --------------------------------------------------
constexpr int HASH_INITIAL_BUCKETS = 31;        // starting size of the registry hash table
constexpr double HASH_MAX_LOAD = 0.75;          // rehash (grow) when size / buckets exceeds this
constexpr int RECENT_BUFFER_CAPACITY = 10;      // circular queue: "last N registrations"

// ---- Display ----------------------------------------------------------------
constexpr int PAGE_SIZE = 15;                   // rows per page in long listings

// ---- Data files (relative to the working directory = project folder in VS) ---
constexpr const char* DATA_FILE_PATH = "data/task1_parcels.csv";
constexpr const char* SAMPLE_FILE_PATH = "data/task1_sample_parcels.csv";
constexpr const char* RECIPIENT_FILE_PATH = "data/task1_recipients.csv";
constexpr const char* WORKBOOK_IMPORT_DEFAULT_PATH = "data/workbook_Parcels.csv";   // suggested in menu 6.6

// ---- Generated Parcel IDs --------------------------------------------------------
constexpr long FIRST_GENERATED_PARCEL_NUMBER = 1001;   // the first auto-generated ID is P1001

// ---- Known delivery companies (shown as a menu; "Other (type name)" is added by the menu) ---
// The 10 companies of the team reference workbook. Other names such as SPX are typed under "Other".
constexpr const char* const KNOWN_COMPANIES[] = {
    "Campus Express", "Pos Laju", "J&T Express", "DHL eCommerce", "Ninja Van",
    "City-Link Express", "Flash Express", "GDEX", "Best Express", "ABX Express"
};

constexpr int KNOWN_COMPANY_COUNT =
    static_cast<int>(sizeof(KNOWN_COMPANIES) / sizeof(KNOWN_COMPANIES[0]));

}  // namespace task1
