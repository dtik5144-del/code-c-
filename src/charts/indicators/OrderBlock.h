#pragma once

#include "../enums.h"
#include "../structs.h"
#include <vector>

extern std::vector<OrderBlockInfo> g_orderBlocks;

void DetectOrderBlocks(const std::vector<CandleData>& candles);
void DrawOrderBlocks(Gdiplus::Graphics& g, const RECT& chartRect);
void DetectInvalidatedBlocks(std::vector<OrderBlockInfo>& blocks, const std::vector<CandleData>& currentCandles);
bool DoBlocksOverlap(const OrderBlockInfo& a, const OrderBlockInfo& b);
void CombineOrderBlocks();
void SortOrderBlocks();
void CalculateATR(const std::vector<CandleData>& candles, int period);
void DetectPeaksAndValleys(const std::vector<CandleData>& candles, std::vector<size_t>& peaks, std::vector<size_t>& valleys, int sensitivity);
TrendDirection DetectTrendWithUTDT(const std::vector<CandleData>& candles, size_t currentIndex);
double CalculateTrueRange(const CandleData& current, const CandleData& previous);
Gdiplus::Color getColor(bool isBullish, bool isInvalidated);