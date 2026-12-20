#include "MatchingAlgorithms.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cctype>

using namespace std;

namespace
{
string RemoveHyphens(const string& value)
{
    string digits;
    digits.reserve(value.size());
    for (char ch : value)
        if (ch != '-' && ch != '*') digits.push_back(ch);
    return digits;
}
bool ContainsOnlyDigits(const string& value)
{
    return all_of(value.begin(), value.end(), [](unsigned char ch) { return isdigit(ch) != 0; });
}
void RejectDuplicateKeys(const vector<CardRecord>& cards)
{
    for (size_t i = 1; i < cards.size(); ++i)
        if (CompositeKey(cards[i - 1]) == CompositeKey(cards[i]))
            throw invalid_argument("Duplicate expiry/PIN keys make record matching ambiguous");
}
}
string ReconstructCardNumber(const string& firstPart, const string& secondPart)
{
    const string prefix = RemoveHyphens(firstPart);
    const string suffix = RemoveHyphens(secondPart);
    if (prefix.size() != 12 || suffix.size() != 4)
        throw invalid_argument("Card number parts must contain exactly 12 and 4 digits");
    if (!ContainsOnlyDigits(prefix) || !ContainsOnlyDigits(suffix))
        throw invalid_argument("Card number parts must contain digits only");
    return prefix + suffix;
}

vector<CardRecord> LoadCSV(const string& filename)
{
    vector<CardRecord> cards;

    ifstream file(filename);

    if (!file)
    {
        throw runtime_error("Unable to open input CSV: " + filename);
    }

    string line;

    // Skip the CSV header and reject an empty file.
    if (!getline(file, line))
    {
        throw runtime_error("Input CSV is empty: " + filename);
    }

    while (getline(file, line))
    {
        // std::getline removes '\n' but leaves '\r' in Windows CRLF files.
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        if (line.empty())
            continue;

        stringstream ss(line);

        CardRecord card;

        getline(ss, card.cardNumber, ',');
        getline(ss, card.expiryDate, ',');
        getline(ss, card.verificationCode, ',');
        getline(ss, card.pin, ',');
        getline(ss, card.issuingNetwork, ',');

        if (!card.issuingNetwork.empty() && card.issuingNetwork.back() == '\r')
            card.issuingNetwork.pop_back();

        if (card.cardNumber.empty())
            throw invalid_argument("CSV row has an empty card-number field: " + filename);

        cards.push_back(card);
    }

    return cards;
}

bool CompareCards(const CardRecord& a, const CardRecord& b)
{
    return CompositeKey(a) < CompositeKey(b);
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
    if (part1.size() != part2.size())
        throw invalid_argument("Both card dumps must contain the same number of records");
    // Preserve part1 exactly as supplied: its row order is the matching precondition.
    if (!part2.empty())
        MergeSort(part2, 0, static_cast<int>(part2.size()) - 1);
    RejectDuplicateKeys(part2);
    vector<CardRecord> result;
    result.reserve(part1.size());
    for (size_t i = 0; i < part1.size(); ++i)
    {
        result.push_back({
            ReconstructCardNumber(part1[i].cardNumber, part2[i].cardNumber),
            part2[i].expiryDate, part2[i].verificationCode,
            part2[i].pin, part2[i].issuingNetwork
        });
    }
    return result;
}

int ExpiryKey(const CardRecord& card)
{
    if (card.expiryDate.size() != 7 || card.expiryDate[2] != '/')
        throw invalid_argument("Expiry date must use MM/YYYY format");

    if (!all_of(card.expiryDate.begin(), card.expiryDate.begin() + 2, [](unsigned char ch) { return isdigit(ch) != 0; }) ||
        !all_of(card.expiryDate.begin() + 3, card.expiryDate.end(), [](unsigned char ch) { return isdigit(ch) != 0; }))
        throw invalid_argument("Expiry date must contain digits in MM/YYYY format");

    const int month = stoi(card.expiryDate.substr(0, 2));
    const int year = stoi(card.expiryDate.substr(3, 4));

    if (month < 1 || month > 12 || year < 2024 || year > 2029)
        throw out_of_range("Expiry date is outside the supported key range (2024-2029)");

    return (year - 2024) * 12 + (month - 1);
}

int CompositeKey(const CardRecord& card)
{
    if (card.pin.size() != 4 || !ContainsOnlyDigits(card.pin))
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
    // Sort only part2. part1's original row order is the assignment's matching information.
    CountingSort(part2);
    RejectDuplicateKeys(part2);
    vector<CardRecord> result;
    result.reserve(part1.size());
    for (size_t i = 0; i < part1.size(); ++i)
    {
        result.push_back({
            ReconstructCardNumber(part1[i].cardNumber, part2[i].cardNumber),
            part2[i].expiryDate, part2[i].verificationCode,
            part2[i].pin, part2[i].issuingNetwork
        });
    }
    return result;
}
