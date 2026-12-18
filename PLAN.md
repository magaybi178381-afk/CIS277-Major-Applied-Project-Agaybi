# Plan (written before implementation)

## Pathway: B, original project.

**Starting state**: I have finished the Assignment 8 lab (array max-heap with buildRoomHeap and takeBusiest). This project is new code that reuses the heap idea and adds new features. Nothing else exists yet.

**Problem and user:** A campus help desk dispatcher sees request counts change all morning. They need to ask "which room should I send staff to next?" while counts go up and down, rooms close, and new rooms appear. A plain heap can only take the top; it cannot change a room that is in the middle of it without scanning.

**Core features (DeskQueue, a C++23 command-line tool):**

1. Load rooms from a CSV file (bottom-up heap build).
2. add, update <id> <count>, remove <id>, take [n], peek, size.
3. Clear error messages for bad input; the queue is never left in a broken state.

**Two CIS 277 concepts:**

1. Priority queue as an array-based binary heap (trees, sift-up, sift-down).
2. Hashing: an unordered_map from room ID to heap index, so update and remove find a room in O(1) expected time.
3. Algorithm analysis: complexity argument plus a measured benchmark.

**Nontrivial component:** DispatchQueue (src/DispatchQueue.cpp), an indexed max-heap where every swap also updates the index. update and remove repair the heap by sifting up or down as needed.

**Success criteria:**

After every operation the heap property and the ID-to-index map are both valid (checked by valid()).
A 3000-operation randomized test (adds, updates, removes, takes) always agrees with a simple oracle, including ties.
All invalid commands print ERROR: ... and leave the queue unchanged.
update at n = 100,000 is at least 100x faster than the baseline (linear scan + full heap rebuild), measured.
At least five documented tests pass from one command.

**Milestones:** (1) plan, (2) indexed heap + unit checks, (3) CLI + CSV loading, (4) tests, (5) benchmark, (6) README, demo transcript and recorded walkthrough.
