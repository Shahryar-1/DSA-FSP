# Module 1 DSA explanation and viva notes

## Architecture and shared records

The queue, heap, stack and hash table are independent. Only RoadGraph depends on LinkedQueue, for BFS. VehicleData.h contains plain data and enums, without owning memory. Every major class has declarations in its own guarded header and method definitions in its own source file. The optional test helper follows the same pattern. No templates, inheritance, third-party DSA code, STL containers or STL algorithms are used.

The hash table owns the authoritative vehicle records. Lane queues store only integer IDs. Emergency requests store an ID plus scheduling metadata, not independent vehicle state. Graph vertices are intersection IDs, not vehicle IDs. Action history stores event snapshots. Using ID 102 consistently lets a future simulator connect these structures without duplicating mutable vehicle state.

## Comparison

| Structure | Stored data | Main operations | Time | Owned memory |
|---|---|---|---|---|
| LinkedQueue | Vehicle IDs | enqueue/dequeue/peek | O(1) | O(n) nodes |
| EmergencyPriorityQueue | EmergencyRequest | insert/extract/peek | amortized O(log n) / O(log n) / O(1) | O(capacity) |
| TrafficActionStack | TrafficAction | push/pop/peek | O(1) | O(n) nodes |
| VehicleHashTable | VehicleData | insert/search/update/remove | expected O(1) at low load, worst O(n) | O(B+n) |
| RoadGraph | Directed weighted roads | add/remove/lookup | O(1) | O(V squared) |
| RoadGraph algorithms | Intersection routes | BFS/Dijkstra | O(V squared) | O(V) extra |

Here n is the element count of the structure, B the bucket count, and V the intersection count. Queue and stack clear/display cost O(n). Heap clear is O(1), display O(n), and a growth insertion is O(n). Hash clear/display cost O(B+n). Graph display/initialization cost O(V squared); graph destruction releases one matrix allocation. All getSize/isEmpty operations are O(1).

## LinkedQueue

**Purpose and selection.** Lane departures should follow arrival order (FIFO). A linked queue can grow one node at a time without shifting an array. Each lane will have its own instance in Module 2.

**Manual implementation and variables.** Each node has an integer vehicleId and a next pointer. `front` points to the oldest node, `rear` to the newest, and `size` records how many exist. Empty means both pointers are null and size is zero.

**Insertion and deletion.** Enqueue allocates a node, links the old rear to it, and moves rear. For the first insertion it also sets front. Dequeue saves front's data, moves front, and deletes the old node. Removing the last node also resets rear. Peek only copies the oldest ID. Both ends are directly accessible, so these operations cost O(1). Clear repeatedly dequeues; the destructor calls clear.

**Dry run.** Enqueue 101, 102, 103 gives `front -> 101 -> 102 -> 103 <- rear`. Dequeue returns 101, leaving 102 then 103. After two further removals both pointers are null. Enqueue 104 correctly creates a new one-node queue.

**Module 2.** Enqueue a registered vehicle ID when it joins a lane; dequeue when a later simulator authorizes departure. Resolve the ID through the hash table. The queue itself does not check registration, prevent duplicate membership or move a vehicle.

## EmergencyPriorityQueue

**Purpose and selection.** Emergency scheduling needs the strongest outstanding request without sorting every request. A max heap provides efficient root access, insertion and removal. This schedules requests; it does not physically overtake vehicles in a lane.

**Manual implementation and variables.** `requests` owns an array, `size` counts live entries and `capacity` counts available slots. Parent index is `(i-1)/2`; children are `2*i+1` and `2*i+2`. Each parent must rank at least as high as its children. The array is not globally sorted.

**Ordering.** Compare higher priority first, then smaller requestTime, then smaller sequenceNumber. Sequence numbers come from the caller. When all keys match, either request may be returned first. Vehicle ID is payload, not an extra tie breaker.

**Operations.** Insert appends and sifts upward. Extract copies the root, replaces it with the last live entry, reduces size, and sifts downward through the stronger child. Peek copies index zero. Full capacity doubles into a newly allocated array; records are copied by a loop and old storage deleted. An overflow check prevents signed overflow of the capacity calculation.

**Complexity and memory.** Height is O(log n), so heap adjustment costs O(log n). A growth step costs O(n), giving amortized O(log n) insertion. Peek is O(1). Clear resets size while retaining the array. The destructor deletes the array. Spare capacity is deliberate and reusable.

**Dry run.** Insert `(ID103,p2,t1,s0)`, `(ID102,p3,t2,s1)`, `(ID105,p3,t2,s2)`. Extraction order is 102, 105, 103. Request 102 beats 105 by sequence and both beat 103 by priority. An earlier p3 request would beat both, regardless of sequence.

**Module 2.** Register ambulance requests with priority 3, fire trucks with 2, and normal traffic with 1 if required. After extracting, verify the referenced record still exists and decide safe signals in Module 2. This class neither removes stale requests automatically nor executes signal control.

## TrafficActionStack

**Purpose and selection.** The newest traffic action should be easy to inspect. LIFO history naturally uses a stack. It stores records only and does not implement undo.

