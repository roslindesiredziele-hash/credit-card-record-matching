#include "MatchingAlgorithms.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cctype>

using namespace std;

string ReconstructCardNumber(const string& firstPart, const string& secondPart)
{
    if (firstPart.size() != 15 || secondPart.size() != 4)
        throw invalid_argument("Card number parts must contain exactly 15 and 4 digits");

    if (!all_of(firstPart.begin(), firstPart.end(), ::isdigit) ||
        !all_of(secondPart.begin(), secondPart.end(), ::isdigit))
        throw invalid_argument("Card number parts must contain digits only");

    return firstPart + secondPart;
}

vector<CardRecord> LoadCSV(const string& filename)
{
    vector<CardRecord> cards;

    ifstream file(filename);

    if (!file)
    {
        return cards;
    }

    string line;

    // Skip header
    getline(file, line);

    while (getline(file, line))
    {
        stringstream ss(line);

        CardRecord card;

        getline(ss, card.cardNumber, ',');
        getline(ss, card.expiryDate, ',');
        getline(ss, card.verificationCode, ',');
        getline(ss, card.pin, ',');
        getline(ss, card.issuingNetwork, ',');

        cards.push_back(card);
    }

    return cards;
}

bool CompareCards(const CardRecord& a,  const CardRecord& b)
{
    int monthA = stoi(a.expiryDate.substr(0, 2));
    int yearA  = stoi(a.expiryDate.substr(3, 4));

    int monthB = stoi(b.expiryDate.substr(0, 2));
    int yearB  = stoi(b.expiryDate.substr(3, 4));

    if (yearA != yearB)
    {
        return yearA < yearB;
    }

    if (monthA != monthB)
    {
        return monthA < monthB;
    }

    return stoi(a.pin) < stoi(b.pin);
}

bool IsSortedByExpiryAndPin(const vector<CardRecord>& cards)
{
    for(size_t i = 1; i < cards.size(); i++)
    {
        if (CompareCards(cards[i], cards[i - 1]))
        {
            return false;
        }
    }

    return true;
}

void Merge(vector<CardRecord>& cards, int left, int mid, int right)
{
    int n = right - left + 1;

    vector<CardRecord> temp;
    temp.reserve(n);

    int i = left;
    int j = mid + 1;

    while (i <= mid && j <= right)
    {
        if (CompareCards(cards[i], cards[j]))
        {
            temp.push_back(cards[i]);
            i++;
        }
        else
        {
            temp.push_back(cards[j]);
            j++;
        }
    }

    while (i <= mid)
    {
        temp.push_back(cards[i]);
        i++;
    }

    while (j <= right)
    {
        temp.push_back(cards[j]);
        j++;
    }

    for (size_t step = 0; step < temp.size(); step++)
    {
        cards[left + static_cast<int>(step)]
            = temp[step];
    }
}

void MergeSort(vector<CardRecord>& cards, int left, int right)
{
    if (left >= right)
    {
        return;
    }

    int mid =
        left + (right - left) / 2;

    MergeSort(cards, left, mid);
    MergeSort(cards, mid + 1, right);

    Merge(cards, left, mid, right);
}

vector<CardRecord> MergeSortBasedMatch(const vector<CardRecord>& part1, vector<CardRecord> part2)
{
    if (!part2.empty())
    {
        MergeSort(part2, 0, static_cast<int>(part2.size()) - 1);
    }

    if (part1.size() != part2.size())
        throw invalid_argument("Both card dumps must contain the same number of records");

    vector<CardRecord> first = part1;
    vector<CardRecord> second = part2;
    if (!first.empty())
    {
        MergeSort(first, 0, static_cast<int>(first.size()) - 1);
        MergeSort(second, 0, static_cast<int>(second.size()) - 1);
    }

    vector<CardRecord> result;
    result.reserve(first.size());

    for (size_t i = 0; i < first.size(); ++i)
    {
        if (i > 0 &&
            !CompareCards(first[i - 1], first[i]) &&
            !CompareCards(first[i], first[i - 1]))
            throw invalid_argument("Duplicate expiry/PIN keys make record matching ambiguous");

        if (i > 0 &&
            !CompareCards(second[i - 1], second[i]) &&
            !CompareCards(second[i], second[i - 1]))
            throw invalid_argument("Duplicate expiry/PIN keys make record matching ambiguous");

        if (CompareCards(first[i], second[i]) || CompareCards(second[i], first[i]))
            throw invalid_argument("The two dumps contain unmatched expiry/PIN keys");

        result.push_back({
            ReconstructCardNumber(first[i].cardNumber, second[i].cardNumber),
            second[i].expiryDate,
            second[i].verificationCode,
            second[i].pin,
            second[i].issuingNetwork
        });
    }

    return result;
}

