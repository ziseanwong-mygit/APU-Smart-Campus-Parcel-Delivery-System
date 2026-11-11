SMART CAMPUS PARCEL MANAGEMENT SYSTEM - TASK 4
===============================================

FILES INCLUDED
--------------
Task4_ParcelActivity.cpp
Parcels.csv
ServiceRequests.csv
Resources.csv
ParcelActivities.csv

IMPORTANT: Excel .xlsx is not directly readable by standard C++.
This program reads CSV exports of four worksheets from your Excel workbook.
The CSV files included here were exported from:
Smart_Campus_Parcel_Management_Database_Updated.xlsx

The sample current parcel statuses are aligned with the latest recorded activity rows.

HOW TO RUN
----------
1. Extract all files into ONE folder.
2. Keep the four CSV files in the same folder as Task4_ParcelActivity.cpp.
3. Compile:

   Windows (MinGW):
   g++ -std=c++11 Task4_ParcelActivity.cpp -o Task4.exe

   Linux/macOS:
   g++ -std=c++11 Task4_ParcelActivity.cpp -o Task4

4. Run:
   Windows: Task4.exe
   Linux/macOS: ./Task4

5. The program automatically loads the CSV records.
6. When you record or reverse an activity, it saves changes back to the CSV files.
   Keep a backup of the original CSVs before testing if you want to preserve them.

LINK TO THE EXCEL WORKBOOK
--------------------------
The CSV headers match the workbook's sheets:
- Parcels
- ServiceRequests
- Resources
- ParcelActivities

If you edit the Excel workbook later, export each of these four worksheets
separately as CSV (Comma delimited), using the exact sheet names above, then
replace the corresponding CSV files in the program folder.

TASK 4 DATA STRUCTURES
----------------------
- Manual singly linked lists store parcels, requests, resources and activity history.
- A manually implemented Stack controls latest-first undo.
- The activity history remains stored after an undo.
- A successful undo marks the original activity as reversed and appends a
  separate "Reversal" audit activity.

INSIDE THE INTEGRATED SYSTEM (main.cpp)
---------------------------------------
This file can still be compiled and run alone (steps above). In the integrated
prototype it works differently, because each record type has one owner:
- Parcels belong to Task 1 (Parcels.csv), service requests to Task 2
  (ServiceRequests.csv) and resources to Task 3 (Resources.csv). Task 4 reads
  them when its menu opens and does NOT write those three files. It writes only
  ParcelActivities.csv.
- Changes made in the Task 1, Task 3 and Task 5 menus are logged here
  automatically after the menu closes (the Staff ID is asked once). Task 2
  logs its own actions.
- "Record a new parcel activity" and "Reverse / undo" change the parcel,
  request and resource through their owners, so each owner's rules still apply.
  If any owner refuses, nothing is changed and no activity is recorded.
- Activity types used: Parcel Registration, Parcel Update, Service Request
  Creation, Resource Assignment, Status Change, Collection Confirmation,
  Cancellation, Return Processing (plus Parcel Removal, Resource Registration
  and Resource Removal for record removals).

ASSIGNMENT-WIDE STRUCTURE REQUIREMENT
-------------------------------------
The assignment requires Stack, Queue, Circular Queue, Priority Queue and
Binary Tree/BST across the integrated team prototype. This Task 4 module
meaningfully uses Stack. The other required structures must be implemented
and meaningfully used by the appropriate team modules.

NOTES
-----
- All sample people and records are fictional.
- Standard C++ containers vector, list, stack, queue, priority_queue and deque
  are not used.
- Run alone, this is only the Task 4 module; the complete five-task prototype is built from main.cpp.