**Manual implementation and variables.** Each node contains a TrafficAction and a next pointer. `top` points to the newest node; `size` counts nodes. Push prepends a node. Pop advances top and deletes the removed node. Peek copies its record without removal. All three cost O(1). Clear and display walk the nodes in O(n); storage is O(n). The destructor releases every node.

**Dry run.** Push action 1 (vehicle generated), action 2 (road updated), action 3 (emergency registered). Peek returns 3. Pop returns 3, then 2, then 1. The next pop returns false and leaves the output unchanged.

**Module 2.** Push an event after a successful operation. Inspect recent actions for a future dashboard or debug report. Removing a history record has no effect on a vehicle, road or signal.

## VehicleHashTable

**Purpose and selection.** Find a vehicle by unique integer ID without scanning all vehicles under normal load. Separate chaining handles collisions using familiar linked-list operations.

**Manual implementation and variables.** `buckets` is an owned array of Node pointers, `bucketCount` is a fixed positive count, and `size` is the total record count. A node stores VehicleData (including the key vehicleId) and next. There is no redundant second copy of the ID. The hash function is `vehicleId % bucketCount`. Reject negative IDs before applying modulo or indexing.

**Insertion, lookup and update.** Insert first checks for an existing ID, then prepends a node. Search walks the selected chain and copies a matching record to the caller. Contains uses the same lookup. Update replaces an existing record with the same key and never silently inserts a missing key.

**Deletion and cleanup.** Remove tracks previous and current nodes. Removing a chain head changes the bucket pointer; removing another node changes previous->next. Delete the detached node and decrement size. Clear walks all buckets and releases all nodes, then resets the heads. The destructor also deletes the bucket array.

**Complexity and memory.** With well distributed keys, expected chain length is load factor n/B. Lookup and mutation are O(1+n/B); commonly described as expected O(1) at bounded load. If all IDs collide, they become O(n). Insertion also searches to reject duplicates, so it shares this worst case. Storage is O(B+n). This version keeps B fixed and does not rehash.

**Dry run.** With B=3, inserting IDs 0, 3, 6 creates bucket 0 as `6 -> 3 -> 0`. Removing 3 reconnects 6 to 0. Removing 6 changes the bucket head to 0. A duplicate 0 insertion fails. Updating 0 changes its record, not its identity.

**Module 2.** Treat this as the main record store. Search produces a copy: modifying that local copy does not change the stored record until update is called. Validate intersection IDs, type, time fields and queue membership in Module 2.

## RoadGraph

**Purpose and selection.** Intersections are vertices and roads are weighted directed edges. An adjacency matrix is simple to print, inspect and explain for a small university network. Its O(V squared) memory is acceptable for six sample intersections; it is less suitable for a large sparse city graph.

**Manual implementation and variables.** `vertexCount` is configurable from 1 through 1024, with invalid values replaced by 6. `matrix` owns a flat array of V*V integers; edge (from,to) is at `from*V+to`. The cap bounds allocation/index arithmetic and maximum path costs. Zero means no road. Self roads are rejected. A vertex has distance zero to itself even though the diagonal contains no road.

**Road operations.** Validate both IDs and positive weight, then write one cell. addBidirectionalRoad writes both directions after validation through addRoad. addRoad replaces an existing weight. Removal returns false if no edge exists and removes one direction only. hasRoad/getRoadWeight reject invalid IDs; the latter returns bool and writes a weight output only when an edge exists.

**BFS.** Allocate visited flags, enqueue the start and mark it immediately. Repeatedly dequeue a vertex, append it to output, and scan all columns of its matrix row. Mark and enqueue an unvisited neighbor when an edge exists. Marking on enqueue prevents repeated visits even in cycles. Ascending column order makes the demonstration reproducible. BFS visits reachable vertices only, including a lone isolated start. It does not find the minimum weighted cost.

**Dijkstra.** Maintain a distance array, a visited array and a predecessor array. For simple ownership these are three V-entry slices of one long long allocation; the flag slice contains only 0 or 1 and the parent slice contains -1 or a vertex ID. Distances start at LLONG_MAX (internal unreachable state), except source=0. A manual linear scan selects the closest unsettled reachable vertex. Mark it visited, then relax each positive outgoing road: if current distance plus weight improves a neighbor, update distance and predecessor. Positive weights make a settled distance final. Stop when the destination is settled or no reachable unsettled vertex remains.

**Reconstruction and outputs.** Walk predecessors from destination backward into outputPath. Reverse the populated portion using pairwise swaps. A caller must provide at least V integers and explicitly pass capacity. Source=destination returns one vertex and cost zero. Invalid input or an unreachable destination returns false and resets length and distance to zero; no ambiguous sentinel is returned as a successful cost. Distance uses long long, so even (V-1)*INT_MAX fits within its range at the documented vertex limit.

**Complexity and memory.** Each visited vertex scans V neighbors, so BFS is O(V squared). Dijkstra performs up to V selection scans and V row scans, also O(V squared). Temporary flags, queue, distances and predecessors use O(V) extra memory. The persistent matrix uses O(V squared).

