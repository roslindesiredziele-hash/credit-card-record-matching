# Credit Card Record Matching

[![C++ Build and Test](https://github.com/roslindesiredziele-hash/credit-card-record-matching/actions/workflows/ci.yml/badge.svg)](https://github.com/roslindesiredziele-hash/credit-card-record-matching/actions/workflows/ci.yml)

A C++17 coursework project comparing two ways to match partial card-record dumps using expiry date and PIN as a composite matching key.

## Algorithms

### Merge-sort matching

The reference implementation sorts both dumps by the composite key and then compares corresponding records.

- Time: O(n log n)
- Auxiliary space: O(n)

### Counting-sort matching (linear-time assignment path)

The assignment specifies that the first dump is already sorted by expiry date and PIN, while the second dump is shuffled.

The implementation follows that precondition:

1. Check that the first dump is sorted. This validation is O(n); it does not sort the first dump.
2. Apply counting sort to the shuffled second dump using the composite key.
3. Compare corresponding keys, reject duplicates or unmatched records, and reconstruct the full card number.

Counting sort uses a fixed key range of 72 expiry months multiplied by 10,000 four-digit PIN values:

- Time: O(n + K), where K = 720,000.
- Auxiliary space: O(n + K).

Because K is a fixed bounded domain for this assignment, the matching path is linear in the number of records for the stated input domain. It would not be correct to call it O(n) if the key range were allowed to grow with n.

The first-dump sortedness check is important: silently sorting it would reintroduce an O(n log n) step and invalidate the assignment's linear-time comparison.

## Build and test

Requirements: CMake 3.10+ and a C++17 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

CMake builds:
- `CreditCardRecordMatching_TDD`: Catch2 unit tests.
- `CreditCardRecordMatching_Benchmark`: benchmark application.

Tests cover key construction, counting sort, merge sort, matching, shuffled second-dump input, the sorted-first-dump precondition, empty input, unequal sizes, missing matches and duplicate keys.

## Run the benchmark

The benchmark expects two local input files:

```text
data/carddump1.csv
data/carddump2.csv
```

Obtain the files through the University of Łódź Moodle course page for **Algorithms I, Assignment I, Task 1B**, then place them at those paths. They are intentionally excluded from this public repository; do not commit or redistribute them unless the instructor or university explicitly confirms that public redistribution is permitted.

Run from the repository root:

```bash
./build/CreditCardRecordMatching_Benchmark
```

The program requires at least 20,000 records in each dump and writes timing results to `data/data.csv`. The output labels the second approach `CountingSortMatchMs` to reflect the algorithm actually measured. Both approaches use `std::chrono::steady_clock`; reported times are arithmetic means over the configured repetitions.

## Dataset provenance and distribution

The course assignment describes the two 20,000-record dumps and the matching task. The files were provided by the instructor through the University of Łódź Moodle platform. This records the source of the coursework input, but it does not establish a public redistribution licence.

The CSVs contain masked card-number fields and card-security/PIN-like columns. Their synthetic status and permission for public redistribution have not been independently confirmed. For that reason, the raw CSVs are removed from the repository's current tracked files and ignored locally. The repository retains the algorithm and tests, which use small fabricated records in memory.

**Input-schema discrepancy to resolve:** the copy of `carddump1.csv` previously committed in this repository contained 20,000 rows but only the card-number column was populated; the expiry-date, verification-code, PIN, and network columns were empty. That file cannot satisfy the sorted-by-expiry-and-PIN precondition checked by `LinearSortBasedMatch`. The assignment description supplied separately says the first dump is ordered by expiry date and PIN, which conflicts with the committed file's actual schema. The automated tests use small in-memory fixtures and do not establish that the current Moodle download matches this precondition. Do not claim end-to-end validation against the teacher-provided data until the exact downloaded files and their schema have been checked.

**History caveat:** removing files from the current branch does not erase their contents from earlier Git commits, forks, or existing clones. This PR does not rewrite repository history. Do not describe the dataset exposure as fully remediated until the old blobs have been dealt with separately if the instructor/university or a security review requires that.

## Project structure

```text
.
├── .github/workflows/ci.yml
├── data/                 # local course CSVs and generated benchmark output
├── external/
├── report/
│   └── graph.py
├── src/
│   ├── CardRecord.h
│   ├── MatchingAlgorithms.h
│   ├── MatchingAlgorithms.cpp
│   └── main.cpp
├── tests/
│   └── CreditCardRecordMatching_TDD.cpp
├── CMakeLists.txt
└── LICENSE
```

## License

MIT. See [LICENSE](LICENSE).
