#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <ctime>
#include <iomanip>
#include <cstdlib>
#include <limits>

using namespace std;

// INTEGRATED SYSTEM: Task 1 owns parcels, Task 2 requests and Task 3 resources. When externalOwners is true
// (main.cpp sets it) this module no longer writes Parcels.csv, ServiceRequests.csv or Resources.csv - it only keeps
// ParcelActivities.csv - and a manual "record activity" changes the records through their owners.
bool externalOwners = false;
#ifdef INTEGRATED_SYSTEM_BUILD
// Implemented in main.cpp. Applies the three status changes through the owning modules (an empty request /
// resource ID or status means "no change there"). Returns false with the reason when an owner refuses;
// then nothing has been changed.
bool ownerApplyChanges(const string& parcelID, const string& newParcelStatus,
                       const string& requestID, const string& newRequestStatus,
                       const string& resourceID, const string& newResourceStatus,
                       const string& resolutionReason, string& message);
// Implemented in main.cpp. Puts the three records back to their previous statuses through the owners.
// An empty ID or status means "not part of this activity". Returns false with the reason when an owner
// cannot restore its record safely; then nothing has been changed.
bool ownerRestoreChanges(const string& parcelID, const string& newParcelStatus, const string& previousParcelStatus,
                         const string& requestID, const string& newRequestStatus, const string& previousRequestStatus,
                         const string& resourceID, const string& newResourceStatus, const string& previousResourceStatus,
                         string& message);
#endif

// SECTION 1: RECORD STRUCTURES (DATA NODES)
// Define four core dynamic structs representing the entity records. 
// Each struct contains pointers to the next node (*next) to construct a custom 
// singly linked list, deliberately avoiding STL containers to manage memory manually.

// Struct to store Parcel specific records.
struct Parcel {
    string parcelID;          
    string recipientID;     
    string recipientName;   
    string deliveryCompany;   
    string parcelType;       
    string arrivalDateTime;   
    string parcelStatus;      
    string route;             // Task 1's routing column (Task 4 only carries it)
    string lastUpdated;       // Task 1's last-update column (Task 4 only carries it)
    string remarks;           // optional note (Task 1 owns parcels; same field as Task 1's remarks)
    Parcel* next;            
};

// Struct for service requests linked to incoming parcels.
struct ServiceRequest {
    string requestID;         
    string parcelID;          
    string recipientID;      
    string recipientName;     
    string serviceType;       
    string requestDateTime;   
    string requestStatus;  
    string requestDetails;    
    string createdByStaffID;  
    ServiceRequest* next;     
};

// Struct for hardware assets (e.g., Lockers, Delivery Trolleys, Drones).
struct Resource {
    string resourceID;         
    string resourceType;      
    string location;         
    string currentStatus;      
    string currentParcelID;    
    string currentRequestID;   
    string transactionsHandled;
    Resource* next;            
};

// Main operational audit log entry (Activity Record).
struct Activity {
    string activityID;          
    string parcelID;            
    string requestID;            
    string resourceID;         
    string activityType;         
    string dateTime;             
    string staffUserID;        
    string previousParcelStatus; 
    string newParcelStatus;     
    string previousRequestStatus;
    string newRequestStatus;     
    string previousResourceStatus;
    string newResourceStatus;    
    string reversalOfActivityID; 
    string description;        
    bool reversible;             
    bool reversed;              
    Activity* next;              
};

// SECTION 2: MANUAL STACK IMPLEMENTATION (LIFO Dynamic Structure)
// To meet the system requirement of strict latest-first Undo/Reversal, we built a 
// custom ActivityStack class from scratch using linked stack nodes. It follows the 
// Last-In, First-Out (LIFO) model, to push new actions and peek at top 
// nodes without STL libraries.

struct StackNode {
    Activity* activity;       // Pointer to the targeted Activity record
    StackNode* next;          // Pointer to the node underneath in the stack
};

class ActivityStack {
private:
    StackNode* topNode;       // Head of stack (points to the latest pushed activity)

public:
    ActivityStack() : topNode(NULL) {}

    // Destructor dynamically frees all stack nodes to avoid memory leaks
    ~ActivityStack() {
        while (!isEmpty()) pop();
    }

    // Returns true if no activities exist on the stack
    bool isEmpty() const {
        return topNode == NULL;
    }

    // Pushes a new Activity pointer onto top of stack
    void push(Activity* a) {
        StackNode* node = new StackNode;
        node->activity = a;
        node->next = topNode;
        topNode = node;
    }

    // Inspects the most recent activity on top without removing it
    Activity* peek() const {
        if (topNode == NULL) return NULL;
        return topNode->activity;
    }

    // Removes top item from stack after undo completion
    void pop() {
        if (topNode == NULL) return;
        StackNode* oldTop = topNode;
        topNode = topNode->next;
        delete oldTop;
    }
};

// SECTION 3: GLOBAL HEAD POINTERS & STATE VARIABLES
// Maintain global pointers to the head of each linked list. Additionally, store 
// 'activityTail' to achieve O(1) constant time insertion at the end of the activity history list.

Parcel* parcelHead = NULL;
ServiceRequest* requestHead = NULL;
Resource* resourceHead = NULL;
Activity* activityHead = NULL;
Activity* activityTail = NULL; // Tail pointer for fast O(1) appends

ActivityStack undoStack;       // Global undo stack instance
int nextActivityNumber = 5000; // Counter sequence variable generating unique ACT IDs

// SECTION 4: CSV HELPERS & STRING PARSING UTILITIES
// CSV data can contain commas inside quotes or double-quote characters,  
// wrote specialized parsing functions (csvEscape, parseCSVLine) to safely ingest and export 
// data without breaking dataset integrity.

