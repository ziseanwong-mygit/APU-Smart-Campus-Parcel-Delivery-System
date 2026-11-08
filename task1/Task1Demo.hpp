// Task1Demo.hpp
// Purpose: menu 6.5 "Quick demo" - a captioned, scripted walk-through of the whole module for the recording.
#pragma once

namespace task1 {

// Runs the demo on a FRESH, empty in-memory ParcelService: it never reads or writes the user's data file.
// Steps: register 5 parcels, sort all, list pending, process next, complete, mark collected, report
// missing, try to process a completed parcel again (refused), show the records.
void runQuickDemo();

}  // namespace task1
