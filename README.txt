===============================================================
  P19 CPU Scheduling Simulator — CS 216L Data Structures Lab
  Air University Islamabad
===============================================================

TEAM MEMBERS
  1. Muhammad Faheem ul Hassan  (Roll No: 2501782)
     Owns: Process, ProcessTable, HashTable, FCFS, SimSnapshot,
           MergeSort, FileIO, UndoStack, main.cpp, README
  2. Imman Fatima               (Roll No: 2501781)
     Owns: Queue, CircularQueue, RoundRobin, MLFQ, GanttChart,
           Metrics, ComparisonTable
  3. Maiz Abbas                 (Roll No: 2501793)
     Owns: MinHeap, SJF, PriorityScheduler (aging),
           WorkloadGenerator, data/generate_dataset.cpp, tests

LINKS
  GitHub Repository : <INSERT_GITHUB_REPO_URL_HERE>
  Demo Video Link   : <INSERT_DEMO_VIDEO_URL_HERE>

OFFICIAL COMPILE COMMAND
  Linux / macOS:
    g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o scheduler

  Windows (MinGW):
    g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o scheduler.exe
    (or simply run build.bat)

  Standalone dataset generator:
    g++ -std=c++17 -Wall -Wextra data/generate_dataset.cpp -o generate_dataset

RUN STEPS
  1. Compile using the command above (or run `make`).
  2. Generate the 1,000-process dataset if needed:
       ./generate_dataset 1000 42 uniform data/processes_1000.csv
  3. Run the simulator:
       ./scheduler
  4. On startup, the simulator automatically loads:
       - data/config.txt        (falls back to defaults if missing/corrupt)
       - data/process_table.csv (rebuilds HashTable automatically)
  5. Use menu option 1 to load any CSV file (flexible header, aliases,
     comma/semicolon/tab/space delimiters, CRLF safe, skips bad rows).
  6. Use option 14 to run all 5 schedulers side-by-side with timing,
     best-per-column markers, and an ASCII bar chart.
  7. Results are logged to data/results_log.txt (option 19 to view).
  8. State saves automatically after add/remove/update/clear/undo and on exit.

TESTS
  Compile and run with:
    make tests
    make sanitize
  Documented test cases: docs/TestCases.md

DATA STRUCTURES (100% FROM SCRATCH — NO BANNED STL)
  - Singly Linked List (ProcessTable)
  - Chained Hash Table (HashTable, prime sizing, resize at load >= 0.75)
  - Linked-List FIFO Queue (Queue — used by FCFS & MLFQ levels)
  - Growable Circular Array Queue (CircularQueue — used by Round Robin)
  - Binary Min-Heap (MinHeap — SJF & Priority with aging)
  - Custom MergeSort (index array sorted by arrival, PID)
  - Growable Array Stack (UndoStack — undo add/remove)
  - Growable Slice Array (GanttChart — merges contiguous slices)
