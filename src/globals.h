#pragma once
#include <vector>
#include <string>
#include <windows.h>
#include <gdiplus.h>

// Déclarations des structures
struct CandleData {
    time_t timestamp;
    double open, high, low, close, volume;
    double buyerVolume, sellerVolume;
};

// Variables globales
extern std::vector<CandleData> candles;
extern float g_scrollOffset;
extern float g_zoomLevel;
extern std::string g_currentInterval;
extern std::vector<double> g_ema50, g_ema100, g_ema200, g_vwap;
extern double g_globalMinPrice, g_globalMaxPrice, g_globalPriceRange;
extern std::vector<bool> g_indicatorsEnabled;
// ... autres variables globales