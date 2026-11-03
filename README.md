# Smart Campus Parcel Collection and Delivery Management System

Course **CT077-3-2-DSTR Data Structures**, Assignment 2 (Lab Evaluation Work #2), Asia Pacific University of Technology and Innovation (APU).
Language: **C++**. Weight: **30 marks** (15 program code + 15 face-to-face Q&A). Group development (4-5 members) with individual evaluation.

## 1. Background

APU receives many parcels every day from different delivery companies. Parcels are received at the campus delivery centre, registered, sorted for collection or delivery, assigned to collection counters or delivery personnel, collected by students or staff, or returned to the sender. During peak periods hundreds of parcels may be processed in a short time.

The team must build **one integrated C++ prototype** that applies suitable data structures and algorithms to manage these operations efficiently, including exceptional situations such as missing parcels, unavailable resources, incorrect collection information and cancelled requests.

## 2. System tasks

The five tasks below must work together as one program and exchange information, not as unrelated programs. (The brief says "four compulsory tasks" but lists five modules; the team treats all five as required.)

| # | Module | Purpose | Key records |
|---|--------|---------|-------------|
| 1 | **Parcel Intake, Sorting and Processing** | Register arriving parcels, maintain and locate records, sort each parcel to its next action, process waiting parcels, update or remove records | Parcel: ID, recipient ID/name, delivery company, type, arrival time, status |
| 2 | **Parcel Service and Collection Management** | Create and manage service requests (collection, delivery, special handling, return, re-delivery); decide which request is handled next | Request: ID, parcel ID, recipient, service type, request time, status |
| 3 | **Collection Counter and Delivery Resource Management** | Register counters and delivery personnel, show availability, assign parcels/requests to suitable resources | Resource: ID, type, location, status, current parcel/request, transactions handled |
| 4 | **Parcel Activity and Record Management** | Record important activities, show parcel history, review earlier activities, undo an appropriate recent activity | Activity: ID, parcel ID, request ID, type, time, previous/new status, staff ID |
| 5 | **Parcel Category Organisation** | Organise parcel records in a tree by a chosen key; insert, search, traverse, update and remove | Parcel: ID, recipient, company, category, service type, status, arrival time |

**Parcel types:** Standard, Large, Fragile, Document, Special-Handling.
**Parcel statuses (brief says "include"):** Received, Pending, Processing, Ready for Collection, Out for Delivery, Collected, Returned, Missing, Cancelled.
**Service types:** Recipient Collection, Campus Delivery, Special Handling, Return to Sender, Re-delivery.
**Resource types:** Collection Counter, Delivery Desk, Special-Handling Counter, Delivery Personnel.

### End-to-end flow the integrated system must support

1. Parcel arrives at the delivery centre.
2. Parcel is registered and its information is maintained.
3. Parcel is sorted/routed for its next action.
4. A service request is created where required.
5. An appropriate service/resource is selected.
6. A collection counter or delivery resource is assigned.
7. The parcel/service is processed.
8. Parcel and request status are updated.
9. The activity is recorded in system history.
10. The parcel is completed, collected, delivered, returned, cancelled, or placed on hold/missing.

## 3. Data structure requirements

The brief does **not** say which structure belongs to which task. The team must choose, and each choice must be justified.

| Compulsory structure | Rule |
|----------------------|------|
| Stack | Must be used |
| Queue | Must be used |
| Circular Queue | Must be used |
| Priority Queue | Must be used |
| Binary Tree or BST | Must be used |

Each one must solve a real system requirement. Demonstrating basic push/pop or insert/delete alone is not enough.

Design considerations named in the brief: how data is stored, inserted, accessed, searched, removed and updated; the required processing order; priority or urgency; repeated or cyclic processing; recent activity and reversal; time and space efficiency; empty, full, invalid and boundary conditions.

## 4. C++ implementation rules

- Implement the required data structures yourself.
- **Not allowed** as substitutes: `vector`, `list`, `stack`, `queue`, `priority_queue`, `deque`, and other built-in container classes used to bypass the learning goal.
- Code should show meaningful identifiers, modular design, comments, clear class/function organisation, validation and error handling, correctness and reasonable efficiency.

## 5. Team and individual requirements

- 4 to 5 members per team; each member implements **at least one task** with a significant, identifiable contribution.
- Assessment is individual. Each member submits an individual recording (about 5 minutes, no slides) that:
  - demonstrates their own functionality,
  - explains the source code, the data structure and its operations, and the algorithms,
  - justifies why the structure and algorithm are appropriate,
  - explains at least one technical challenge and how it was solved.
- In the face-to-face session students may be asked to trace code, explain an operation, discuss time complexity, identify an edge case, explain a design decision, or make a small modification.

### Team workload matrix

Name | Task
|------|------
| Wong Zi Sean | Task 1: Parcel Intake, Sorting and Processing | |
| Lim Shu Ye | Task 2 – Parcel Service and Collection Management Module | |
| Ong Zinn Hong | Task 3 – Collection Counter and Delivery Resource Management Module | |
| Ooi Ker Min | Task 4 – Parcel Activity and Record Management Module | |
| Ong Jyong Vey | Task 5 – Parcel Category Organization Module | |
