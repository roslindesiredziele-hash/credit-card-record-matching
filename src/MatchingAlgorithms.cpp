#include "MatchingAlgorithms.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

using namespace std;

namespace {
string RemoveHyphens(const string& value) {
 string digits; digits.reserve(value.size());
 for(char ch:value) if(ch!='-' && ch!='*') digits.push_back(ch);
 return digits;
}
bool ContainsOnlyDigits(const string& value) {
 return all_of(value.begin(),value.end(),[](unsigned char ch){return isdigit(ch)!=0;});
}
void RejectDuplicateKeys(const vector<CardRecord>& cards) {
 unordered_set<int> keys; keys.reserve(cards.size());
 for(const auto& card:cards)
  if(!keys.insert(CompositeKey(card)).second)
   throw invalid_argument("Duplicate expiry/PIN keys make record matching ambiguous");
}
vector<vector<string>> ParseRFC4180(const string& input) {
 vector<vector<string>> rows; vector<string> row; string field;
 bool quoted=false, afterQuote=false; bool fieldStarted=false;
 for(size_t i=0;i<input.size();++i) {
  const char ch=input[i];
  if(quoted) {
   if(ch=='"') {
    if(i+1<input.size() && input[i+1]=='"') { field.push_back('"'); ++i; }
    else { quoted=false; afterQuote=true; }
   } else field.push_back(ch);
   continue;
  }
  if(afterQuote) {
   if(ch==',') { row.push_back(field); field.clear(); afterQuote=false; fieldStarted=false; continue; }
   if(ch=='\r' || ch=='\n') {
    if(ch=='\r' && i+1<input.size() && input[i+1]=='\n') ++i;
    row.push_back(field); field.clear(); rows.push_back(row); row.clear(); afterQuote=false; fieldStarted=false; continue;
   }
   throw invalid_argument("Malformed CSV: unexpected character after closing quote");
  }
  if(ch=='"') {
   if(fieldStarted || !field.empty()) throw invalid_argument("Malformed CSV: quote inside unquoted field");
   quoted=true; fieldStarted=true;
  } else if(ch==',') {
   row.push_back(field); field.clear(); fieldStarted=false;
  } else if(ch=='\r' || ch=='\n') {
   if(ch=='\r' && i+1<input.size() && input[i+1]=='\n') ++i;
   row.push_back(field); field.clear(); rows.push_back(row); row.clear(); fieldStarted=false;
  } else { field.push_back(ch); fieldStarted=true; }
 }
 if(quoted) throw invalid_argument("Malformed CSV: unterminated quoted field");
 if(afterQuote || fieldStarted || !field.empty() || !row.empty()) {
  row.push_back(field); rows.push_back(row);
 }
 return rows;
}
}

string ReconstructCardNumber(const string& firstPart,const string& secondPart) {
 const string prefix=RemoveHyphens(firstPart), suffix=RemoveHyphens(secondPart);
 if(prefix.size()!=12 || suffix.size()!=4) throw invalid_argument("Card number parts must contain exactly 12 and 4 digits");
 if(!ContainsOnlyDigits(prefix)||!ContainsOnlyDigits(suffix)) throw invalid_argument("Card number parts must contain digits only");
 return prefix+suffix;
}

vector<CardRecord> LoadCSV(const string& filename) {
 ifstream file(filename,ios::binary);
 if(!file) throw runtime_error("Unable to open input CSV: "+filename);
 const string input((istreambuf_iterator<char>(file)),istreambuf_iterator<char>());
 auto rows=ParseRFC4180(input);
 if(rows.empty()) throw runtime_error("Input CSV is empty: "+filename);
 vector<CardRecord> cards;
 for(size_t i=1;i<rows.size();++i) {
  if(rows[i].size()==1 && rows[i][0].empty()) continue;
  if(rows[i].size()!=5) throw invalid_argument("CSV record must contain exactly five fields (record "+to_string(i+1)+")");
  cards.push_back({rows[i][0],rows[i][1],rows[i][2],rows[i][3],rows[i][4]});
  if(cards.back().cardNumber.empty()) throw invalid_argument("CSV row has an empty card-number field");
 }
 return cards;
}

