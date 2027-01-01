#define CATCH_CONFIG_MAIN

#include "../external/catch.hpp"
#include "../src/CardRecord.h"
#include "../src/MatchingAlgorithms.h"

#include <vector>
#include <string>
#include <stdexcept>
#include <fstream>
#include <cstdio>

namespace
{
CardRecord SecondPart(const string& suffix, const string& expiry, const string& pin)
{
    return {"****-****-****-" + suffix, expiry, "123", pin, "Visa"};
}

vector<CardRecord> FirstPart()
{
    // Only the 12-digit prefixes are visible. Expiry/PIN fields are absent.
    return {
        {"1234-5678-9012-****", "", "", "", ""},
        {"5555-5555-5555-****", "", "", "", ""}
    };
}

vector<CardRecord> ShuffledSecondPart()
{
    return {
        SecondPart("9999", "02/2025", "2222"),
        SecondPart("6789", "01/2025", "1111")
    };
}
}

TEST_CASE("ReconstructCardNumber combines formatted 12-digit and 4-digit parts")
{
    REQUIRE(ReconstructCardNumber("1234-5678-9012-****", "****-****-****-6789") == "1234567890126789");
}

TEST_CASE("ReconstructCardNumber accepts unformatted visible digits")
{
    REQUIRE(ReconstructCardNumber("123456789012", "6789") == "1234567890126789");
}

TEST_CASE("ReconstructCardNumber rejects incorrect lengths and non-digits")
{
    REQUIRE_THROWS_AS(ReconstructCardNumber("123456789012345", "6789"), std::invalid_argument);
    REQUIRE_THROWS_AS(ReconstructCardNumber("123456789012", "678"), std::invalid_argument);
    REQUIRE_THROWS_AS(ReconstructCardNumber("1234-5678-901*-****", "6789"), std::invalid_argument);
    REQUIRE_THROWS_AS(ReconstructCardNumber("123456789012", "67X9"), std::invalid_argument);
}

TEST_CASE("CompareCards orders by expiry and PIN")
{
    CardRecord a;
    a.expiryDate = "01/2025";
    a.pin = "1234";
    CardRecord b;
    b.expiryDate = "02/2025";
    b.pin = "1234";
    REQUIRE(CompareCards(a, b));
    REQUIRE_FALSE(CompareCards(b, a));
}

TEST_CASE("ExpiryKey and CompositeKey produce non-negative keys")
{
    CardRecord card;
    card.expiryDate = "01/2025";
    card.pin = "1234";
    REQUIRE(ExpiryKey(card) >= 0);
    REQUIRE(CompositeKey(card) >= 0);
}

TEST_CASE("IsSortedByExpiryAndPin recognizes sorted sequence")
{
    std::vector<CardRecord> cards(3);
    cards[0].expiryDate = "01/2025"; cards[0].pin = "1111";
    cards[1].expiryDate = "02/2025"; cards[1].pin = "2222";
    cards[2].expiryDate = "03/2025"; cards[2].pin = "3333";
    REQUIRE(IsSortedByExpiryAndPin(cards));
}

TEST_CASE("MergeSort sorts records and preserves vector size")
{
    std::vector<CardRecord> cards(3);
    cards[0].expiryDate = "03/2025"; cards[0].pin = "3333";
    cards[1].expiryDate = "01/2025"; cards[1].pin = "1111";
    cards[2].expiryDate = "02/2025"; cards[2].pin = "2222";
    const auto size = cards.size();
    MergeSort(cards, 0, static_cast<int>(cards.size()) - 1);
    REQUIRE(cards.size() == size);
    REQUIRE(IsSortedByExpiryAndPin(cards));
}

TEST_CASE("CountingSort sorts records and preserves vector size")
{
    std::vector<CardRecord> cards = {
        SecondPart("3333", "03/2025", "3333"),
        SecondPart("1111", "01/2025", "1111"),
        SecondPart("2222", "02/2025", "2222")
    };
    const auto size = cards.size();
    CountingSort(cards);
    REQUIRE(cards.size() == size);
    REQUIRE(IsSortedByExpiryAndPin(cards));
}

TEST_CASE("MergeSortBasedMatch sorts only second dump and pairs by index")
{
    const auto first = FirstPart();
    const auto result = MergeSortBasedMatch(first, ShuffledSecondPart());
    REQUIRE(result.size() == 2);
    REQUIRE(result[0].cardNumber == "1234567890126789");
    REQUIRE(result[1].cardNumber == "5555555555559999");
    REQUIRE(result[0].expiryDate == "01/2025");
    REQUIRE(result[1].expiryDate == "02/2025");
    REQUIRE(first[0].expiryDate.empty());
    REQUIRE(first[0].pin.empty());
}

TEST_CASE("LinearSortBasedMatch sorts only second dump and pairs by index")
{
    const auto first = FirstPart();
    const auto result = LinearSortBasedMatch(first, ShuffledSecondPart());
    REQUIRE(result.size() == 2);
    REQUIRE(result[0].cardNumber == "1234567890126789");
    REQUIRE(result[1].cardNumber == "5555555555559999");
    REQUIRE(result[0].expiryDate == "01/2025");
    REQUIRE(result[1].expiryDate == "02/2025");
    REQUIRE(first[0].expiryDate.empty());
    REQUIRE(first[0].pin.empty());
}

