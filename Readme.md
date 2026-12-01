# Mini-VectorForge

A lightweight, in-memory vector search engine built from scratch in **C++17**. Mini-VectorForge supports runtime-swappable distance metrics, exact Top-K nearest-neighbor search, an interactive command-line interface, and crash recovery backed by an append-only Write-Ahead Log (WAL).

---

## Key Features

- **In-Memory Vector Storage:** Stores `double`-precision vectors keyed by unique string IDs, enforcing fixed dimensionality on every insert and query. Re-inserting an existing ID updates the vector in place.
- **Pluggable Distance Metrics:** Supports Euclidean (`l2`), Cosine (`cosine`), and Dot Product (`dot`) similarity—all normalized so that a **smaller score always indicates a closer match**.
- **Metric-Agnostic Top-K Search:** Scans stored vectors and returns the `k` closest matches sorted from nearest to farthest without coupling search logic to any concrete distance formula.
- **Write-Ahead Logging & Crash Recovery:** Persists every mutation (`INSERT` / `DELETE`) to disk with monotonically increasing sequence numbers *before* mutating in-memory state, allowing full state reconstruction after a restart.
- **Search Step Observability:** Optional observer hook to trace visited vector IDs and computed distances during a query without cluttering the core search path.

---

## Architecture & OOP Design

The codebase favors **composition over inheritance**, **runtime polymorphism** for interchangeable algorithms, and **strict RAII** for disk resources.

```text
+-------------------------------------------------------------------+
|                     CLI (main.cpp) / Test Suite                   |
+---------------------------------+---------------------------------+
                                  |
                                  v
+-------------------------------------------------------------------+
|                     VectorEngine (Coordinator)                    |
|  - Enforces vector dimensionality                                 |
|  - Coordinates WAL persistence before memory mutation             |
|  - Delegates scoring & ranking to composed components             |
+----------------+----------------+----------------+----------------+
                 |                |                |
                 v                v                v
        +----------------+ +--------------+ +----------------+
        |  VectorIndex   | |  Similarity  | | WriteAheadLog  |
        | (In-Memory Map | |    Metric    | | (Append-Only   |
        |  & Top-K Scan) | | (Polymorphic)| |  RAII Logger)  |
        +----------------+ +------+-------+ +----------------+
                                  |
                 +----------------+----------------+
                 |                |                |
                 v                v                v
          +------------+   +------------+   +------------+
          | L2Distance |   |   Cosine   |   | DotProduct |
          +------------+   +------------+   +------------+
```

### Design Principles Applied

1. **Polymorphism & Factory Creation (`SimilarityMetric`):**
   An abstract base interface defines `compute(a, b)` for vector comparison. Concrete implementations (`L2Distance`, `CosineDistance`, `DotProductDistance`) encapsulate their own math and edge-case checks (such as zero-magnitude vectors in Cosine distance), while `StringToMetric()` resolves metric names (`"l2"`, `"cosine"`, `"dot"`) at runtime.
2. **Composition Over Inheritance (`VectorEngine`):**
   Rather than inheriting storage or logging behavior, `VectorEngine` owns its storage index, distance metric, and logger as modular components. Swapping distance metrics or search strategies requires zero changes to the coordinator.
3. **RAII & Non-Copyable Resource Ownership (`WriteAheadLog`):**
   The WAL opens its file stream upon construction, flushes after every appended record, and closes automatically in its destructor. Copy construction and copy assignment are explicitly deleted (`= delete`) to prevent accidental file-handle aliasing.
4. **Durability Ordering:**
   Every `insert` and `remove` appends its operation and sequence number to disk first; memory is only updated once the log entry is safely written.

---

## File Map