bool CompareCards(const CardRecord& a,const CardRecord& b){return CompositeKey(a)<CompositeKey(b);}
bool IsSortedByExpiryAndPin(const vector<CardRecord>& cards){
 for(size_t i=1;i<cards.size();++i) if(CompareCards(cards[i],cards[i-1])) return false;
 return true;
}
void Merge(vector<CardRecord>& cards,int left,int mid,int right){
 vector<CardRecord> temp; temp.reserve(static_cast<size_t>(right-left+1));
 int i=left,j=mid+1;
 while(i<=mid && j<=right) { if(!CompareCards(cards[j],cards[i])) temp.push_back(cards[i++]); else temp.push_back(cards[j++]); }
 while(i<=mid) temp.push_back(cards[i++]);
 while(j<=right) temp.push_back(cards[j++]);
 for(size_t k=0;k<temp.size();++k) cards[left+static_cast<int>(k)]=std::move(temp[k]);
}
void MergeSort(vector<CardRecord>& cards,int left,int right){
 if(left>=right) return;
 int mid=left+(right-left)/2; MergeSort(cards,left,mid); MergeSort(cards,mid+1,right); Merge(cards,left,mid,right);
}
vector<CardRecord> MergeSortBasedMatch(const vector<CardRecord>& part1,vector<CardRecord> part2){
 if(part1.size()!=part2.size()) throw invalid_argument("Both card dumps must contain the same number of records");
 if(!part2.empty()) MergeSort(part2,0,static_cast<int>(part2.size())-1);
 RejectDuplicateKeys(part2); vector<CardRecord> result; result.reserve(part1.size());
 for(size_t i=0;i<part1.size();++i) result.push_back({ReconstructCardNumber(part1[i].cardNumber,part2[i].cardNumber),part2[i].expiryDate,part2[i].verificationCode,part2[i].pin,part2[i].issuingNetwork});
 return result;
}
int ExpiryKey(const CardRecord& card){
 if(card.expiryDate.size()!=7 || card.expiryDate[2]!='/') throw invalid_argument("Expiry date must use MM/YYYY format");
 if(!all_of(card.expiryDate.begin(),card.expiryDate.begin()+2,[](unsigned char c){return isdigit(c)!=0;}) ||
 !all_of(card.expiryDate.begin()+3,card.expiryDate.end(),[](unsigned char c){return isdigit(c)!=0;}))
  throw invalid_argument("Expiry date must contain digits in MM/YYYY format");
 const int month=stoi(card.expiryDate.substr(0,2)),year=stoi(card.expiryDate.substr(3,4));
 if(month<1||month>12||year<2024||year>2029) throw out_of_range("Expiry date is outside the supported key range (2024-2029)");
 return (year-2024)*12+(month-1);
}
int CompositeKey(const CardRecord& card){
 if(card.pin.size()!=4||!ContainsOnlyDigits(card.pin)) throw invalid_argument("PIN must contain exactly four digits");
 return ExpiryKey(card)*10000+stoi(card.pin);
}
void CountingSort(vector<CardRecord>& cards){
 constexpr int RANGE=6*12*10000; vector<size_t> count(RANGE,0);
 for(const auto& card:cards) ++count[CompositeKey(card)];
 for(size_t i=1;i<count.size();++i) count[i]+=count[i-1];
 vector<CardRecord> output(cards.size());
 for(size_t i=cards.size();i>0;--i){const int key=CompositeKey(cards[i-1]);output[--count[key]]=cards[i-1];}
 cards.swap(output);
}
vector<CardRecord> LinearSortBasedMatch(const vector<CardRecord>& part1,vector<CardRecord> part2){
 if(part1.size()!=part2.size()) throw invalid_argument("Both card dumps must contain the same number of records");
 CountingSort(part2); RejectDuplicateKeys(part2); vector<CardRecord> result; result.reserve(part1.size());
 for(size_t i=0;i<part1.size();++i) result.push_back({ReconstructCardNumber(part1[i].cardNumber,part2[i].cardNumber),part2[i].expiryDate,part2[i].verificationCode,part2[i].pin,part2[i].issuingNetwork});
 return result;
}
