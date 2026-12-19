# P19 CPU Scheduling Simulator — Test Cases & Verification Report

**Course:** CS 216L Data Structures Lab, Air University Islamabad  
**Team:** Muhammad Faheem ul Hassan (2501782), Imman Fatima (2501781), Maiz Abbas (2501793)  
**Build Verified:** `g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o scheduler` (0 errors, 0 warnings)  
**Sanitizer Verified:** `-fsanitize=address,undefined` across all 3 test drivers (`test_structures`, `test_schedulers`, `test_partb`) — **106 total assertions passed, 0 failed, 0 leaks**

---

| ID | Description | Input | Expected Output | Actual Output | Result |
|---|---|---|---|---|---|
| TC-01 | Empty process table | 0 processes loaded; run FCFS | 0 processes, 0 Gantt slices, no crash | `processCount == 0 && gc.size() == 0` | **PASS** |
| TC-02 | Single process | `P1: arr=5, bst=10, pri=2` | `avgWait = 0.00`, `avgTAT = 10.00` | `avgWait = 0.00`, `avgTAT = 10.00` | **PASS** |
| TC-03 | All processes arrive at `t=0` | `P30(bst=2), P10(bst=6), P20(bst=4)` at `t=0` | Snapshot ordered by PID `(10, 20, 30)`; SJF runs `(30, 20, 10)` | Snapshot `(10, 20, 30)`; SJF slices `P30, P20, P10` | **PASS** |
| TC-04 | Duplicate PID rejection | CSV with PID `10` twice (`Alpha`, `DupAlpha`) | Second row skipped with line number reported | `[Line 4] skipped: duplicate PID 10` | **PASS** |
| TC-05 | Malformed CSV, bad values, CRLF & header aliases | Reordered `;` header `BURST_TIME;AT;PID;Name` with `\r\n`, blank line, `bad` burst, `0` burst, `-3` arrival, missing priority | Skips bad lines with line numbers; loads valid rows; missing priority defaults to `0` | Lines 4–7 reported & skipped; 2 valid rows loaded with `priority=0` for `Alpha` | **PASS** |
| TC-06 | Invalid menu input handling | Enter `abc`, `99` at menu prompt | Re-prompts cleanly without crashing or infinite loop | Validated via `getline` + `parseIntStrict`; re-prompted cleanly | **PASS** |
| TC-07 | Hash table automatic resize | Insert 5,500 gapped PIDs into initial table size `11` | Resizes to prime size keeping load factor `< 0.75`; O(1) lookup succeeds | For `n=1000`, `m=1597`, `load=0.626`, `collisions=0`; for `n=5500`, `load < 0.75` and PID `10` found | **PASS** |
| TC-08 | Priority scheduling with aging (starvation demo) | `P1(pri=10, bst=6, arr=0)` + 12 high-priority `pri=1, bst=3` jobs | Without aging `P1` starves until end (`wait=36`); with aging (`3/3`) `P1` runs early | Without aging: `start=36, fin=42, wt=36`. With aging: `start=12, fin=18, wt=12` | **PASS** |
| TC-09 | MLFQ 6-process hand trace | `Q0=4, Q1=8, Q2=FCFS, boost=20` with preemption & boost at `t=20` | Exact finishes `P1=29, P2=6, P3=18, P4=12, P5=16, P6=23`; `avgWt=5.00, avgRsp=1.67` | Exact match on every process finish/wait; `avgWt=5.00, avgTat=9.83, avgRsp=1.67, CS=9` | **PASS** |
| TC-10 | Unseen unsorted 5,500-row CSV with PID gaps | Descending PIDs `38503..10` (step -7), random arrivals/bursts | Loads all 5,500 rows; MergeSort orders by `(arrival, PID)` | All 5,500 rows loaded; 0 skipped; strictly sorted snapshot | **PASS** |
| TC-11 | Persistence across restart | Save `data/process_table.csv` (1,000 rows), exit, restart `./scheduler` | Auto-loads all rows and rebuilds HashTable on startup | `[Persistence] Auto-loaded 1000 process(es) from data/process_table.csv.` | **PASS** |
| TC-12 | Corrupt `config.txt` fallback | `quantum=notanumber`, `mlfq_levels=99`, garbage line | Prints warning, reverts invalid fields to defaults (`q=4, levels=3`) | `[Config] ... invalid fields reverted to defaults.` (`q=4, levels=3`) | **PASS** |
| TC-13 | UndoStack add/remove | Push add of PID `50`, undo; re-add, remove, undo remove | First undo removes from HashTable then ProcessTable; second restores both | Both hash entry and linked-list node removed/restored cleanly | **PASS** |
| TC-14 | Full 1,000-process comparison & quantum sweep | `data/processes_1000.csv` (uniform, seed=42) | Runs all 5 schedulers + RR sweep `q=1..64`, marks best column with `*`, prints bar chart | `SJF` best `avgWt=3183.45*`; `MLFQ` best `avgRsp=1727.28*`; `FCFS` best `maxWt=8769*`, `CS=999*`, `0.12* ms` | **PASS** |

---

### Data Structure Unit Tests (`src/tests/test_structures.cpp`)
- `Queue`: empty, single element, 50-item FIFO, clear — **all passed**.
- `CircularQueue`: empty, single element, 60 wrap-around cycles at capacity 4, resize `4->8->16` while wrapped preserving logical FIFO order — **all passed**.
- `MinHeap`: empty, single, `KEY_BURST` / `KEY_REMAINING` / `KEY_EFFECTIVE_PRIORITY`, PID tie-break, bottom-up `buildHeap`, 1,500 random inserts + heap invariant verification + sorted extraction — **all passed**.
- `MergeSort`: empty, single, duplicate arrivals broken by PID, 500 random processes — **all passed**.
- Memory leak check: `allocs=123, frees=123, leaked=0`.

### Scheduler Verification Tests (`src/tests/test_schedulers.cpp`)
- Two hand-worked 5-process examples (including idle gap, simultaneous arrivals, and PID ties) matched hand calculations exactly.
- Round Robin exact quantum-expiry arrival rule verified (`P1(0-3) -> P2(3-5) -> P1(5-8)`).
- GanttChart merging, idle exclusion from context switches, truncation at 40 slices, and full file export verified.
- Memory leak check: `allocs=182, frees=182, leaked=0`.
