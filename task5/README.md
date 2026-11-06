# Task 5: Parcel Category Organisation Module

Part of the C++ prototype for the **Smart Campus Parcel Collection and Delivery Management System** (CT077-3-2-DSTR).

Parcel records are stored in a **Binary Search Tree** keyed on Parcel ID. The tree can run as a plain BST or as a self-balancing **AVL tree**. It is written from scratch (no `vector`, `list`, `stack`, `queue` or other STL containers).

## Files

| File | Purpose |
|---|---|
| `Parcel.hpp` | Parcel record, allowed values (type, status, service) and field validators (all `inline`) |
| `ParcelBST.hpp` / `ParcelBST.cpp` | The tree: insert, search, update, remove, status update, traversals, save/load |
| `Task5Menu.hpp` / `Task5Menu.cpp` | The Task 5 console menu: `runTask5Menu(ParcelBST& tree)`. Input and output only, no tree logic |
| `Task5Main.cpp` | Stand-alone launcher for testing Task 5 alone (asks AVL or BST, then runs the menu). The team's integration `main` replaces it |
| `data/task5_sample_parcels.csv` | Mock dataset: 60 valid parcels (see "Mock dataset") |
| `Task5Tests.cpp` | Automated self-checking tests for the whole module (see "Automated tests") |
| `run_tests.bat` | Builds and runs `Task5Tests.cpp`; exit code 0 means every check passed |
| `test_input.txt` | Scripted menu choices that exercise every operation and error case |
| `sample_output.txt` | Output of the scripted test, for comparison |

## Build and run

Visual Studio: add `Task5Main.cpp`, `Task5Menu.cpp` and `ParcelBST.cpp` (with their headers) to a project (C++17) and run.
Command line (Developer Command Prompt):

```
cl /EHsc /std:c++17 Task5Main.cpp Task5Menu.cpp ParcelBST.cpp /Fe:task5.exe
task5.exe < test_input.txt
```

Menu option **12** loads 7 sample parcels. The program first asks `y` (AVL) or `n` (plain BST).

## Using Task 5 in the integrated program

```cpp
#include "ParcelBST.hpp"
#include "Task5Menu.hpp"

ParcelBST parcelTree;          // ONE tree for the whole system (default = AVL)
runTask5Menu(parcelTree);      // main-menu entry for Task 5
// other tasks receive the same tree by reference: insert / search / update / updateStatus / remove
```

Do not add `Task5Main.cpp` to the integrated project: it has its own `main()`.

## Parcel record

| Field | Format |
|---|---|
| Parcel ID (tree key) | `P` + 6 digits + 2 capital letters, e.g. `P000123AB` |
| Recipient ID | `R` + 6 digits |
| Recipient Name | Letters, spaces, `-` `.` `'`; max 50 |
| Delivery Company | Letters, digits, space, `-` `&`; max 30 |
| Parcel Type / Category | Standard Parcel, Large Parcel, Fragile Parcel, Document, Special-Handling Parcel |
| Service Type | `None` (until Task 2 creates a request), Recipient Collection, Campus Delivery, Special Handling, Return to Sender, Re-delivery |
| Status | Received, Pending, Processing, Ready for Collection, Out for Delivery, Collected, Returned, Missing, Cancelled, On Hold |
| Arrival Date/Time | `YYYY-MM-DDThh:mm:ssZ` (leap years checked) |

## Mock dataset

`data/task5_sample_parcels.csv` holds 60 parcels, one per line, no header row:

```
parcelID,recipientID,recipientName,deliveryCompany,parcelType,serviceType,arrivalDateTime,status
```

- Covers all 5 parcel types, all 10 statuses, all 6 service values (`None` plus the 5 services) and the 9 delivery companies from Task 1.
- Service type matches the status (for example Ready for Collection has Recipient Collection, Returned has Return to Sender, Received has None).
- 26 different recipients, so some recipients have several parcels. Arrival times are 4 to 10 January 2025. The file is in random order, so a plain BST does not load as a chain.
- Load it with menu option 14 and the file name `data/task5_sample_parcels.csv` (run from the `task5` folder). All 60 load with 0 skipped. AVL height is 7; plain BST height is 11.