TEST_CASE("Both matching algorithms reject duplicate keys in second dump")
{
    const auto first = FirstPart();
    const std::vector<CardRecord> second = {
        SecondPart("1111", "01/2025", "1111"),
        SecondPart("2222", "01/2025", "1111")
    };
    REQUIRE_THROWS_AS(MergeSortBasedMatch(first, second), std::invalid_argument);
    REQUIRE_THROWS_AS(LinearSortBasedMatch(first, second), std::invalid_argument);
}

TEST_CASE("Both matching algorithms reject invalid second-dump keys")
{
    const auto first = FirstPart();
    const std::vector<CardRecord> second = {
        SecondPart("6789", "13/2025", "1111"),
        SecondPart("9999", "02/2025", "2222")
    };
    REQUIRE_THROWS_AS(MergeSortBasedMatch(first, second), std::out_of_range);
    REQUIRE_THROWS_AS(LinearSortBasedMatch(first, second), std::out_of_range);
}

TEST_CASE("Matching empty dumps returns an empty result")
{
    const std::vector<CardRecord> empty;
    REQUIRE(MergeSortBasedMatch(empty, empty).empty());
    REQUIRE(LinearSortBasedMatch(empty, empty).empty());
}

TEST_CASE("Matching rejects unequal dump sizes")
{
    const std::vector<CardRecord> first(1);
    const std::vector<CardRecord> second;
    REQUIRE_THROWS_AS(MergeSortBasedMatch(first, second), std::invalid_argument);
    REQUIRE_THROWS_AS(LinearSortBasedMatch(first, second), std::invalid_argument);
}

TEST_CASE("CountingSort accepts empty input")
{
    std::vector<CardRecord> cards;
    REQUIRE_NOTHROW(CountingSort(cards));
    REQUIRE(cards.empty());
}

TEST_CASE("LoadCSV reads masked card rows from a CRLF CSV file")
{
    const std::string filename = "card_dump_loader_test.csv";
    {
        std::ofstream file(filename, std::ios::binary);
        file << "Credit Card Number,Expiry Date,Verification Code,PIN,Issueing Network\r\n";
        file << "1234-5678-9012-****,,,,\r\n";
        file << "****-****-****-6789,01/2025,123,0007,Visa\r\n";
    }

    const auto cards = LoadCSV(filename);
    std::remove(filename.c_str());

    REQUIRE(cards.size() == 2);
    REQUIRE(cards[0].cardNumber == "1234-5678-9012-****");
    REQUIRE(cards[0].expiryDate.empty());
    REQUIRE(cards[0].pin.empty());
    REQUIRE(cards[1].cardNumber == "****-****-****-6789");
    REQUIRE(cards[1].pin == "0007");
    REQUIRE(cards[1].issuingNetwork == "Visa");
}

TEST_CASE("LoadCSV reports a missing input file")
{
    REQUIRE_THROWS_AS(LoadCSV("missing_card_dump_for_test.csv"), std::runtime_error);
}

#include "../src/SyntheticData.h"
#include <sstream>

TEST_CASE("RFC4180 parser supports quoted commas, escaped quotes and embedded newlines")
{
    const std::string filename="quoted_csv_test.csv";
    { std::ofstream file(filename,std::ios::binary);
      file << "a,b,c,d,e\r\n\"prefix,part\",\"01/2025\",\"12\"\"3\",\"0007\",\"Network\r\nName\"\r\n"; }
    const auto rows=LoadCSV(filename); std::remove(filename.c_str());
    REQUIRE(rows.size()==1);
    REQUIRE(rows[0].cardNumber=="prefix,part");
    REQUIRE(rows[0].verificationCode=="12\"3");
    REQUIRE(rows[0].issuingNetwork=="Network\r\nName");
}

TEST_CASE("RFC4180 parser rejects malformed quotes and wrong field counts")
{
    const std::string filename="malformed_csv_test.csv";
    { std::ofstream file(filename); file << "a,b,c,d,e\n\"unterminated,x,y,z,w\n"; }
    REQUIRE_THROWS_AS(LoadCSV(filename),std::invalid_argument);
    { std::ofstream file(filename); file << "a,b,c,d,e\n\"quoted\"tail,b,c,d,e\n"; }
    REQUIRE_THROWS_AS(LoadCSV(filename),std::invalid_argument);
    { std::ofstream file(filename); file << "a,b,c,d,e\nonly,two\n"; }
    REQUIRE_THROWS_AS(LoadCSV(filename),std::invalid_argument);
    std::remove(filename.c_str());
}

TEST_CASE("Synthetic data generation is deterministic and produces matchable dumps")
{
    const auto a=GenerateSyntheticDumps(100,1234);
    const auto b=GenerateSyntheticDumps(100,1234);
    REQUIRE(a.first.size()==100);
    REQUIRE(a.second.size()==100);
    REQUIRE(a.first[0].cardNumber==b.first[0].cardNumber);
    REQUIRE(a.second[0].expiryDate==b.second[0].expiryDate);
    const auto merge=MergeSortBasedMatch(a.first,a.second);
    const auto counting=LinearSortBasedMatch(a.first,a.second);
    REQUIRE(merge.size()==counting.size());
    for(size_t i=0;i<merge.size();++i) REQUIRE(merge[i].cardNumber==counting[i].cardNumber);
}
