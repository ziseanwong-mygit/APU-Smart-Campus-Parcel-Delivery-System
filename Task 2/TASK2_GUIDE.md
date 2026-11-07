# Task 2 – Parcel Service & Collection Management Module (Lim Shu Ye - TP077096)

## 1. Modular File Structure in `Task 2/` (Matches `Task 3/` & `Task 5/` Architecture)

| File | What It Contains |
|------|------------------|
| `ServiceRequest.hpp` / `ServiceRequest.cpp` | The `ServiceRequestRecord`, `RequestNodeType`, and `ParcelNodeType` structures, allowed values, validators, and the **Priority Scoring + FCFS Tie-Breaking Rule** |
| `ServicePriorityQueue.hpp` / `ServicePriorityQueue.cpp` | **Compulsory Data Structure 1**: Priority Queue implemented using a **Priority-Ordered Doubly Linked List** (`queueFront`, `queueRear`, `count`, `next`, `prev`) from **Chapter 8 & Chapter 10** |
| `ServiceExecutionQueue.hpp` / `ServiceExecutionQueue.cpp` | **Compulsory Data Structure 2**: Normal FIFO Queue implemented using **Linked Nodes** (`queueFront`, `queueRear`, `count`, `addQueue`, `deleteQueue`) from **Chapter 10 Slide 15** |
| `ServiceRequestManager.hpp` / `ServiceRequestManager.cpp` | Business logic: Create, Display, Determine Next, Dispatch (`Pending -> Processing`), Complete/Return (`Processing -> Completed/Returned`), Cancel, Search, Recursive Reverse Archive (`printArchivedRecursive` from **Chapter 8 Slide 12**), and Automated Exception Suite |
| `Task2Menu.hpp` / `Task2Menu.cpp` | Interactive console menu (`runTask2Menu`) |

## 2. Why Priority-Ordered Doubly Linked Queue + Linked FIFO Queue?

1. **Directly Grounded in Lecture Syllabus (Chapters 6, 8 & 10)**:
   - Uses `queueFront`, `queueRear`, `count`, `next`, and `prev` pointers.
   - `enqueue()` inserts in priority order using the `beforeThis` pointer technique from **Chapter 8 (Slides 16–20)**.
   - Because the queue is maintained in descending priority order, **`peekNext()` is $O(1)$** and **`extractNext()` (dequeue from `queueFront`) is $O(1)$**!
   - Supports bidirectional display: `atFromFront()` (`queueFront -> queueRear`, Highest to Lowest priority) and `atFromRear()` (`queueRear -> queueFront` via `prev`, Lowest to Highest priority), matching **Chapter 10 Class Activity 2**.
2. **Automatic FCFS Tie-Breaking for Equivalent Processing Conditions**:
   - When two requests share the same `priorityScore`, walking past existing nodes where `hasHigherPriority(beforeThis->info, req)` is true places the later request *behind* earlier requests of equal priority, guaranteeing First-Come, First-Served stability.
