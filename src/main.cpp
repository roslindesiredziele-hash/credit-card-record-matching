#include <chrono>
#include "MatchingAlgorithms.h"

#include <iostream>
#include <fstream>
#include <vector>
#include <filesystem>
#include <stdexcept>

using namespace std;

double MeasureMergeSort(
    const vector<CardRecord> &dump1,
    const vector<CardRecord> &dump2,
    int repetitions)
    {
    double totalTime = 0.0;

    for (int i = 0; i < repetitions; i++)
        {
        const auto start = std::chrono::steady_clock::now();

        MergeSortBasedMatch(
            dump1,
            dump2);

        const auto end = std::chrono::steady_clock::now();

        totalTime +=
            std::chrono::duration<double, std::milli>(end - start).count();
        }

    return totalTime / repetitions;
    }

double MeasureLinearSort(
    const vector<CardRecord> &dump1,
    const vector<CardRecord> &dump2,
    int repetitions)
{
    double totalTime = 0.0;

    for (int i = 0; i < repetitions; i++)
    {
        const auto start = std::chrono::steady_clock::now();

        LinearSortBasedMatch(
            dump1,
            dump2);

        const auto end = std::chrono::steady_clock::now();

        totalTime +=
            std::chrono::duration<double, std::milli>(end - start).count();
    }

    return totalTime / repetitions;
}

bool SameMatches(const vector<CardRecord>& left, const vector<CardRecord>& right)
{
    if (left.size() != right.size())
        return false;

    for (size_t i = 0; i < left.size(); ++i)
    {
        if (left[i].cardNumber != right[i].cardNumber ||
            left[i].expiryDate != right[i].expiryDate ||
            left[i].verificationCode != right[i].verificationCode ||
            left[i].pin != right[i].pin ||
            left[i].issuingNetwork != right[i].issuingNetwork)
            return false;
    }

    return true;
}

int main()
    {
    vector<CardRecord> dump1;
    vector<CardRecord> dump2;

    try
        {
        // The input and output files live in data/. Create the directory
        // before loading so the documented setup works from a fresh clone.
        std::filesystem::create_directories("./data");

        dump1 = LoadCSV("./data/carddump1.csv");
        dump2 = LoadCSV("./data/carddump2.csv");

        if (dump1.size() < 20000 || dump2.size() < 20000)
            {
            throw runtime_error("Both input CSV files must contain at least 20,000 data records.");
            }

        // Verify the real-data matching path once, outside the timed benchmark.
        // The first dump's order is the assignment precondition; only the second
        // dump is sorted by either implementation.
        const auto mergeCheck = MergeSortBasedMatch(dump1, dump2);
        const auto countingCheck = LinearSortBasedMatch(dump1, dump2);

        if (!SameMatches(mergeCheck, countingCheck))
            {
            throw runtime_error("Merge Sort and Counting Sort produced different reconstructed records.");
            }

        cout << "Verified matching on " << mergeCheck.size()
             << " records: both algorithms produced identical results.\\n";
        }
    catch (const std::exception& error)
        {
        cerr << "Input or matching verification failed: " << error.what() << "\\n";
        return 1;
        }

    ofstream outfile("./data/data.csv");

    if (!outfile)
        {
        cerr << "Unable to open data.csv\n";
        return 1;
        }

    outfile
            << "Size,"
            << "MergeSortMs,"
            << "CountingSortMatchMs"
            << endl;

    vector<int> sizes =
        {
        5,
        10,
        15,
        20,
        25,
        30,
        35,
        40,
        45,
        50,
        60,
        70,
        80,
        90,
        100,
        200,
        300,
        400,
        500,
        600,
        700,
        800,
        900,
        1000,
        1200,
        1400,
        1600,
        1800,
        2000,
        20000
        };

    for (int size : sizes)
        {
        int repetitions;

        if (size <= 100)
            {
            repetitions = 1000;
            }
        else if (size <= 1000)
            {
            repetitions = 200;
            }
        else if (size <= 2000)
            {
            repetitions = 50;
            }
        else
            {
            repetitions = 10;
            }

        vector<CardRecord> d1(
            dump1.begin(),
            dump1.begin() + size);

        vector<CardRecord> d2(
            dump2.begin(),
            dump2.begin() + size);

        double mergeTime =
            MeasureMergeSort(
                d1,
                d2,
                repetitions);

        double countingTime =
            MeasureLinearSort(
                d1,
                d2,
                repetitions);

        cout
                << "Size: "
                << size
                << " | MergeSort: "
                << mergeTime
                << " ms"
                << " | Counting-sort match: "
                << countingTime
                << " ms"
                << endl;

        outfile
                << size
                << ","
                << mergeTime
                << ","
                << countingTime
                << endl;
        }

    outfile.close();

    cout << "\nBenchmark completed.\n";
    cout << "Results saved to ./data/data.csv\n";

    return 0;
    }
