# Credit Card Record Matching

[![C++ Build and Test](https://github.com/roslindesiredziele-hash/credit-card-record-matching/actions/workflows/ci.yml/badge.svg)](https://github.com/roslindesiredziele-hash/credit-card-record-matching/actions/workflows/ci.yml)

A C++17 coursework project comparing two approaches to matching partial card-record dumps:

- Merge Sort-based matching: (O(n \log n))
- Counting Sort-based matching: (O(n + k)), where the composite key range is bounded by the documented expiry-date and PIN domain.

The project focuses on algorithm correctness, key construction, matching behavior, and measured performance.

## Build and test

Requirements: CMake 3.10+ and a C++17 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

CMake builds two independent executables:

- `CreditCardRecordMatching_TDD`: Catch2 unit tests.
- `CreditCardRecordMatching_Benchmark`: benchmark application.

The benchmark target is compiled by CI, but the full benchmark is not executed automatically because it depends on the checked-in input datasets and may take longer than a normal correctness job.

## Run the benchmark

Run from the repository root:

```bash
./build/CreditCardRecordMatching_Benchmark
```

On Windows, run the generated executable under the selected CMake configuration directory.

The benchmark reads `data/carddump1.csv` and `data/carddump2.csv`, then writes timing results to `data/data.csv`. It currently evaluates input sizes from 5 through 2,000 records and a 20,000-record case. Both dumps must contain at least 20,000 records.

Both algorithms use `std::chrono::steady_clock` for portable timing. The reported values are arithmetic means across the repetition count selected for each input size.

## Algorithms

### Merge Sort-based matching

Sorts the records by their matching key and combines corresponding records. Its expected time complexity is (O(n \log n)).

### Counting Sort-based matching

Builds a composite integer key from the expiry-date and PIN fields, then uses a counting array to order records. Its time complexity is (O(n + k)), where (k) is the key-space size. The current implementation documents a key range of 720,000.

## Tests

Catch2 tests cover matching behavior, empty inputs, missing matches, duplicate/ambiguous keys, unequal input sizes, and key-related helper functions. The test executable is registered with CTest.

## Continuous integration

GitHub Actions:
1. Configures a Release build with CMake.
2. Builds both the benchmark application and test executable.
3. Runs the Catch2 suite through CTest.

The benchmark executable is compiled in CI so platform-specific errors cannot remain hidden behind a tests-only build.

## Data handling

The benchmark input files contain card-like record fields. The repository does not currently document the dataset's provenance or redistribution permission. Confirm that the data is authorized for public distribution and contains no real payment-card or personal data before keeping it in a public repository.

## Project structure

```text
.
├── .github/workflows/ci.yml
├── data/
│   ├── carddump1.csv
│   ├── carddump2.csv
│   └── data.csv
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