int ExpiryKey(const CardRecord& card)
{
    if (card.expiryDate.size() != 7 || card.expiryDate[2] != '/')
        throw invalid_argument("Expiry date must use MM/YYYY format");

    if (!all_of(card.expiryDate.begin(), card.expiryDate.begin() + 2, ::isdigit) ||
        !all_of(card.expiryDate.begin() + 3, card.expiryDate.end(), ::isdigit))
        throw invalid_argument("Expiry date must contain digits in MM/YYYY format");

    const int month = stoi(card.expiryDate.substr(0, 2));
    const int year = stoi(card.expiryDate.substr(3, 4));

    if (month < 1 || month > 12 || year < 2024 || year > 2029)
        throw out_of_range("Expiry date is outside the supported key range (2024-2029)");

    return (year - 2024) * 12 + (month - 1);
}

int CompositeKey(const CardRecord& card)
{
    if (card.pin.size() != 4 ||
        !all_of(card.pin.begin(), card.pin.end(), ::isdigit))
        throw invalid_argument("PIN must contain exactly four digits");

    return ExpiryKey(card) * 10000 + stoi(card.pin);
}

void CountingSort(vector<CardRecord>& cards)
{
    // 6 supported years * 12 months * 10,000 four-digit PIN values.
    constexpr int RANGE = 6 * 12 * 10000;

    vector<int> count(RANGE, 0);

    for (const auto& card : cards)
    {
        count[CompositeKey(card)]++;
    }

    for (int i = 1; i < RANGE; i++)
    {
        count[i] += count[i - 1];
    }

    vector<CardRecord> output(cards.size());

    for (int i = static_cast<int>(cards.size()) - 1; i >= 0; i--)
    {
        int key = CompositeKey(cards[i]);
        output[count[key] - 1] = cards[i];
        count[key]--;
    }

    cards = output;
}

vector<CardRecord> LinearSortBasedMatch(const vector<CardRecord>& part1, vector<CardRecord> part2)
{
    if (part1.size() != part2.size())
        throw invalid_argument("Both card dumps must contain the same number of records");

    CountingSort(part2);
    vector<CardRecord> first = part1;
    if (!first.empty())
        MergeSort(first, 0, static_cast<int>(first.size()) - 1);

    vector<CardRecord> result;
    result.reserve(first.size());

    for (size_t i = 0; i < first.size(); ++i)
    {
        if (i > 0 && CompositeKey(first[i - 1]) == CompositeKey(first[i]))
            throw invalid_argument("Duplicate expiry/PIN keys make record matching ambiguous");
        if (i > 0 && CompositeKey(part2[i - 1]) == CompositeKey(part2[i]))
            throw invalid_argument("Duplicate expiry/PIN keys make record matching ambiguous");

        if (CompositeKey(first[i]) != CompositeKey(part2[i]))
            throw invalid_argument("The two dumps contain unmatched expiry/PIN keys");

        result.push_back({
            ReconstructCardNumber(first[i].cardNumber, part2[i].cardNumber),
            part2[i].expiryDate,
            part2[i].verificationCode,
            part2[i].pin,
            part2[i].issuingNetwork
        });
    }

    return result;
}