```text
vector_forge/
├── headers/
│   ├── types.hpp              # has all the custome datatypes that would be used later
│   ├── similaritymetric.hpp   # Abstract metric interface, L2/Cosine/Dot classes & StringToMetric
│   ├── vectorindex.hpp        # In-memory vector store, Top-K ranking & optional step observer
│   ├── writeaheadlog.hpp      # RAII append-only disk logger & log replay parser
│   └── vectorengine.hpp       # High-level engine coordinator & dimension validation
├── src/
│   ├── vectorindex.cpp        # Storage & Top-K search implementation
│   ├── writeaheadlog.cpp      # Disk serialization, flushing & recovery replay
├   ├── similaritymetric.cpp   # functions for all three similarity metric and the function for generating metric
│   ├── vectorengine.cpp       # Engine operations coordinating WAL, index & metric
│   └── main.cpp               # Interactive text-based CLI entry point
├── tests/
│   └── test_vectorforge.cpp   # Standalone automated unit & integration test suite
└── README.md
```


## Building & Running

### Prerequisites
- A C++17-compatible compiler (`g++` 8+, `clang++` 7+, or MSVC)

### 1. Build and Run the CLI

**Linux / macOS:**
```bash
g++ -std=c++17 -Wall -Wextra -Iheaders src/main.cpp src/vectorengine.cpp src/vectorindex.cpp src/writeaheadlog.cpp -o vectorforge
./vectorforge
```

**Windows (MinGW / PowerShell):**
```powershell
g++ -std=c++17 -Wall -Wextra -Iheaders src/main.cpp src/vectorengine.cpp src/vectorindex.cpp src/writeaheadlog.cpp -o vectorforge.exe
.\vectorforge.exe
```

### 2. Build and Run Automated Tests

The test suite compiles directly against the core engine modules without external third-party test frameworks and returns exit code `0` when all checks pass.

**Linux / macOS:**
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude tests/test_vectorforge.cpp src/vectorengine.cpp src/vectorindex.cpp src/writeaheadlog.cpp -o test_vectorforge
./test_vectorforge
```

**Windows (MinGW / PowerShell):**
```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude tests/test_vectorforge.cpp src/vectorengine.cpp src/vectorindex.cpp src/writeaheadlog.cpp -o test_vectorforge.exe
.\test_vectorforge.exe
```

---

## CLI Command Reference

Once running, the CLI reads commands from standard input:

| Command | Syntax | Description |
| :--- | :--- | :--- |
| **Insert / Update** | `INSERT <id> <v1> <v2> ... <vn>` | Stores a new vector or overwrites an existing ID after logging to disk. |
| **Delete** | `DELETE <id>` | Logs deletion and removes the vector from memory. |
| **Search** | `SEARCH <k> <q1> <q2> ... <qn>` | Prints the top `k` closest vector IDs and scores from nearest to farthest. |
| **Recover** | `RECOVER` | Replays the Write-Ahead Log from sequence `1` to rebuild in-memory state. |
| **Exit** | `QUIT` | Cleanly shuts down the engine, flushes/closes the WAL, and exits. |

### Example Session

```text
> INSERT vec1 1.0 2.0 3.0
OK
> INSERT vec2 4.0 5.0 6.0
OK
> INSERT vec3 1.1 2.1 2.9
OK
> SEARCH 2 1.0 2.0 3.0
1. vec1 (distance: 0.0000)
2. vec3 (distance: 0.1732)
> DELETE vec1
OK
> RECOVER
State recovered from log.
> QUIT
```

---

## Automated Test Coverage

`tests/test_vectorforge.cpp` verifies five core areas:

1. **Distance Metric Accuracy:** Validates `l2`, `cosine`, and `dot` calculations against hand-computed values, plus zero-vector and dimension-mismatch error handling.
2. **Top-K Ranking (`25` Vectors):** Inserts vectors out of order and confirms Top-3 and Top-5 queries return exact IDs sorted ascending by distance.
3. **Mutation Consistency:** Verifies that updating an existing vector ID recalculates rankings and deleting an ID excludes it from future searches.
4. **Boundary & Edge Cases:** Tests querying an empty engine, `k = 0`, `k > N` (clamping safely to stored count), dimension mismatches, empty vectors, and deleting non-existent IDs.
5. **Crash Recovery:** Inserts 5 vectors, deletes 2, destroys the engine instance (closing the WAL via RAII), spins up a fresh engine on the same log file, runs recovery, and confirms identical search results.