// Handles commas inside quoted CSV cells and escaped double quotes
string csvEscape(const string& value) {
    bool quote = value.find(',') != string::npos ||
                 value.find('"') != string::npos ||
                 value.find('\n') != string::npos ||
                 value.find('\r') != string::npos;
    if (!quote) return value;

    string result = "\"";
    for (size_t i = 0; i < value.length(); ++i) {
        if (value[i] == '"') result += "\"\"";
        else result += value[i];
    }
    result += "\"";
    return result;
}

// Custom CSV line parser honoring quoted fields
void parseCSVLine(const string& line, string fields[], int maxFields, int& count) {
    count = 0;
    string field;
    bool insideQuotes = false;

    for (size_t i = 0; i < line.length(); ++i) {
        char ch = line[i];

        if (ch == '"') {
            if (insideQuotes && i + 1 < line.length() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                insideQuotes = !insideQuotes;
            }
        } else if (ch == ',' && !insideQuotes) {
            if (count < maxFields) fields[count++] = field;
            field.clear();
        } else {
            field += ch;
        }
    }

    if (count < maxFields) fields[count++] = field;
}

// Trimming helper: strips whitespace and trailing carriage returns
string trim(const string& value) {
    size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

// Converts string representation to boolean
bool isYes(const string& value) {
    return value == "Yes" || value == "yes" || value == "Y" || value == "y";
}

// Returns formatted timestamp string (YYYY-MM-DD HH:MM:SS) for system activity creation
string currentDateTime() {
    time_t now = time(NULL);
    tm* local = localtime(&now);
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", local);
    return string(buffer);
}

// Auto-generates unique sequential Activity ID (ACT5000, ACT5001...)
string makeActivityID() {
    ostringstream out;
    out << "ACT" << nextActivityNumber++;
    return out.str();
}

// SECTION 5: LOOKUP & VALIDATION UTILITIES

// Perform key lookup across our dynamic linked lists. We also enforce 
// strict status validation functions to guarantee that user updates match business domain rules.

// Linear search for Parcel by ID
Parcel* findParcel(const string& id) {
    Parcel* p = parcelHead;
    while (p != NULL) {
        if (p->parcelID == id) return p;
        p = p->next;
    }
    return NULL;
}

// Linear search for Service Request by ID
ServiceRequest* findRequest(const string& id) {
    ServiceRequest* r = requestHead;
    while (r != NULL) {
        if (r->requestID == id) return r;
        r = r->next;
    }
    return NULL;
}

// Linear search for Resource by ID
Resource* findResource(const string& id) {
    Resource* r = resourceHead;
    while (r != NULL) {
        if (r->resourceID == id) return r;
        r = r->next;
    }
    return NULL;
}

// Linear search for Activity by ID
Activity* findActivity(const string& id) {
    Activity* a = activityHead;
    while (a != NULL) {
        if (a->activityID == id) return a;
        a = a->next;
    }
    return NULL;
}

// Validates allowable status domains
bool validParcelStatus(const string& s) {
    return s == "Received" || s == "Pending" || s == "Processing" ||
           s == "Ready for Collection" || s == "Out for Delivery" ||
           s == "Collected" || s == "Returned" || s == "Missing" ||
           s == "Cancelled" || s == "On Hold";
}

// Staff/User ID: ST01 to ST30 (team format, shared with Task 2 and the CSV files).
bool validStaffID(const string& s) {
    if (s.size() != 4 || s[0] != 'S' || s[1] != 'T') return false;
    if (s[2] < '0' || s[2] > '9' || s[3] < '0' || s[3] > '9') return false;
    int number = (s[2] - '0') * 10 + (s[3] - '0');
    return number >= 1 && number <= 30;
}

bool validRequestStatus(const string& s) {
    return s == "Pending" || s == "Processing" || s == "Completed" ||
           s == "Cancelled" || s == "Returned";
}

bool validResourceStatus(const string& s) {
    return s == "Available" || s == "Occupied" || s == "Unavailable";
}

// SECTION 6: LINKED LIST INSERTION UTILITIES
// To append records to the dynamic structures, use node-pointer linking methods. 
// For activity appending, use activityTail to execute inserts instantly.

void appendActivity(Activity* a) {
    a->next = NULL;
    if (activityHead == NULL) {
        activityHead = activityTail = a;
    } else {
        activityTail->next = a;
        activityTail = a;
    }
}

void appendParcel(Parcel* p) {
    p->next = NULL;
    if (parcelHead == NULL) {
        parcelHead = p;
        return;
    }
    Parcel* current = parcelHead;
    while (current->next != NULL) current = current->next;
    current->next = p;
}

void appendRequest(ServiceRequest* r) {
    r->next = NULL;
    if (requestHead == NULL) {
        requestHead = r;
        return;
    }
    ServiceRequest* current = requestHead;
    while (current->next != NULL) current = current->next;
    current->next = r;
}

void appendResource(Resource* r) {
    r->next = NULL;
    if (resourceHead == NULL) {
        resourceHead = r;
        return;
    }
    Resource* current = resourceHead;
    while (current->next != NULL) current = current->next;
    current->next = r;
}

// SECTION 7: FILE INGESTION (LOAD FROM CSV)
// Upon application launch, the load algorithms ingest standard CSV datasets into 
// memory, building the linked list chains and restoring the undo stack state.

bool loadParcels() {
    ifstream file("Parcels.csv");
    if (!file.is_open()) return false;

    string line;
    getline(file, line); // Skip CSV header row

    while (getline(file, line)) {
        if (trim(line).empty()) continue;
        string f[20]; int n = 0;
        parseCSVLine(line, f, 20, n);
        if (n < 10) continue;

        Parcel* p = new Parcel;
        p->parcelID = f[0]; p->recipientID = f[1];
        p->recipientName = f[2]; p->deliveryCompany = f[3];
        p->parcelType = f[4]; p->arrivalDateTime = f[5];
        p->parcelStatus = f[6]; p->route = f[7];
        p->lastUpdated = f[8]; p->remarks = f[9];
        p->next = NULL;
        appendParcel(p);
    }
    return true;
}

bool loadRequests() {
    ifstream file("ServiceRequests.csv");
    if (!file.is_open()) return false;

    string line;
    getline(file, line);

    while (getline(file, line)) {
        if (trim(line).empty()) continue;
        string f[20]; int n = 0;
        parseCSVLine(line, f, 20, n);
        if (n < 9) continue;

        ServiceRequest* r = new ServiceRequest;
        r->requestID = f[0]; r->parcelID = f[1];
        r->recipientID = f[2]; r->recipientName = f[3];
        r->serviceType = f[4]; r->requestDateTime = f[5];
        r->requestStatus = f[6]; r->requestDetails = f[7];
        r->createdByStaffID = f[8]; r->next = NULL;
        appendRequest(r);
    }
    return true;
}

bool loadResources() {
    ifstream file("Resources.csv");
    if (!file.is_open()) return false;

    string line;
    getline(file, line);

    while (getline(file, line)) {
        if (trim(line).empty()) continue;
        string f[20]; int n = 0;
        parseCSVLine(line, f, 20, n);
        if (n < 7) continue;

        Resource* r = new Resource;
        r->resourceID = f[0]; r->resourceType = f[1];
        r->location = f[2]; r->currentStatus = f[3];
        r->currentParcelID = f[4]; r->currentRequestID = f[5];
        r->transactionsHandled = f[6]; r->next = NULL;
        appendResource(r);
    }
    return true;
}

bool loadActivities() {
    ifstream file("ParcelActivities.csv");
    if (!file.is_open()) return false;

    string line;
    getline(file, line);

    while (getline(file, line)) {
        if (trim(line).empty()) continue;
        string f[25]; int n = 0;
        parseCSVLine(line, f, 25, n);
        if (n < 17) continue;

        Activity* a = new Activity;
        a->activityID = f[0]; a->parcelID = f[1];
        a->requestID = f[2]; a->resourceID = f[3];
        a->activityType = f[4]; a->dateTime = f[5];
        a->staffUserID = f[6]; a->previousParcelStatus = f[7];
        a->newParcelStatus = f[8]; a->previousRequestStatus = f[9];
        a->newRequestStatus = f[10]; a->previousResourceStatus = f[11];
        a->newResourceStatus = f[12]; a->reversalOfActivityID = f[13];
        a->description = f[14]; a->reversible = isYes(f[15]);
        a->reversed = isYes(f[16]); a->next = NULL;

        appendActivity(a);

        // Reconstruct Undo stack state from persistent storage
        if (a->activityType != "Reversal" && !a->reversed) {
            undoStack.push(a);
        }

        // Track highest activity ID sequence to prevent duplicate IDs
        if (a->activityID.size() > 3 && a->activityID.substr(0, 3) == "ACT") {
            int number = atoi(a->activityID.substr(3).c_str());
            if (number >= nextActivityNumber) nextActivityNumber = number + 1;
        }
    }
    return true;
}

// SECTION 8: FILE EXPORT UTILITIES (SAVE TO CSV)
// Whenever changes take place (like recording or reversing activities), saveAllData() 
// persists current memory state back to CSV files, ensuring zero data loss on exit.

void writeRow(ofstream& file, const string values[], int count) {
    for (int i = 0; i < count; ++i) {
        if (i > 0) file << ",";
        file << csvEscape(values[i]);
    }
    file << "\n";
}

void saveParcels() {
    if (externalOwners) return;   // the owning module writes this file
    ofstream file("Parcels.csv");
    file << "ParcelID,RecipientID,RecipientName,DeliveryCompany,ParcelType,ArrivalDateTime,ParcelStatus,Route,LastUpdated,Remarks\n";
    Parcel* p = parcelHead;
    while (p != NULL) {
        string f[10] = {p->parcelID,p->recipientID,p->recipientName,
            p->deliveryCompany,p->parcelType,p->arrivalDateTime,
            p->parcelStatus,p->route,p->lastUpdated,p->remarks};
        writeRow(file, f, 10); p = p->next;
    }
}

void saveRequests() {
    if (externalOwners) return;   // the owning module writes this file
    ofstream file("ServiceRequests.csv");
    file << "RequestID,ParcelID,RecipientID,RecipientName,ServiceType,RequestDateTime,RequestStatus,RequestDetails,CreatedByStaffID\n";
    ServiceRequest* r = requestHead;
    while (r != NULL) {
        string f[9] = {r->requestID,r->parcelID,r->recipientID,r->recipientName,
            r->serviceType,r->requestDateTime,r->requestStatus,r->requestDetails,
            r->createdByStaffID};
        writeRow(file, f, 9); r = r->next;
    }
}

void saveResources() {
    if (externalOwners) return;   // the owning module writes this file
    ofstream file("Resources.csv");
    file << "ResourceID,ResourceType,Location,CurrentStatus,CurrentParcelID,CurrentRequestID,TransactionsHandled\n";
    Resource* r = resourceHead;
    while (r != NULL) {
        string f[7] = {r->resourceID,r->resourceType,r->location,r->currentStatus,
            r->currentParcelID,r->currentRequestID,r->transactionsHandled};
        writeRow(file, f, 7); r = r->next;
    }
}

void saveActivities() {
    ofstream file("ParcelActivities.csv");
    file << "ActivityID,ParcelID,RequestID,ResourceID,ActivityType,DateTime,StaffUserID,PreviousParcelStatus,NewParcelStatus,PreviousRequestStatus,NewRequestStatus,PreviousResourceStatus,NewResourceStatus,ReversalOfActivityID,Description,Reversible,Reversed\n";
    Activity* a = activityHead;
    while (a != NULL) {
        string f[17] = {a->activityID,a->parcelID,a->requestID,a->resourceID,
            a->activityType,a->dateTime,a->staffUserID,a->previousParcelStatus,
            a->newParcelStatus,a->previousRequestStatus,a->newRequestStatus,
            a->previousResourceStatus,a->newResourceStatus,a->reversalOfActivityID,
            a->description,a->reversible ? "Yes" : "No",
            a->reversed ? "Yes" : "No"};
        writeRow(file, f, 17); a = a->next;
    }
}

void saveAllData() {
    saveParcels();
    saveRequests();
    saveResources();
    saveActivities();
}

// SECTION 9: DISPLAY & UI TABLE RENDERING
// To make output neat and scannable at first glance, implement cell formatting 
// (fitCell) alongside explicit ascii table headers, rendering key summaries cleanly.
// Truncates long strings to fit exact table cell widths
string fitCell(const string& value, int width) {
    if ((int)value.length() <= width) return value;
    if (width <= 3) return value.substr(0, width);
    return value.substr(0, width - 3) + "...";
}

// Prints standard structured activity table header
void printActivityTableHeader() {
    cout << "+" << string(13, '-') << "+" << string(10, '-') << "+" << string(11, '-') << "+" 
         << string(11, '-') << "+" << string(26, '-') << "+" << string(21, '-') << "+" << string(10, '-') << "+\n";
    cout << "| " << left << setw(11) << "Activity ID" << " | "
         << setw(8)  << "Parcel" << " | "
         << setw(9)  << "Request" << " | "
         << setw(9)  << "Resource" << " | "
         << setw(24) << "Activity Type" << " | "
         << setw(19) << "Date/Time" << " | "
         << setw(8)  << "Staff ID" << " |\n";
    cout << "+" << string(13, '=') << "+" << string(10, '=') << "+" << string(11, '=') << "+" 
         << string(11, '=') << "+" << string(26, '=') << "+" << string(21, '=') << "+" << string(10, '=') << "+\n";
}

// Prints aligned single table row for activity item
void printActivityTableRow(const Activity* a) {
    cout << "| " << left
         << setw(11) << fitCell(a->activityID, 11) << " | "
         << setw(8)  << fitCell(a->parcelID, 8) << " | "
         << setw(9)  << fitCell(a->requestID.empty() ? "N/A" : a->requestID, 9) << " | "
         << setw(9)  << fitCell(a->resourceID.empty() ? "N/A" : a->resourceID, 9) << " | "
         << setw(24) << fitCell(a->activityType, 24) << " | "
         << setw(19) << fitCell(a->dateTime, 19) << " | "
         << setw(8)  << fitCell(a->staffUserID, 8) << " |\n";
}

void printActivityTableFooter() {
    cout << "+" << string(13, '-') << "+" << string(10, '-') << "+" << string(11, '-') << "+" 
         << string(11, '-') << "+" << string(26, '-') << "+" << string(21, '-') << "+" << string(10, '-') << "+\n";
}

// One line per activity: previous -> new status of the parcel, request and resource, in the order they happened.
string statusChangeText(const Activity* a) {
    string text;
    if (!a->newParcelStatus.empty())
        text += "Parcel " + (a->previousParcelStatus.empty() ? string("-") : a->previousParcelStatus) + " -> " + a->newParcelStatus;
    if (!a->newRequestStatus.empty())
        text += string(text.empty() ? "" : "; ") + "Request " + (a->previousRequestStatus.empty() ? string("-") : a->previousRequestStatus) + " -> " + a->newRequestStatus;
    if (!a->newResourceStatus.empty())
        text += string(text.empty() ? "" : "; ") + "Resource " + (a->previousResourceStatus.empty() ? string("-") : a->previousResourceStatus) + " -> " + a->newResourceStatus;
    return text.empty() ? string("(no status change)") : text;
}

void printStatusTrace(const Activity* first, const string& parcelFilter) {
    cout << "Processing sequence (oldest first, previous -> new status):\n";
    int n = 0;
    const Activity* last = NULL;
    for (const Activity* a = first; a != NULL; a = a->next) {
        if (!parcelFilter.empty() && a->parcelID != parcelFilter) continue;
        cout << "  " << ++n << ". " << a->activityID << "  " << a->activityType << ": " << statusChangeText(a) << "\n";
        last = a;
    }
    if (last != NULL) cout << "Most recent activity: " << last->activityID << " (" << last->activityType << ", " << last->dateTime << ")\n";
}

// Detailed field view (Option 3): Two-column grid layout
void displayActivity(const Activity* a) {
    const int fieldWidth = 27;
    const int valueWidth = 62;
    cout << "\n+-----------------------------------------------------------------------------------------+\n";
    cout << "|                                    ACTIVITY DETAILS                                     |\n";
    cout << "+" << string(fieldWidth + 2, '-') << "+" << string(valueWidth + 2, '-') << "+\n";
    cout << "| " << left << setw(fieldWidth) << "Field" << " | "
         << setw(valueWidth) << "Information" << " |\n";
    cout << "+" << string(fieldWidth + 2, '=') << "+" << string(valueWidth + 2, '=') << "+\n";

    string fields[17] = {
        "Activity ID", "Parcel ID", "Request ID", "Resource ID", "Activity Type",
        "Date/Time", "Staff/User ID", "Previous Parcel Status", "New Parcel Status",
        "Previous Request Status", "New Request Status", "Previous Resource Status",
        "New Resource Status", "Description", "Reversible", "Reversed", "Reversal Reference"
    };
    string values[17] = {
        a->activityID, a->parcelID,
        a->requestID.empty() ? "N/A" : a->requestID,
        a->resourceID.empty() ? "N/A" : a->resourceID,
        a->activityType, a->dateTime, a->staffUserID,
        a->previousParcelStatus.empty() ? "N/A" : a->previousParcelStatus,
        a->newParcelStatus.empty() ? "N/A" : a->newParcelStatus,
        a->previousRequestStatus.empty() ? "N/A" : a->previousRequestStatus,
        a->newRequestStatus.empty() ? "N/A" : a->newRequestStatus,
        a->previousResourceStatus.empty() ? "N/A" : a->previousResourceStatus,
        a->newResourceStatus.empty() ? "N/A" : a->newResourceStatus,
        a->description, a->reversible ? "Yes" : "No", a->reversed ? "Yes" : "No",
        a->reversalOfActivityID.empty() ? "N/A" : a->reversalOfActivityID
    };

    for (int i = 0; i < 17; ++i) {
        cout << "| " << left << setw(fieldWidth) << fields[i] << " | "
             << setw(valueWidth) << fitCell(values[i], valueWidth) << " |\n";
    }
    cout << "+" << string(fieldWidth + 2, '-') << "+" << string(valueWidth + 2, '-') << "+\n";
    if ((int)a->description.length() > valueWidth)
        cout << "Full description: " << a->description << "\n";
}

// MENU OPTION 1: DISPLAY RECENT ACTIVITIES
// Option 1 calculates total activity records dynamically and prints out the title 
// stating exact record count (e.g. '5 LATEST ACTIVITY RECORDS') formatted in a neat table.

void displayRecentActivities() {
    if (activityHead == NULL) {
        cout << "\nNo activity history is available.\n";
        return;
    }
    int count = 0;
    Activity* a = activityHead;
    while (a != NULL) { ++count; a = a->next; }
    
    int shown = count > 10 ? 10 : count;
    int skip = count - shown;
    a = activityHead;
    while (skip-- > 0) a = a->next;

    cout << "\n===========================================================================================\n";
    cout << "                               " << shown << " LATEST ACTIVITY RECORDS\n";
    cout << "===========================================================================================\n";
    printActivityTableHeader();
    Activity* firstShown = a;
    while (a != NULL) {
        printActivityTableRow(a);
        a = a->next;
    }
    printActivityTableFooter();
    printStatusTrace(firstShown, "");
}

// MENU OPTION 2: PARCEL ACTIVITY HISTORY BY PARCEL ID
// Option 2 prompts user with input format hints (e.g. P1001), filters activities 
// belonging to that Parcel, displays them in tabular form, and prompts whether to loop or return.

void displayParcelHistory() {
    string id;
    Parcel* p = NULL;
    while (p == NULL) {
        cout << "Enter Parcel ID (e.g. P1001, x = back): ";
        getline(cin, id);
        if (!cin || id == "x" || id == "X") return;
        p = findParcel(id);
        if (p == NULL) cout << "Invalid Parcel ID. Please re-enter an existing Parcel ID.\n";
    }

    cout << "\n===== PARCEL ACTIVITY HISTORY =====\n";
    cout << "Parcel: " << p->parcelID << " | Recipient: " << p->recipientName
         << " | Current status: " << p->parcelStatus << "\n\n";
    int count = 0;
    Activity* a = activityHead;
    while (a != NULL) { if (a->parcelID == id) ++count; a = a->next; }
    if (count == 0) {
        cout << "No activity history exists for this parcel.\n";
        return;
    }
    cout << count << " ACTIVITY RECORD(S) FOUND\n";
    printActivityTableHeader();
    a = activityHead;
    while (a != NULL) {
        if (a->parcelID == id) printActivityTableRow(a);
        a = a->next;
    }
    printActivityTableFooter();
    printStatusTrace(activityHead, id);
}

// Loop handler for Option 2
void menuOption2Handler() {
    string choice;
    do {
        displayParcelHistory();
        cout << "\nDo you want to continue to enter another parcel or back to main menu? (1: Continue, 2: Main Menu): ";
        getline(cin, choice);
        while (choice != "1" && choice != "2" && cin) {
            cout << "Invalid choice. Please enter 1 to Continue or 2 for Main Menu: ";
            getline(cin, choice);
        }
    } while (choice == "1");
}

// MENU OPTION 3: SEARCH ACTIVITY BY ACTIVITY ID
// Option 3 prompts user for Activity ID with explicit format guidance (ACTXXXX), 
// renders detailed key-value attribute tables, and prompts to continue or return.

void searchActivity() {
    string id;
    Activity* a = NULL;
    while (a == NULL) {
        cout << "Enter Activity ID (Format: ACTXXXX, e.g. ACT5000, x = back): ";
        getline(cin, id);
        if (!cin || id == "x" || id == "X") return;
        a = findActivity(id);
        if (a == NULL) cout << "Invalid Activity ID. Please re-enter an existing Activity ID.\n";
    }
    displayActivity(a);
}

// Loop handler for Option 3
void menuOption3Handler() {
    string choice;
    do {
        searchActivity();
        cout << "\nDo you want to continue to enter another activity or back to main menu? (1: Continue, 2: Main Menu): ";
        getline(cin, choice);
        while (choice != "1" && choice != "2" && cin) {
            cout << "Invalid choice. Please enter 1 to Continue or 2 for Main Menu: ";
            getline(cin, choice);
        }
    } while (choice == "1");
}

// MENU OPTION 4: RECORD A NEW PARCEL ACTIVITY
// Option 4 prompts for Parcel, Request, Resource, and Staff IDs with format guides beside 
// each question. It updates state records, generates a new ACT record, pushes to undo stack, and saves to CSV.
// =================================================================================

void recordActivity() {
    string parcelID, requestID, resourceID, type, staffID;
    string newParcelStatus, newRequestStatus, newResourceStatus;
    string description, choice;
    Parcel* p = NULL;
    ServiceRequest* req = NULL;
    Resource* res = NULL;

    cout << "\n===== RECORD PARCEL ACTIVITY =====\n";
    while (p == NULL) {
        cout << "Parcel ID (e.g. P1001, x = back): ";
        getline(cin, parcelID);
        if (!cin || parcelID == "x" || parcelID == "X") return;
        p = findParcel(parcelID);
        if (p == NULL) cout << "Invalid Parcel ID. Please try again.\n";
    }

    cout << "Current parcel status: " << p->parcelStatus << "\n";
    do {
        cout << "Activity type: "; getline(cin, type);
        if (type.empty()) cout << "Activity type cannot be empty. Please re-enter.\n";
    } while (type.empty());

    do {
        cout << "Staff/User ID (ST01-ST30): "; getline(cin, staffID);
        staffID = trim(staffID);
        for (size_t i = 0; i < staffID.size(); ++i)
            if (staffID[i] >= 'a' && staffID[i] <= 'z') staffID[i] = staffID[i] - 'a' + 'A';
        if (!validStaffID(staffID)) cout << "Invalid Staff/User ID. Enter ST01 to ST30 (e.g. ST04).\n";
    } while (!validStaffID(staffID));

    do {
        cout << "New parcel status: "; getline(cin, newParcelStatus);
        if (!validParcelStatus(newParcelStatus))
            cout << "Invalid parcel status. Please enter a valid status again.\n";
    } while (!validParcelStatus(newParcelStatus));

    cout << "Request ID (e.g. REQ2001; press Enter if not applicable): ";
    getline(cin, requestID);
    while (!requestID.empty() &&
           ((req = findRequest(requestID)) == NULL || req->parcelID != parcelID)) {
        cout << "Invalid Request ID or it belongs to another parcel. Re-enter Request ID, or press Enter to skip: ";
        getline(cin, requestID);
        req = NULL;
    }
    if (req != NULL) {
        cout << "Current request status: " << req->requestStatus << "\n";
        do {
            cout << "New request status: "; getline(cin, newRequestStatus);
            if (!validRequestStatus(newRequestStatus))
                cout << "Invalid request status. Please enter a valid status again.\n";
        } while (!validRequestStatus(newRequestStatus));
    }

    cout << "Resource ID (e.g. CC01; press Enter if not applicable): ";
    getline(cin, resourceID);
    while (!resourceID.empty() && (res = findResource(resourceID)) == NULL) {
        cout << "Invalid Resource ID. Re-enter Resource ID, or press Enter to skip: ";
        getline(cin, resourceID);
        res = NULL;
    }
    if (res != NULL) {
        cout << "Current resource status: " << res->currentStatus << "\n";
        do {
            cout << "New resource status: "; getline(cin, newResourceStatus);
            if (!validResourceStatus(newResourceStatus))
                cout << "Invalid resource status. Please enter a valid status again.\n";
        } while (!validResourceStatus(newResourceStatus));
    }

    do {
        cout << "Description: "; getline(cin, description);
        if (description.empty()) cout << "Description cannot be empty. Please re-enter.\n";
    } while (description.empty());

    do {
        cout << "Reversible? (Y/N): "; getline(cin, choice);
        if (choice != "Y" && choice != "y" && choice != "N" && choice != "n")
            cout << "Invalid input. Please enter Y or N.\n";
    } while (choice != "Y" && choice != "y" && choice != "N" && choice != "n");

#ifdef INTEGRATED_SYSTEM_BUILD
    {
        string refused;
        if (!ownerApplyChanges(parcelID, newParcelStatus, requestID, req ? newRequestStatus : "",
                       resourceID, res ? newResourceStatus : "",
                       description, refused)) {
            cout << "Change refused: " << refused << "\n";
            cout << "Nothing was changed and no activity was recorded.\n";
            return;
        }
    }
#endif

    Activity* a = new Activity;
    a->activityID = makeActivityID();
    a->parcelID = parcelID;
    a->requestID = requestID;
    a->resourceID = resourceID;
    a->activityType = type;
    a->dateTime = currentDateTime();
    a->staffUserID = staffID;
    a->previousParcelStatus = p->parcelStatus;
    a->newParcelStatus = newParcelStatus;
    a->previousRequestStatus = req ? req->requestStatus : "";
    a->newRequestStatus = req ? newRequestStatus : "";
    a->previousResourceStatus = res ? res->currentStatus : "";
    a->newResourceStatus = res ? newResourceStatus : "";
    a->reversalOfActivityID = "";
    a->description = description;
    a->reversible = (choice == "Y" || choice == "y");
    a->reversed = false;
    a->next = NULL;

    // Apply state changes to linked entities
    p->parcelStatus = newParcelStatus;
    if (req != NULL) req->requestStatus = newRequestStatus;
    if (res != NULL) res->currentStatus = newResourceStatus;
    appendActivity(a);
    undoStack.push(a);
    saveAllData();
    cout << "Activity recorded successfully. Generated Activity ID: " << a->activityID << "\n";
}

// Loop handler for Option 4
void menuOption4Handler() {
    string choice;
    do {
        recordActivity();
        cout << "\nDo you want to continue to enter another record or back to main menu? (1: Continue, 2: Main Menu): ";
        getline(cin, choice);
        while (choice != "1" && choice != "2" && cin) {
            cout << "Invalid choice. Please enter 1 to Continue or 2 for Main Menu: ";
            getline(cin, choice);
        }
    } while (choice == "1");
}

// MENU OPTION 5: REVERSE / UNDO LATEST ACTIVITY
// Option 5 inspects our LIFO undoStack. It validates that only the latest outstanding 
// activity is reversed, restores previous states, creates a Reversal Audit record, and saves changes.

void undoActivity() {
    cout << "\n===== REVERSE / UNDO RECENT ACTIVITY =====\n";

    if (undoStack.isEmpty()) {
        cout << "Error: There is no activity available to reverse.\n";
        return;
    }

    string id;
    Activity* a = NULL;
    while (a == NULL) {
        cout << "Activity ID to reverse (Format: ACTXXXX, e.g. ACT5000, x = back): ";
        getline(cin, id);
        if (!cin || id == "x" || id == "X") return;
        a = findActivity(id);
        if (a == NULL) cout << "Invalid Activity ID. Please re-enter an existing Activity ID.\n";
    }
    if (a->reversed) {
        cout << "Error: This activity has already been reversed.\n";
        return;
    }

    // Strict Stack validation: enforces that only top-of-stack item can be undone
    if (undoStack.peek() != a) {
        cout << "Error: Only the latest outstanding activity can be reversed.\n";
        cout << "Latest eligible stack entry: " << undoStack.peek()->activityID << "\n";
        return;
    }
    if (!a->reversible) {
        cout << "Error: This activity is marked as non-reversible.\n";
        return;
    }

    // An activity may involve only a resource (no parcel status change): then there is no parcel to check.
    Parcel* p = NULL;
    if (!a->parcelID.empty() && !a->newParcelStatus.empty()) {
        p = findParcel(a->parcelID);
        if (p == NULL) {
            cout << "Error: Related parcel no longer exists.\n";
            return;
        }
        if (!validParcelStatus(a->previousParcelStatus) ||
            p->parcelStatus != a->newParcelStatus) {
            cout << "Error: Parcel status has changed or previous status is invalid. Undo stopped.\n";
            return;
        }
    }

    ServiceRequest* req = NULL;
    if (!a->requestID.empty()) {
        req = findRequest(a->requestID);
        if (req == NULL ||
            !validRequestStatus(a->previousRequestStatus) ||
            req->requestStatus != a->newRequestStatus) {
            cout << "Error: Related request cannot safely be restored.\n";
            return;
        }
    }

    Resource* res = NULL;
    if (!a->resourceID.empty()) {
        res = findResource(a->resourceID);
        if (res == NULL ||
            !validResourceStatus(a->previousResourceStatus) ||
            res->currentStatus != a->newResourceStatus) {
            cout << "Error: Related resource cannot safely be restored.\n";
            return;
        }
    }

#ifdef INTEGRATED_SYSTEM_BUILD
    {
        string refused;
        if (!ownerRestoreChanges(p != NULL ? a->parcelID : "", a->newParcelStatus, a->previousParcelStatus,
                                 a->requestID, a->newRequestStatus, a->previousRequestStatus,
                                 a->resourceID, a->newResourceStatus, a->previousResourceStatus, refused)) {
            cout << "Undo refused: " << refused << "\n";
            cout << "Nothing was changed.\n";
            return;
        }
    }
#endif

    // Rollback entity states to previous values
    if (p != NULL) p->parcelStatus = a->previousParcelStatus;
    if (req != NULL) req->requestStatus = a->previousRequestStatus;
    if (res != NULL) res->currentStatus = a->previousResourceStatus;

    a->reversed = true;
    undoStack.pop();

    // Create system audit entry for the reversal action
    Activity* reversal = new Activity;
    reversal->activityID = makeActivityID();
    reversal->parcelID = a->parcelID;
    reversal->requestID = a->requestID;
    reversal->resourceID = a->resourceID;
    reversal->activityType = "Reversal";
    reversal->dateTime = currentDateTime();
    reversal->staffUserID = "SYSTEM";
    reversal->previousParcelStatus = a->newParcelStatus;
    reversal->newParcelStatus = a->previousParcelStatus;
    reversal->previousRequestStatus = a->newRequestStatus;
    reversal->newRequestStatus = a->previousRequestStatus;
    reversal->previousResourceStatus = a->newResourceStatus;
    reversal->newResourceStatus = a->previousResourceStatus;
    reversal->reversalOfActivityID = a->activityID;
    reversal->description = "Reversal of " + a->activityID;
    reversal->reversible = false;
    reversal->reversed = false;
    reversal->next = NULL;
    appendActivity(reversal);

    saveAllData();

    cout << "Activity successfully reversed and reversal audit record created.\n";
    cout << "Original activity: " << a->activityID << "\n";
    cout << "Reversal activity: " << reversal->activityID << "\n";
    if (p != NULL) cout << "Restored parcel status: " << p->parcelStatus << "\n";
    if (req != NULL) cout << "Restored request status: " << req->requestStatus << "\n";
    if (res != NULL) cout << "Restored resource status: " << res->currentStatus << "\n";
}

// Loop handler for Option 5
void menuOption5Handler() {
    string choice;
    do {
        undoActivity();
        cout << "\nDo you want to continue to settle another activity or back to main menu? (1: Continue, 2: Main Menu): ";
        getline(cin, choice);
        while (choice != "1" && choice != "2" && cin) {
            cout << "Invalid choice. Please enter 1 to Continue or 2 for Main Menu: ";
            getline(cin, choice);
        }
    } while (choice == "1");
}

// MENU OPTION 6: DISPLAY PARCEL STATUS LIST
// Option 6 iterates through parcel dynamic list, calculating count and displaying all 
// parcels in aligned summary columns for fast operational review.

void displayParcelList() {
    if (parcelHead == NULL) {
        cout << "No parcel records are loaded.\n";
        return;
    }
    int count = 0;
    Parcel* p = parcelHead;
    while (p != NULL) { ++count; p = p->next; }
    cout << "\n===================================================================================================\n";
    cout << "                                  PARCEL STATUS LIST (" << count << " RECORDS)\n";
    cout << "===================================================================================================\n";
    cout << "+" << string(12, '-') << "+" << string(16, '-') << "+" << string(26, '-') << "+" 
         << string(20, '-') << "+" << string(21, '-') << "+\n";
    cout << "| " << left << setw(10) << "Parcel ID" << " | "
         << setw(14) << "Recipient ID" << " | "
         << setw(24) << "Recipient Name" << " | "
         << setw(18) << "Parcel Status" << " | "
         << setw(19) << "Arrival Date/Time" << " |\n";
    cout << "+" << string(12, '=') << "+" << string(16, '=') << "+" << string(26, '=') << "+" 
         << string(20, '=') << "+" << string(21, '=') << "+\n";
    p = parcelHead;
    while (p != NULL) {
        cout << "| " << left << setw(10) << fitCell(p->parcelID, 10) << " | "
             << setw(14) << fitCell(p->recipientID, 14) << " | "
             << setw(24) << fitCell(p->recipientName, 24) << " | "
             << setw(18) << fitCell(p->parcelStatus, 18) << " | "
             << setw(19) << fitCell(p->arrivalDateTime, 19) << " |\n";
        p = p->next;
    }
    cout << "+" << string(12, '-') << "+" << string(16, '-') << "+" << string(26, '-') << "+" 
         << string(20, '-') << "+" << string(21, '-') << "+\n";
}

// SECTION 10: DYNAMIC MEMORY CLEANUP
// Before program exit, freeAllRecords() traverses all linked lists and frees heap 
//  allocated memory (delete keyword), avoiding memory leaks.

void freeAllRecords() {
    while (parcelHead != NULL) {
        Parcel* temp = parcelHead; parcelHead = parcelHead->next; delete temp;
    }
    while (requestHead != NULL) {
        ServiceRequest* temp = requestHead; requestHead = requestHead->next; delete temp;
    }
    while (resourceHead != NULL) {
        Resource* temp = resourceHead; resourceHead = resourceHead->next; delete temp;
    }
    while (activityHead != NULL) {
        Activity* temp = activityHead; activityHead = activityHead->next; delete temp;
    }
    activityTail = NULL;
}

// SECTION 11: MAIN DRIVER AND CONTROLLER
// The main function acts as the user menu driver loop, verifying user input numbers 
// and navigating through the system options cleanly.

int main() {
    cout << "Loading Task 4 data from Excel-exported CSV files...\n";

    if (!loadParcels() || !loadRequests() || !loadResources() || !loadActivities()) {
        cout << "\nError: One or more CSV files are missing or cannot be opened.\n";
        cout << "Keep Parcels.csv, ServiceRequests.csv, Resources.csv and "
             << "ParcelActivities.csv in the same folder as the program.\n";
        freeAllRecords();
        return 1;
    }

    cout << "Data loaded successfully.\n";
    cout << "Parcels, requests, resources and activity history are ready.\n";

    int choice = -1;
    do {
        cout << "\n============================================\n";
        cout << " SMART CAMPUS PARCEL MANAGEMENT SYSTEM\n";
        cout << " TASK 4 - PARCEL ACTIVITY & RECORD MANAGEMENT\n";
        cout << "============================================\n";
        cout << "1. Display recent activities\n";
        cout << "2. Display selected parcel activity history\n";
        cout << "3. Search activity by Activity ID\n";
        cout << "4. Record a new parcel activity\n";
        cout << "5. Reverse / undo latest activity\n";
        cout << "6. Display parcel status list\n";
        cout << "0. Save and exit\n";
        cout << "Enter choice: ";

        string input;
        bool validChoice = false;
        while (!validChoice) {
            getline(cin, input);
            if (!cin) { choice = 0; break; }   // input ended: save and exit
            stringstream ss(input);
            if ((ss >> choice) && ss.eof() && choice >= 0 && choice <= 6) {
                validChoice = true;
            } else {
                cout << "Invalid input. Please re-enter a number from 0 to 6: ";
            }
        }

        switch (choice) {
            case 1: displayRecentActivities(); break;
            case 2: menuOption2Handler(); break;
            case 3: menuOption3Handler(); break;
            case 4: menuOption4Handler(); break;
            case 5: menuOption5Handler(); break;
            case 6: displayParcelList(); break;
            case 0:
                saveAllData();
                cout << "Data saved to CSV files. Goodbye.\n";
                break;
        }
    } while (choice != 0);

    freeAllRecords();
    return 0;
}