## Automated tests

```
run_tests.bat
```

Prints one line per test group and ends with `ALL TESTS PASSED` (exit code 0) or lists each failing check with its line number (exit code 1). It covers:

- every validator, including leap years and field boundaries
- every operation on an empty tree, in both AVL and plain BST mode
- insert, search, update (in place and re-key), status update and delete (leaf, one child, two children, root, missing, malformed ID)
- exact pre-, in-, post- and level-order output for a known tree, the structure view, category summary and category filter
- the four AVL rotation cases, sequential inserts (AVL height stays within the AVL bound, plain BST becomes a chain)
- a randomised insert/delete stress test that checks size, sorted order, membership and height after every phase
- save/load round trip and bad-file handling (missing file, empty file, wrong field counts, duplicates, CRLF)

The menu program (`Task5Main.cpp`) is for demos; `run_tests.bat` is for checking the module.

## Menu

| Option | Action |
|---|---|
| 1 | Insert parcel (validated, duplicates rejected) |
| 2 | Search by Parcel ID |
| 3 | Update parcel (the Parcel ID may change) |
| 4 | Delete parcel |
| 5 | Display in-order (sorted by Parcel ID) |
| 6 / 7 / 8 | Display pre-order / post-order / level-order |
| 9 | Show tree structure (also shows mode, record count, height) |
| 10 | Category summary |
| 11 | Display one category |
| 12 | Load sample data |
| 13 / 14 | Save to / load from a CSV file |
| 0 | Exit |

Changing only a parcel's status (`updateStatus`) is not a menu option. Tasks 1 to 3 call it from their own code when a status changes. Service type is also not asked here: it belongs to Task 2.

## Design decisions

- **Key = Parcel ID.** It is unique, so it suits a BST that allows no duplicate keys, and its fixed format makes validation simple.
- **In-order for display.** Left, node, right gives parcels sorted by Parcel ID.
- **Pre-order for saving.** The root is written first (parents before children), so a plain BST reloads with exactly the same shape. An AVL tree reloads the same records but may rotate on the way in, so its shape can differ.
- **Post-order for cleanup.** Children are freed before their parent.
- **Level-order uses a queue** (our own linked queue) to show the tree level by level.
- **AVL option.** After each insert and delete the tree rotates to keep the height difference of the two subtrees at most 1, so search stays O(log n). The plain BST can degrade to O(n) on sequential IDs, and `height()` lets you compare both.
- **Delete has three cases:** no child, one child, two children (replaced by the in-order successor, the smallest ID in the right subtree).
- **Update:** if the Parcel ID changes, the node is removed and re-inserted so the order stays correct.
- **No printing inside the logic.** Operations return `bool` and put the reason in a `message` string, so other modules decide how to show it.

## Functions for the other modules

```cpp
ParcelBST tree;                                      // one shared tree; pass by reference, never copy
string msg;

tree.insert(parcel, msg);                            // Task 1: on registration
tree.updateStatus("P000123AB", "Processing", msg);   // Tasks 1-3: status changes
const Parcel* p = tree.search("P000123AB");          // any task: 0 if not found
tree.update(oldID, updatedParcel, msg);              // replace the details of a parcel
tree.remove("P000123AB", msg);                       // delete a parcel
```

`search` returns a read-only pointer. Do not keep it after a `remove` or a re-keying `update`, because a node's contents can move.

## Exceptions handled

Empty tree, duplicate Parcel ID, invalid Parcel ID, invalid or incomplete parcel information, searching/updating/deleting a parcel that does not exist, changing a key to one that already exists, an invalid status, and deleting a node with two children.

## Known limitation

The tree keeps its own copy of each parcel. If Task 1 keeps a separate registry, both copies must be updated together (use `updateStatus`).
