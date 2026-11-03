# Smart Campus Parcel Collection and Delivery Management System

Course CT077-3-2-DSTR (Data Structures), Assignment 2, Asia Pacific University (APU).
A C++17 console prototype built by a team; each member implements at least one task.

**This repository holds Task 1 only: Parcel Intake, Sorting and Processing.** The other tasks (service requests, counters/resources, activity history, category tree) are built by teammates in separate code and are not part of this repo.

## What Task 1 does

- **Register** a parcel on arrival: unique Parcel ID, recipient details, company, type, arrival time, initial status. Incomplete and duplicate registrations are rejected.
- **Maintain and locate** parcel records: list, sort, and search by Parcel ID, Recipient ID, name, company or status.
- **Sort and process** incoming parcels: route each one to collection, campus delivery, special handling, return to sender, or hold for investigation, then process pending parcels in priority order.
- **Update or remove** records: status changes (collected, returned, cancelled, missing), edits, and safe deletion. Invalid operations are blocked by a status machine.
- **Handle exceptions**: duplicate IDs, invalid or missing information, missing parcels, searching for a non-existent parcel, processing an already completed parcel, and processing an empty collection.

## Data structures (all hand-written, no STL containers)

| Structure | Used for |
|-----------|----------|
| Hash table (separate chaining) | Parcel registry: duplicate check, lookup, update, remove by Parcel ID |
| Linked queue (FIFO) | Intake queue: parcels are sorted in arrival order |
| Binary-heap priority queue | Pending parcels: the most urgent is processed first |
| Linked stack | Completed / returned / missing / cancelled records, most recent first |
| Circular queue | "Last N registrations" buffer |
| Merge sort | Sorted listings (by arrival, ID, name, company, status) |

A binary tree is intentionally not used here; it belongs to the category-organisation task.

Banned and not used: `vector`, `list`, `stack`, `queue`, `priority_queue`, `deque`, `map`, `set` and the other built-in containers, plus `<algorithm>`. Only `std::string` and the basic I/O, C-string, time and limits headers are used.

## Project status

Development is split into phases (see [docs/PLAN.md](docs/PLAN.md)). Current state is tracked in [docs/PROGRESS.md](docs/PROGRESS.md).

| Phase | Title | Status |
|-------|-------|--------|
| 0 | Project setup and skeleton | Done |
| 1 | Domain model and utilities | Done |
| 2 | Linear structures (queue, stack, circular queue) | Next |
| 3 | Priority queue (heap) and merge sort | To do |
| 4 | Parcel registry (hash table) | To do |
| 5-8 | Register, maintain/locate, sort/process, update/remove | To do |
| 9-13 | Persistence, exception audit, menus/reports/API, testing, quality pass | To do |

## Requirements

- Windows with Visual Studio (project uses toolset v145, MSVC)
- C++17 (`/std:c++17`), warning level `/W4`, no precompiled headers, x64

## Build and run

In Visual Studio: open `SCPCDMS_dstr_repo.slnx`, choose **x64**, then build with Ctrl+Shift+B and run with Ctrl+F5.

From PowerShell in the repo root:

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" SCPCDMS_dstr_repo.vcxproj /p:Configuration=Debug /p:Platform=x64 /nologo /v:m
.\x64\Debug\SCPCDMS_dstr_repo.exe
```

Run the program from the repo root so the relative `data/` folder resolves.

## Self-tests

```powershell
.\x64\Debug\SCPCDMS_dstr_repo.exe --selftest
```

Prints a summary such as `336 checks, 0 failures` and exits with code 0 when everything passes.

Scripted UI tests feed a prepared input file through stdin:

```bash
./x64/Debug/SCPCDMS_dstr_repo.exe < tests/inputs/<case>.txt > tests/outputs/<case>.txt
```

(Use a bash shell for redirected input; Windows PowerShell 5.1 alters piped text.)

## Repository layout

```
main.cpp                     thin launcher (--selftest or the Task 1 menu)
task1/                       the Task 1 module, namespace task1
  Config.hpp, Result.hpp       constants, OpResult
  Parcel, StatusRules          domain model and status machine
  StringUtil, DateTimeUtil     text and UTC date helpers
  Validator, InputHelper       field validation, safe console input
  Task1Menu, Task1Api          menu and the public entry point
  SelfTest                     self-test framework and suites
data/                        CSV data files (task1_ prefix)
tests/inputs, tests/outputs  scripted stdin tests and their results
docs/                        assignment summary, design, plan, progress log
prompts/                     one prompt per development phase
CLAUDE.md                    project rules and conventions
```

## Documentation

- [docs/ASSIGNMENT_TASK1.md](docs/ASSIGNMENT_TASK1.md): requirements and marking rubric
- [docs/DESIGN.md](docs/DESIGN.md): data model, status machine, data-structure map, flows, file formats, decision log
- [docs/PLAN.md](docs/PLAN.md): development phases
- [docs/PROGRESS.md](docs/PROGRESS.md): current state, per-phase notes, AI-usage log
- [CLAUDE.md](CLAUDE.md): coding rules and conventions

## Integration with the team's system

The only public entry point is `task1/Task1Api.hpp`:

```cpp
int task1::runTask1Module();   // runs the interactive Task 1 menu
```

A small query API (`parcelExists`, `getParcelStatus`, `getParcelSummary`) is planned for Phase 11. Everything lives in namespace `task1` and data files are prefixed `task1_`, so merging with teammates' code should not cause name clashes. `main.cpp` is a thin launcher that the team's integration `main` will replace.

## Academic integrity

Work is assessed individually. AI assistance is logged in [docs/PROGRESS.md](docs/PROGRESS.md) for the APU AI Usage Policy form.
