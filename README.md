# Credit Card Record Matching

[![CI](https://github.com/roslindesiredziele-hash/credit-card-record-matching/actions/workflows/ci.yml/badge.svg)](https://github.com/roslindesiredziele-hash/credit-card-record-matching/actions/workflows/ci.yml)

A C++17 coursework project comparing Merge Sort and Counting Sort for matching two partial record dumps. Public examples and tests use synthetic values only; no real payment-card data is included.

## Matching model

The first input contains visible 12-digit prefixes in the assignment's established row order. The second input contains 4-digit suffixes, expiry dates and PINs in shuffled order. The implementation sorts only the second input by the composite expiry/PIN key, then pairs records by row position and reconstructs the combined number.

The assignment's ordering precondition is important: this algorithm does not independently discover correspondence between arbitrary records. Duplicate expiry/PIN keys are rejected because they make the ordering ambiguous.

## Algorithms

- **Merge Sort:** O(n log n) sorting time and O(n) auxiliary memory.
- **Counting Sort:** O(n + K) time and O(n + K) auxiliary memory, where K = 720,000 for the supported 2024–2029 expiry range and four-digit PIN domain.

Both paths share validation and reconstruction logic.

## CSV input

The loader implements RFC 4180-style field handling:
- quoted fields and commas inside quoted fields;
- doubled quotes inside quoted fields;
- CRLF and LF record endings;
- embedded line breaks inside quoted fields;
- rejection of unterminated quotes, characters after a closing quote, and rows with the wrong number of fields.

The expected header has five columns: card number, expiry date, verification code, PIN and issuing network. The loader skips the header and validates each data row's field count.

## Synthetic test data

A deterministic generator creates reproducible prefix/suffix records from a seed and ensures unique expiry/PIN keys within the supported domain. It is intended for tests and local algorithm experiments, not for generating valid payment credentials or testing payment systems.

## Build and test

Requirements: CMake 3.10+ and a C++17 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The test suite covers reconstruction, sorting, matching equivalence, duplicate-key rejection, invalid keys, empty/unequal inputs, CRLF CSV, quoted commas, escaped quotes, embedded newlines and malformed CSV.

## Benchmark input

The original coursework data is not included. Do not commit or redistribute course-provided or real payment-card data. Use the synthetic generator for reproducible public tests. If using private course files locally, keep them outside version control.

## Project structure

```text
src/
  CardRecord.h
  MatchingAlgorithms.h
  MatchingAlgorithms.cpp
  SyntheticData.h
  SyntheticData.cpp
  main.cpp
tests/
  CreditCardRecordMatching_TDD.cpp
external/
  catch.hpp
```

## Limitations

The matching algorithm depends on the documented row-order relationship between the two inputs and on unique expiry/PIN keys. Counting Sort's O(n + K) bound depends on the fixed, validated key domain.
