#include "SyntheticData.h"
#include <algorithm>
#include <iomanip>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

std::pair<std::vector<CardRecord>,std::vector<CardRecord>>
GenerateSyntheticDumps(std::size_t count,unsigned seed)
{
    constexpr std::size_t keySpace=72u*10000u;
    if(count>keySpace) throw std::invalid_argument("Synthetic record count exceeds unique key space");
    std::mt19937 rng(seed);
    std::vector<std::size_t> keys(keySpace);
    std::iota(keys.begin(),keys.end(),0);
    std::shuffle(keys.begin(),keys.end(),rng);
    keys.resize(count);
    std::sort(keys.begin(),keys.end());
    std::vector<CardRecord> first,second;
    first.reserve(count); second.reserve(count);
    for(std::size_t i=0;i<count;++i) {
        const auto key=keys[i];
        const int month=static_cast<int>((key/10000)%12)+1;
        const int year=2024+static_cast<int>(key/120000);
        const int pin=static_cast<int>(key%10000);
        std::ostringstream expiry,pinText,suffix,prefix;
        expiry<<std::setfill('0')<<std::setw(2)<<month<<'/'<<year;
        pinText<<std::setfill('0')<<std::setw(4)<<pin;
        suffix<<std::setfill('0')<<std::setw(4)<<((i*7919u+seed)%10000u);
        prefix<<std::setfill('0')<<std::setw(12)<<((i*104729u+seed)%1000000000000ull);
        first.push_back({prefix.str()+"-****","","","",""});
        second.push_back({"****-****-****-"+suffix.str(),expiry.str(),"000",pinText.str(),"Synthetic"});
    }
    std::shuffle(second.begin(),second.end(),rng);
    return {std::move(first),std::move(second)};
}
