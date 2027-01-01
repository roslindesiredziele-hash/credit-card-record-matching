#ifndef SYNTHETIC_DATA_H
#define SYNTHETIC_DATA_H
#include "CardRecord.h"
#include <utility>
#include <vector>
std::pair<std::vector<CardRecord>,std::vector<CardRecord>>
GenerateSyntheticDumps(std::size_t count, unsigned seed);
#endif
