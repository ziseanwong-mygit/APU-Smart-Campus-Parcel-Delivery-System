# Task 3 – Collection Counter & Delivery Resource Management (Ong Zinn Hong)

## 1. Files (read in this order)

| File | What it contains |
|------|------------------|
| `Resource.hpp / .cpp` | The `Resource` record, the enums (type, status, service) and the **allocation rule** |
| `ResourceCircularQueue.hpp / .cpp` | **The data structure**: an array-based circular queue (no STL containers) |
| `ResourceManager.hpp / .cpp` | All the logic: register, assign, release, update status, and the error checks |
| `Task3Menu.hpp / .cpp` | Console menu only (input and output) |
| `../main.cpp` | Starts the Task 3 menu (the team's integration main will replace it) |

The program is split into 3 layers: **data structure → logic → menu**. The manager never reads `cin`, so the other tasks can call it directly during integration.

## 2. Data structure: Circular Queue

### Why a circular queue?
- Resources are **reused over and over in rotation**. A counter serves a parcel, becomes free, and serves another one. The brief calls this "repeated or cyclic processing".
- Allocation uses **round-robin**: check the resource at the **front**. Once it gets a job, it moves to the **rear**, so the next job goes to a different resource. The workload is **shared fairly** and no counter is overworked.
- Moving front → rear in a circular array takes just **two index updates** (`dequeue` then `enqueue`). Nothing is shifted, so it is **O(1)**.
- In a normal linear array queue, the space before `front` is wasted after a dequeue. The circular version **reuses the freed slots** with `(index + 1) % MAX_RESOURCES`.
- The number of counters on campus is small and known, so a **fixed capacity** (20) is realistic: the team dataset has 10 resources, leaving room to register 10 more. It also gives a real "full" boundary condition.

### Why not the others?
| Structure | Why it does not fit Task 3 |
|-----------|-----------------------------|
| Normal queue | Slots before `front` are wasted, and rotating would need shifting or reallocation |
| Stack | LIFO: the same resource on top would get every job, which is unfair |
| Priority queue | Resources have no priority. We want fair rotation, not "most urgent first" |
| BST | Good for searching by key, but there is no rotation. With ≤20 resources a linear search is fine |

### Key code
```cpp
rear  = (rear + 1)  % MAX_RESOURCES;   // enqueue: wraps from 9 back to 0
front = (front + 1) % MAX_RESOURCES;   // dequeue: wraps from 9 back to 0
items[(front + position) % MAX_RESOURCES]   // at(position): the i-th item counted from the front
```
- Start state: `front = 0`, `rear = -1`, `count = 0`
- `isEmpty()` → `count == 0`; `isFull()` → `count == MAX_RESOURCES`
- Using a `count` variable avoids the classic confusion where `front == rear` could mean either empty or full.

## 3. Allocation rule (round-robin + type matching)

| Service type | Suitable resource |
|--------------|-------------------|
| Recipient Collection | Collection Counter |
| Campus Delivery | Delivery Personnel |
| Re-delivery | Delivery Personnel |
| Special Handling | Special-Handling Counter |
| Return to Sender | Delivery Desk |

**Algorithm (`assignAutomatic`):**
1. Validate the parcel ID format and check it is not already assigned (duplicate check).
2. Repeat at most `size()` times (one full circle):
   - Look at the **front** resource.
   - If it is the right type **and** Available → give it the job, **rotate it to the rear**, done.
   - Otherwise rotate it to the rear and try the next one.
3. After a full circle with no match, the queue is back in its original order. Report the reason:
   - no resource of that type exists → "No suitable resource"
   - no resource at all is Available → "All resources are occupied"
   - otherwise → "every Collection Counter is occupied or unavailable"

### Trace example (sample data, 3 collection parcels in a row)
```
Start : [CC01, CC02, CC03, DD01, SH01, DP01, DP02]
P1 -> front CC01 matches -> assign -> rotate  : [CC02, CC03, DD01, SH01, DP01, DP02, CC01*]
P2 -> front CC02 matches -> assign -> rotate  : [CC03, DD01, SH01, DP01, DP02, CC01*, CC02*]
P3 -> front CC03 matches -> assign -> rotate  : [DD01, SH01, DP01, DP02, CC01*, CC02*, CC03*]
P4 -> DD01 no, SH01 no, DP01 no, DP02 no, CC01* busy, CC02* busy, CC03* busy
      -> 7 rotations = full circle, back to the same order -> "No suitable resource available"
(* = Occupied)
```
Each collection parcel went to a **different** counter. That is the fairness round-robin gives.
Option 2 in the menu shows the array `front index` and `rear index`, so you can show the wrap-around live: after many rotations you will see something like `front index 9, rear index 2`.

## 4. Requirement → code mapping

| Brief requirement | Function | Menu |
|-------------------|----------|------|
| 1. Register & maintain resources | `registerResource`, `updateLocation`, `removeResource` | 1, 8, 9 |
| 2. Display availability (with current parcel) | `showAllResources`, `countByStatus` | 2 |
| 3. Assign parcel/request by allocation rule | `assignAutomatic` (round-robin), `assignToChosen` | 3, 4 |
| 4. Update resource status, keep assignment consistent | `updateStatus`, `releaseResource` | 5, 6 |
| 5. Exceptions | see table below | – |
| Output: current resource handling each request, utilisation | `reportScreen`, `findByParcel` | 7, 10 |

## 5. Exceptions handled (brief section 5)

| Exception | Where | Message example |
|-----------|-------|-----------------|
| All resources occupied | `assignAutomatic` | "All resources are currently occupied or unavailable…" |
| No suitable resource available | `assignAutomatic` | "No suitable resource: no Delivery Desk is registered…" |
| Resource becomes unavailable during processing | `updateStatus` (Occupied → Unavailable/Maintenance) | Parcel is **automatically moved** to another suitable resource, or a warning is shown if none is free |
| Invalid Resource ID | every function that takes an ID | "Invalid Resource ID: ZZ99 does not exist." |
| Selecting an unavailable resource | `assignToChosen` | "Cannot select CC01: it is currently Occupied." |
| Duplicate active assignment | `validateJob` | "parcel P1001 is already being handled by CC01" (same check for request ID) |
| Invalid release | `releaseResource` | "Invalid release: DP01 is Available and is not handling any parcel." |
| Invalid update | `updateStatus` | same status again; setting "Occupied" without a parcel is refused |
| Extra: queue full / empty | `registerResource`, `assignAutomatic` | "maximum of 20 resources reached (circular queue is full)" |
| Extra: wrong type chosen manually | `assignToChosen` | "DD01 is a Delivery Desk, but Recipient Collection needs a Collection Counter." |
| Extra: removing a busy resource | `removeResource` | "Cannot remove CC01: it is handling parcel …" |

**Consistency rules** (requirement 4, "assignment information must remain consistent"):
- Status `Occupied` ⇔ the resource has a `currentParcelId`. You can only become Occupied by being assigned a parcel.
- Occupied → Available counts as a **release**, so the transaction counter goes up.
- Occupied → Unavailable/Maintenance clears the job from that resource and re-assigns it, so a parcel is never "stuck" on a broken counter.

## 6. Time complexity (n = number of resources, max 20)

| Operation | Big-O | Why |
|-----------|-------|-----|
| enqueue / dequeue / peekFront / rotate / at(i) | O(1) | only index arithmetic |
| isEmpty / isFull / size | O(1) | uses `count` |
| registerResource | O(n) | duplicate-ID check with `findById` |
| findById / findByParcel / findByRequest | O(n) | linear search |
| assignAutomatic | O(n) | at most one full circle of rotations, plus the O(n) duplicate check |
| releaseResource / updateStatus | O(n) | due to `findById` (the update itself is O(1)) |
| removeResource | O(n) | dequeue everything once, re-enqueue all except the removed one |
| Space | O(MAX_RESOURCES) | fixed array |

## 7. Limitations and possible improvements
- **Fixed capacity** (20). Fine for campus counters, but it would need resizing for a bigger site.
- **Search is linear O(n)**. That is fine for n ≤ 20. For hundreds of resources a hash table or BST indexed by ID would be faster.
- **Removing from the middle is O(n)**, because a queue only supports removal at the front.
- If no resource is free, the parcel is **not stored in a waiting line**. Staff must try again after a release. A waiting queue could be added as an improvement.

## 8. Technical challenge (for the presentation)
**Challenge:** in round-robin, how do you keep the fairness order but still skip resources that are busy or the wrong type, without looping forever?
**Solution:** rotate exactly `size()` times at most. If a match is found, rotate it once more so it goes to the rear (it waits for its next turn). If none is found, `size()` rotations bring the queue back to its exact original order, so a failed search does not disturb the fairness order.

**Challenge 2:** a resource breaking down while it holds a parcel.
**Solution:** `updateStatus` saves the parcel/request, clears the resource, then calls the same `assignAutomatic` to move the job. Re-using the function means the duplicate check and type rule are applied again automatically.

## 9. Integration points with other tasks
How Task 3 works inside the integrated system (`main.cpp`):
- **Task 1 / Task 2 check the job first.** `validateJob` calls `externalJobCheck` (defined in `main.cpp`). It refuses a parcel that is not registered in Task 1 or is already finished, and a request that does not exist in Task 2, belongs to another parcel, or is not Pending or Processing.
- **Task 2 uses Task 3 to dispatch.** Starting a request assigns a resource (`assignAutomatic` or `assignToChosen`); completing, returning or cancelling it releases the resource.
- **Task 3's own menu updates the others.** When the Task 3 menu returns, `main.cpp` compares the resources before and after. Task 2 requests are completed, re-pointed or warned about, and every change is logged to Task 4 with a Staff ID.
- **Task 1 closing a parcel frees the resource.** If a parcel becomes Collected, Returned, Missing or Cancelled in Task 1, the request is closed and the resource is released here.
- **Task 4 undo** puts a resource back through `ResourceManager::restoreStatus`, together with the parcel and request.
- **Resources.csv belongs to Task 3.** `loadFromCSV` registers each resource, restores its status and transaction count; `saveToCSV` writes it back. No other module writes this file.

## 10. Build & run
Build the whole system from the repository folder with one command, for example `cl /EHsc /std:c++17 main.cpp`, then run `main.exe` and choose **3** in the main menu. `Resources.csv` is loaded automatically. Option **11** refuses because resources already exist; that is on purpose, so fake data never mixes with the real dataset.

## 11. Suggested demo order (about 5 min, with the team Resources.csv)
Loaded state: CC01 and CC02 Available; CC03 Occupied; 10 of 20 places used in the queue.
1. **2** display: point out the front and rear index and the statuses loaded from the CSV.
2. **3** assign two collection parcels (for example P1001 and P1016, service 1). **2** shows they went to CC01, then CC02, and moved to the rear (round-robin).
3. **3** a third collection parcel (P1017): "No suitable resource available" (CC03 is already occupied).
4. **3** P1001 again: duplicate assignment error. **3** P9999: "not registered in Task 1".
5. **4** choose an occupied counter: "cannot select" error.
6. **5** release CC01: its transaction count goes up by 1 (4 to 5 with the team dataset).
7. **6** set an occupied counter to Maintenance: its parcel is moved automatically.
8. **10** report: current assignments and utilisation percentage.
