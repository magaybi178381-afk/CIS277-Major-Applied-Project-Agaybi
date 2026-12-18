# CIS277-Major-Applied-Project: DeskQueue: live dispatch queue for a campus help desk -Agaybi

## Project Overview and Chosen Pathway

**Pathway B: original project.**

**User:** a help desk dispatcher who sends staff to the busiest room. Request counts change all morning, rooms close, and new rooms appear, so a queue that only supports "take the top" is not enough.

**What it does:** DeskQueue is a C++23 command-line tool. It loads rooms from a CSV file and lets the dispatcher add, update, remove, peek and take rooms. Priority is: more open requests first, then the earlier case-sensitive location, then the smaller room ID.

**What works:** everything listed above, with error messages for bad input. Not done: saving the queue back to a file, a graphical interface, and the recorded walkthrough (see Demonstration).

## Initial Plan and Success Criteria

The full plan is in PLAN.md. It was written before the implementation. The starting point was my finished lab heap (buildRoomHeap, takeBusiest); everything in this repository is new code.

Success criterion	Result
1. Heap property and ID-to-index map valid after every operation	Met (valid() is checked after every operation in the random test)
2. 3000 random operations agree with an oracle, including ties	Met (test 6)
3. Invalid commands print ERROR: and leave the queue unchanged	Met (test 4, 15 bad commands)
4. update at n = 100,000 at least 100x faster than the baseline	Met (about 13,000x, see below)
5. At least five documented tests pass from one command	Met (6 tests, python run_tests.py)
   
## Data Structures, Algorithms, and Design Decisions
**Concepts used:** (1) a binary max-heap stored in an array, (2) hashing, and (3) algorithm analysis.

The nontrivial component is DispatchQueue in src/DispatchQueue.cpp, an indexed max-heap:

heap_ is a std::vector<Room> that holds the heap.
pos_ is a std::unordered_map<unsigned, size_t> from room ID to the room's index in heap_.
swapAt is the only function that moves records, and it also updates pos_, so the two structures cannot drift apart.
siftUp and siftDown are iterative.
repair(i) sifts up if the changed record now outranks its parent, otherwise sifts down. update and remove both use it, because a changed or relocated record can need to move in either direction.
assign (used by load) builds the heap bottom-up from the last parent to the root, in O(n).
valid() checks the heap property and that every record's index in pos_ is correct. The tests call it.

**How it supports the application:** update 24 10 finds room 24 through pos_ in O(1) expected time and repairs the heap in O(log n). Without the index the dispatcher's most common action would need a scan.

**What the libraries do:** std::unordered_map provides the hash table and std::vector the storage. I implemented the comparison, sift-up, sift-down, bottom-up build, remove and the index bookkeeping myself. No std::priority_queue or heap algorithms are used. src/Cli.cpp handles command parsing, and std::from_chars rejects negative, non-numeric and overflowing numbers.

## My Contribution / Team Contributions

Solo project. Student: Marc Agaybi. All files in src/, tests/, bench/, data/, docs/, PLAN.md and run_tests.py are my project work; see the AI statement below for how AI was involved.

## Setup and Run Instructions

**Requirements:** a C++23 compiler (tested with g++ 13.3 on Linux) and Python 3 for the test script. No other dependencies, accounts or network access.

**Build and run (from the repository root):**

g++ -std=c++23 -Wall -Wextra -pedantic -Isrc src/DispatchQueue.cpp src/Cli.cpp src/main.cpp -o deskqueue
./deskqueue data/rooms.csv

On Windows with MSVC: cl /std:c++latest /EHsc /Isrc src\*.cpp /Fe:deskqueue.exe.

Then type commands (help lists them). You can also pipe a script and echo the commands:

./deskqueue --echo < data/demo_commands.txt

