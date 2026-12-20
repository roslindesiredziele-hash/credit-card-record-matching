# Credit Card Record Matching

[![C++ Build and Test](https://github.com/roslindesiredziele-hash/credit-card-record-matching/actions/workflows/ci.yml/badge.svg)](https://github.com/roslindesiredziele-hash/credit-card-record-matching/actions/workflows/ci.yml)

A C++17 coursework project comparing Merge Sort and Counting Sort for matching two partial card-record dumps.

## Matching strategy

The assignment provides two complementary pieces of information:

- The first dump contains the first 12 digits of each card number and is already ordered by increasing expiry date and PIN. Its expiry/PIN columns are not populated.
- The second dump contains the final 4 digits together with expiry dates and PINs, but its records are shuffled.

The matching strategy is based on row position after ordering only the second dump:

1. Preserve the first dump exactly as supplied. Do not sort it or read expiry/PIN fields from it.
2. Sort the second dump by expiry date, then PIN.
3. Pair records at the same index in the two dumps.
4. Reconstruct the 16-digit card number by concatenating the 12-digit prefix and 4-digit suffix.

The CSV card-number fields use hyphens as visual separators and asterisks for the hidden part. Reconstruction removes the hyphens and masking asterisks, validates the visible digit counts, and returns the complete number as 16 digits.

## Algorithms

### Merge Sort matching

MergeSortBasedMatch sorts only the shuffled second dump with Merge Sort, then matches it by index with the unchanged first dump.

- Time: O(n log n) for sorting, plus O(n) for reconstruction; overall O(n log n).
- Auxiliary space: O(n) for Merge Sort.

This implementation is retained as a comparison algorithm. It does not satisfy the assignment's linear-time sorting requirement.

### Counting Sort matching (linear-time assignment path)

LinearSortBasedMatch applies Counting Sort only to the shuffled second dump, then performs the same index-based matching and reconstruction.

The composite key is expiry date followed by PIN. The supported expiry range is 72 months (2024–2029), and a four-digit PIN has 10,000 possible values:

- Key range: K = 72 × 10,000 = 720,000.
- Time: O(n + K).
- Auxiliary space: O(n + K).

For this assignment, K is fixed, so the Counting Sort matching path is linear in n over the stated key domain.

Both implementations reject duplicate expiry/PIN keys in the sorted second dump because those keys do not uniquely determine a matching order.

## Build and test

Requirements: CMake 3.10+ and a C++17 compiler.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

CMake builds:
- CreditCardRecordMatching_TDD: Catch2 unit tests.
- CreditCardRecordMatching_Benchmark: benchmark application.

Tests cover 12+4 digit reconstruction, formatted and unformatted card-number parts, key construction, both sorting algorithms, shuffled second-dump input, preservation of first-dump order, empty input, unequal sizes, invalid keys, and duplicate keys.

## Run the benchmark

The benchmark expects two local input files:

    data/carddump1.csv
    data/carddump2.csv

Obtain the files through the University of Łódź Moodle course page for **Algorithms I, Assignment I, Task 1B**. Create the input directory and place the files at those paths:

    mkdir -p data

The raw files are intentionally excluded from this public repository; do not commit or redistribute them unless the instructor or university explicitly confirms that public redistribution is permitted.

Run from the repository root:

    ./build/CreditCardRecordMatching_Benchmark
    python report/graph.py

The program requires at least 20,000 records in each dump. Before timing, it runs both matching algorithms on the loaded data and verifies that they produce identical reconstructed records. It then writes timing results to data/data.csv. The output labels the second approach CountingSortMatchMs to reflect the algorithm actually measured. Both approaches use std::chrono::steady_clock; reported times are arithmetic means over the configured repetitions. The graph generator reads these exact column names and calculates the first measured input size at which Counting Sort is faster instead of relying on a hard-coded crossover value.

## Dataset provenance and distribution

The course assignment describes the two 20,000-record dumps and the matching task. The files were provided by the instructor through the University of Łódź Moodle platform. This records the source of the coursework input, but it does not establish a public redistribution licence.

The raw CSVs are excluded from the current public repository. The repository retains the algorithm and tests, which use small fabricated records in memory.

**History caveat:** removing files from the current branch does not erase their contents from earlier Git commits, forks, or existing clones. This repository does not rewrite its history. Do not describe the dataset exposure as fully remediated until the old blobs have been dealt with separately if the instructor/university or a security review requires that.

## Project structure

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

## License

MIT. See LICENSE.