**Dry run.** Roads: 0->1(4), 0->2(1), 2->1(2), 1->3(1), 2->3(7), 3->4(3), and 4<->5(2). BFS from 0 visits `0 1 2 3 4 5`. Dijkstra first sets d1=4,d2=1; settles 2 and improves d1=3,d3=8; settles 1 and improves d3=4; then d4=7,d5=9. The final route is `0 2 1 3 4 5`, cost 9. Removing 2->1 changes the best path to `0 1 3 4 5`, cost 10. An isolated vertex is omitted from other vertices' BFS output and unreachable by Dijkstra.

**Module 2.** Build intersections once, add/update roads, allocate a route array using getVertexCount, and call dijkstra with source/destination from the vehicle record. No movement or signal logic runs here. Recalculate routes after road edits when the future engine needs it.

## Memory ownership and errors

Every owning class releases its heap allocations in its destructor, with iterative cleanup rather than recursion. Copy construction/assignment are deleted to prevent two objects owning the same pointers. Pass objects by reference. Caller arrays remain caller-owned. Empty/missing operations return false; output values remain unchanged except documented graph length/distance resets. Queue and stack permit arbitrary records because simulator policy belongs in Module 2. Memory exhaustion is exceptional through standard new; this educational module does not implement allocation-failure recovery. There is no persistence or concurrent access support.

The explicit display functions are debug conveniences. Insert, delete, lookup and algorithms do not print. Presentation lives in demo files, and PASS/FAIL reporting lives in tests. Tests exercise empty states, ordering, reuse, rejection rules and destructor ownership, but only actual execution and suitable memory tools can establish runtime results. Read Verification.md for the observed environment restriction.

## Module 2 call sequence

1. Construct RoadGraph, VehicleHashTable, one LinkedQueue per lane, EmergencyPriorityQueue and TrafficActionStack.
2. Validate a new VehicleData and insert it into the hash table. Only after success enqueue its ID into one lane and record a generated action.
3. For an emergency, insert a request using the same vehicle ID, a valid priority and a caller-maintained sequence counter. Record the event.
4. Search a vehicle, allocate an int route array of getVertexCount entries, and call dijkstra. Read route/cost only if true; delete[] the caller array afterward.
5. Later engine logic decides safe departures. Dequeue the ID, search its record, modify the copy and update the table.
6. When deleting a vehicle, coordinate remaining lane IDs and requests so they do not become stale. This coordination is not hidden inside any DSA class.

## Viva questions

1. **What is FIFO?** First in, first out: the earliest queued vehicle leaves first.
2. **What is LIFO?** Last in, first out: the most recently recorded action is inspected or removed first.
3. **Why keep a queue rear pointer?** It lets enqueue append in O(1) instead of walking the list.
4. **What happens when the final queued node is deleted?** Both front and rear become null and size becomes zero.
5. **Why use a linked stack?** Push and pop need only the head/top and require no shifting or resizing.
6. **What is a binary max heap?** A complete binary tree stored in an array where each parent ranks at least as high as its children.
7. **How does sift-up work?** Compare an inserted item with its parent and swap upward until ordering is restored.
8. **How does sift-down work?** Compare the replacement root with its strongest child and swap downward until ordered.
9. **How are equal emergency priorities handled?** Earlier request time wins, then lower sequence number.
10. **Why is growing heap insertion sometimes O(n)?** A full array requires allocating a larger array and copying all live records.
11. **Is the heap display sorted?** No. It shows array order; only the parent-child heap invariant is guaranteed.
12. **What does BFS use a queue for?** It processes discovered vertices in FIFO order, exploring one reachability layer at a time.
13. **Why mark vertices when enqueuing?** To prevent several parents from enqueuing the same vertex.
14. **Does BFS find the cheapest weighted route?** No. It finds reachability/layers; Dijkstra handles positive weighted costs.
15. **Why does Dijkstra require suitable weights?** Negative edges can improve an already settled distance. This graph requires positive weights.
16. **How is a shortest path reconstructed?** Follow predecessor links backward from destination, then reverse the result.
17. **Why is matrix Dijkstra O(V squared)?** Up to V iterations each perform a V-element selection scan and a V-neighbor relaxation scan.
18. **What is a hash collision?** Different keys map to the same bucket; separate chaining keeps them in a linked list.
19. **What is load factor?** n/B, the number of records divided by buckets; higher load generally means longer chains.
20. **Why reject duplicate vehicle IDs?** A unique key must identify exactly one authoritative record.
21. **Why use delete versus delete[]?** A node is one object, while matrix, heap, workspace and bucket storage were allocated as arrays.
22. **Why disable copying?** Default pointer copies would create shared ownership accidentally and cause double deletion or dangling pointers.
23. **Why return bool with an output parameter?** Failure is explicit without reserving an integer value that could be valid data.
24. **Why separate headers and source files?** Headers expose interfaces; source files isolate algorithm details, helping compilation and debugging.
25. **Why is this not the simulator?** It provides storage/search/route primitives only; movement, signal timing and system coordination belong in Module 2.