**Sample input:** data/rooms.csv has one id,location,open_requests row per line (# lines and blank lines are ignored). The data is made up and safe to share.

Command	Effect	Cost (n = rooms in queue)
load <file>	replace the queue (all-or-nothing)	O(n)
add <id>,<location>,<requests>	insert a new room	O(log n)
update <id> <requests>	change a room's count	O(log n) expected
remove <id>	delete any room	O(log n) expected
take [n]	dispatch the n busiest rooms	O(log n) each
peek, size	inspect	O(1)

## Tests and Results

Run all tests with python run_tests.py (or python3 on macOS and Linux), from the repository root. It builds tests/test_deskqueue.cpp and runs it.

#	Category	Input / setup	Expected	Actual	Result
1	Main workflow	load data/rooms.csv, then take 3	Loaded 7 rooms, then 10 | Library | 9, 11 | Cafeteria | 7, 52 | Media Center | 6; size 4	same	PASS
2	Normal	load; update 24 10; peek; update 24 0; peek	Updated 24: 2 -> 10, top is room 24, Updated 24: 10 -> 0, top is room 10	same	PASS
3	Boundary	take and peek on an empty queue; add 0,,0 (empty location, zero requests); two rooms with UINT_MAX requests and equal location plus a smaller-count room	No rooms waiting; 0 |  | 0; ties dispatched by ID (1 before 2)	same	PASS
4	Invalid input	15 bad commands: duplicate ID, abc as ID, -5, a count over 32 bits, missing field, unknown ID for update and remove, wrong argument counts, take 0, unknown command, missing file, CSV with a duplicate ID, CSV with a non-number	every reply starts with ERROR:; size still 7 and top still room 10	same	PASS
5	Regression	heap [100,50,90,40,30,80,70]; remove the 40	heap stays valid; take 6 returns 100, 90, 80, 70, 50, 30	same	PASS
6	Regression / changed input	3000 seeded random add/update/remove/take operations over IDs 0 to 199, counts 0 to 19 (many ties)	every result matches a simple oracle; valid() true after each step	same	PASS

**Final output: 6/6 tests passed.**

**Problem investigated:** when removing from the middle of a heap, the last record is moved into the hole. I suspected it can outrank the hole's parent, so repairing only downward would be wrong. Test 5 builds exactly that case (the 70 replaces the 40 under the 50). To check that the tests would notice, I temporarily changed repair to always sift down. Tests 2, 5 and 6 then failed (for example, "invariants broken at step 610" in the random test, and update 24 10 left room 10 on top). With the real repair, all pass, so the test can detect this bug.

**Before/after for the enhancement:** see the baseline comparison below.

## Demonstration
Repeatable transcript: docs/demo_transcript.txt (made by running ./deskqueue --echo < data/demo_commands.txt). It shows load, peek, take, update, add, remove, an error and draining the queue.
Recorded 3 to 5 minute walkthrough: NOT YET RECORDED. Link: ADD LINK HERE. Show the transcript commands, point to swapAt and repair in src/DispatchQueue.cpp, and run python run_tests.py.

## Complexity, Tradeoffs, and Limitations

**Input size:** n is the number of rooms currently in the queue.

**Important operation:** update. It looks up the room in the hash index (O(1) expected), changes the count, then repair moves it up or down along one root-to-leaf path: O(log n) comparisons and swaps, O(1) extra records. Worst case is O(n) only if the hash table degenerates, which is not expected with integer IDs.

**Space:** O(n) for the heap plus O(n) for the hash table. The table adds roughly another pointer-sized entry or two per room. Build from a file is O(n) time.

**Baseline comparison (measured)**. The baseline is an unindexed heap: find the room with a linear scan, change it, then rebuild the whole heap with std::make_heap (O(n) per update). Conditions: 1000 random updates per run on random counts 0 to 999,999, best of 3 runs, g++ -O2, one core in a Linux container (bench/bench.cpp, output in docs/benchmark.txt). Both versions ended with the same top room.

n	indexed heap (ms)	scan + rebuild (ms)	speedup
1,000	0.042	14.1	332x
10,000	0.052	172.2	3,328x
100,000	0.162	2,103.5	12,984x

The speedup grows with n, as the O(n) vs O(log n) analysis predicts. These are numbers from one machine and one run, not general claims.

**Alternative designs:**

Unindexed heap with linear scan: less memory and simpler, but update and remove are O(n) (the baseline above).
std::set ordered by priority: O(log n) for every operation, but it uses more memory per room and was not allowed as the core structure for the earlier lab.
Lazy deletion: push a new entry on update and skip stale ones on take. It is simpler, but the heap grows with every update.

**Limitations:** in memory only (no saving), single-threaded, IDs and counts are 32-bit unsigned numbers, no newlines inside locations, and the hash table uses more memory than the plain array of the lab. take has no undo.

## AI Use and Reflection
**Tools and use:** Claude was used to propose the project idea, and assisted in drafting the first version of all the code in src/, tests/ and bench/, and the sample data.
Most significant AI-generated components: DispatchQueue (the indexed heap and repair), the randomized oracle test, and the benchmark.
**Accepted / changed / corrected / rejected: **Corrected: I tested the the first version of remove on onlinegdb and it only sifted down. I tested a case where the last heap record is moved into a hole and outranks the hole's parent, saw the heap property break, and fixed it with repair, which sifts up or down as needed. I confirmed the test catches the bug by temporarily removing the fix and watching tests 2, 5 and 6 fail.
Verification: I ran python run_tests.py (6/6), the mutation check described above, the demo transcript and the benchmark.
**What I learned and still need to practice:** why remove needs sift-up as well as sift-down, and how to explain the hash index.
## Sources and Credits
Heap sift-down idea: course lesson "Heap Sort with Seven Numbers" and my Assignment 8 lab (RoomDispatch.cpp).
Starter tie-breaking order: Assignments 6 and 7 (RoomRecord, case-sensitive location then ID).
C++ standard library: std::vector, std::unordered_map, std::from_chars; the test and benchmark also use std::map, std::mt19937 and std::make_heap (benchmark baseline only).
Sample data is invented.
