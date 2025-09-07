#include "globals.h"

// Définitions des variables globales
std::vector<CandleData> candles;
float g_scrollOffset = 0.0f;
float g_zoomLevel = 1.0f;
std::string g_currentInterval = "5m";
std::vector<double> g_ema50, g_ema100, g_ema200, g_vwap;
double g_globalMinPrice = 0.0;
double g_globalMaxPrice = 1.0;
double g_globalPriceRange = 1.0;
std::vector<bool> g_indicatorsEnabled(10, false);
// ... autres définitions