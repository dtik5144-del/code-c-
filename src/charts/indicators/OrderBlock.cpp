#include "OrderBlock.h"
#include <algorithm>
#include <numeric>
#include <iostream>
#include <cmath>

std::vector<OrderBlockInfo> g_orderBlocks;

Gdiplus::Color getColor(bool isBullish, bool isInvalidated) {
    if (isInvalidated) {
        return Gdiplus::Color(255, 169, 169, 169);
    }
    if (isBullish) {
        return Gdiplus::Color(255, 8, 153, 129);
    } else {
        return Gdiplus::Color(255, 242, 54, 104);
    }
}

bool DoBlocksOverlap(const OrderBlockInfo& a, const OrderBlockInfo& b) {
    bool priceOverlap = !(a.low > b.high || a.high < b.low);
    time_t aEnd = (a.isValid == VALID || a.isValid == POTENTIAL) ? std::numeric_limits<time_t>::max() : a.endTime;
    time_t bEnd = (b.isValid == VALID || b.isValid == POTENTIAL) ? std::numeric_limits<time_t>::max() : b.endTime;
    bool timeOverlap = !(a.startTime > bEnd || aEnd < b.startTime);
    return priceOverlap && timeOverlap;
}

void CombineOrderBlocks() {
    std::vector<OrderBlockInfo> combinedBlocks;
    std::vector<bool> merged(g_orderBlocks.size(), false);
    for (size_t i = 0; i < g_orderBlocks.size(); i++) {
        if (merged[i]) continue;
        OrderBlockInfo combined = g_orderBlocks[i];
        bool foundMerge;

        do {
            foundMerge = false;
            for (size_t j = 0; j < g_orderBlocks.size(); j++) {
                if (i == j || merged[j] || g_orderBlocks[j].isBullish != combined.isBullish) continue;
                if (DoBlocksOverlap(combined, g_orderBlocks[j])) {
                    combined.high = std::max(combined.high, g_orderBlocks[j].high);
                    combined.low = std::min(combined.low, g_orderBlocks[j].low);
                    combined.startTime = std::min(combined.startTime, g_orderBlocks[j].startTime);
                    
                    if (g_orderBlocks[j].isValid == INVALIDATED) {
                        combined.isValid = INVALIDATED;
                        combined.endTime = std::max(combined.endTime, g_orderBlocks[j].endTime);
                    }
                    
                    combined.volume += g_orderBlocks[j].volume;
                    combined.highVolume += g_orderBlocks[j].highVolume;
                    combined.lowVolume += g_orderBlocks[j].lowVolume;
                    
                    if (g_orderBlocks[j].timeframe != combined.timeframe) {
                        combined.combinedTimeframes.push_back(g_orderBlocks[j].timeframe);
                    }
                    for (const auto& tf : g_orderBlocks[j].combinedTimeframes) {
                        if (std::find(combined.combinedTimeframes.begin(),
                                     combined.combinedTimeframes.end(), tf) == combined.combinedTimeframes.end()) {
                            
                            combined.combinedTimeframes.push_back(tf);
                        }
                    }
                    
                    merged[j] = true;
                    foundMerge = true;
                }
            }
        } while (foundMerge);
        combinedBlocks.push_back(combined);
    }

    g_orderBlocks = combinedBlocks;
}

void SortOrderBlocks() {
    std::sort(g_orderBlocks.begin(), g_orderBlocks.end(), [](const OrderBlockInfo& a, const OrderBlockInfo& b) {
        if (a.startTime != b.startTime) return a.startTime < b.startTime;
        if (a.isValid != b.isValid) return a.isValid < b.isValid;
        return a.volume > b.volume;
    });
}

// --- Fonction de détection d'invalidation mise à jour selon la méthode d'invalidation choisie ---
void DetectInvalidatedBlocks(std::vector<OrderBlockInfo>& blocks, const std::vector<CandleData>& currentCandles) {
    for (auto& block : blocks) {
        if (block.isValid == INVALIDATED) continue;
        for (const auto& candle : currentCandles) {
            if (candle.timestamp <= block.startTime) continue;
            if (block.isBullish) {
                // Vérifie l'invalidation en fonction du paramètre g_invalidationMethod
                double invalidationPrice = (g_invalidationMethod == WICK) ? candle.low : std::min(candle.open, candle.close);
                if (invalidationPrice < block.low) {
                    block.isValid = INVALIDATED;
                    block.endTime = candle.timestamp;
                    break;
                }
            } else {
                // Vérifie l'invalidation en fonction du paramètre g_invalidationMethod
                double invalidationPrice = (g_invalidationMethod == WICK) ? candle.high : std::max(candle.open, candle.close);
                if (invalidationPrice > block.high) {
                    block.isValid = INVALIDATED;
                    block.endTime = candle.timestamp;
                    break;
                }
            }
        }
    }
}

double CalculateTrueRange(const CandleData& current, const CandleData& previous) {
    return std::max({
        current.high - current.low,
        std::abs(current.high - previous.close),
        std::abs(current.low - previous.close)
    });
}

void CalculateATR(const std::vector<CandleData>& candles, int period) {
    g_atrValues.clear();
    if (candles.size() < period) {
        return;
    }

    g_atrValues.assign(candles.size(), 0.0);
    double sumTR = 0.0;
    for (int i = 1; i < period; i++) {
        sumTR += CalculateTrueRange(candles[i], candles[i-1]);
    }
    g_atrValues[period-1] = sumTR / period;

    for (size_t i = period; i < candles.size(); i++) {
        double tr = CalculateTrueRange(candles[i], candles[i-1]);
        g_atrValues[i] = (g_atrValues[i-1] * (period - 1) + tr) / period;
    }
}

void DetectPeaksAndValleys(const std::vector<CandleData>& candles, std::vector<size_t>& peaks, std::vector<size_t>& valleys, int sensitivity) {
    peaks.clear();
    valleys.clear();
    if (candles.size() < sensitivity * 2 + 1) return;

    for (size_t i = sensitivity; i < candles.size() - sensitivity; ++i) {
        bool isPeak = true;
        bool isValley = true;

        for (int j = 1; j <= sensitivity; ++j) {
            if (candles[i].high < candles[i+j].high || candles[i].high < candles[i-j].high) {
                isPeak = false;
                break;
            }
        }

        for (int j = 1; j <= sensitivity; ++j) {
            if (candles[i].low > candles[i+j].low || candles[i].low > candles[i-j].low) {
                isValley = false;
                break;
            }
        }

        if (isPeak) peaks.push_back(i);
        if (isValley) valleys.push_back(i);
    }
}

TrendDirection DetectTrendWithUTDT(const std::vector<CandleData>& candles, size_t currentIndex) {
    int currentSwingLength = g_swingLength;
    if (g_currentInterval == "4h") {
        currentSwingLength = 20;
    } else if (g_currentInterval == "1d") {
        currentSwingLength = 30;
    } else if (g_currentInterval == "1w") {
        currentSwingLength = 40;
    }
    
    if (candles.size() < currentSwingLength * 2 + 1 || currentIndex >= candles.size()) {
        return TREND_NEUTRAL;
    }

    std::vector<size_t> peaks, valleys;
    DetectPeaksAndValleys(candles, peaks, valleys, currentSwingLength);

    std::vector<size_t> relevantPeaks;
    for (size_t idx : peaks) {
        if (idx <= currentIndex) relevantPeaks.push_back(idx);
    }
    std::vector<size_t> relevantValleys;
    for (size_t idx : valleys) {
        if (idx <= currentIndex) relevantValleys.push_back(idx);
    }

    if (relevantPeaks.size() < 2 || relevantValleys.size() < 2) return TREND_NEUTRAL;
    bool hasHigherHigh = (candles[relevantPeaks.back()].high > candles[relevantPeaks[relevantPeaks.size() - 2]].high);
    bool hasHigherLow = (candles[relevantValleys.back()].low > candles[relevantValleys[relevantValleys.size() - 2]].low);
    bool hasLowerHigh = (candles[relevantPeaks.back()].high < candles[relevantPeaks[relevantPeaks.size() - 2]].high);
    bool hasLowerLow = (candles[relevantValleys.back()].low < candles[relevantValleys[relevantValleys.size() - 2]].low);
    if (hasHigherHigh && hasHigherLow) {
        return TREND_UP;
    }
    if (hasLowerLow && hasLowerHigh) {
        return TREND_DOWN;
    }

    return TREND_NEUTRAL;
}

// --- Fonction de détection des Order Blocks mise à jour selon la logique Pine Script™ ---
void DetectOrderBlocks(const std::vector<CandleData>& candles) {
    g_orderBlocks.clear();
    CalculateATR(candles, g_atrPeriodForOB);
    if (candles.empty() || g_atrValues.empty() || candles.size() < 3) return;

    double averageATR = std::accumulate(g_atrValues.begin(), g_atrValues.end(), 0.0) / g_atrValues.size();
    double minObSize = averageATR * g_obAtrMultiplier;
    double maxObSize = averageATR * g_atrMultiplier; // Ajout du paramètre maxATRMult du Pine Script™
    double averageVolume = 0.0;
    for (const auto& candle : candles) {
        averageVolume += candle.volume;
    }
    averageVolume /= candles.size();

    for (size_t i = 0; i < candles.size() - 2; ++i) {
        const auto& obCandle = candles[i];
        const auto& nextCandle = candles[i+1];
        
        double obCandleBodySize = std::abs(obCandle.high - obCandle.low);
        if (obCandleBodySize < minObSize || obCandleBodySize > maxObSize) continue;
        TrendDirection currentTrend = DetectTrendWithUTDT(candles, i);

        // Bullish Order Block : Dernière bougie baissière avant un mouvement haussier fort
        if (obCandle.close < obCandle.open && 
            nextCandle.high > obCandle.high)
        {
            if (!g_showOnlyTrendOBs || currentTrend == TREND_UP) {
                OrderBlockInfo ob;
                ob.startTime = obCandle.timestamp;
                ob.endTime = nextCandle.timestamp;
                ob.isBullish = true;
                ob.isValid = VALID;
                ob.timeframe = g_currentInterval;
                ob.low = obCandle.low;
                ob.high = obCandle.high;
                ob.volume = obCandle.volume;
                ob.highVolume = obCandle.buyerVolume;
                ob.lowVolume = obCandle.sellerVolume;
                ob.startCandleIndex = i;
                ob.endCandleIndex = i + 1;
                ob.blockTrend = currentTrend;
                ob.displayColor = (currentTrend == TREND_UP) ? g_bullishOBColor : Gdiplus::Color(255, 100, 100, 255);
                g_orderBlocks.push_back(ob);
            }
        }

        // Bearish Order Block : Dernière bougie haussière avant un mouvement baissier fort
        if (obCandle.close > obCandle.open && 
            nextCandle.low < obCandle.low)
        {
            if (!g_showOnlyTrendOBs || currentTrend == TREND_DOWN) {
                OrderBlockInfo ob;
                ob.startTime = obCandle.timestamp;
                ob.endTime = nextCandle.timestamp;
                ob.isBullish = false;
                ob.isValid = VALID;
                ob.timeframe = g_currentInterval;
                ob.high = obCandle.high;
                ob.low = obCandle.low;
                ob.volume = obCandle.volume;
                ob.highVolume = obCandle.buyerVolume;
                ob.lowVolume = obCandle.sellerVolume;
                ob.startCandleIndex = i;
                ob.endCandleIndex = i + 1;
                ob.blockTrend = currentTrend;
                ob.displayColor = (currentTrend == TREND_DOWN) ? g_bearishOBColor : Gdiplus::Color(255, 255, 100, 100);
                g_orderBlocks.push_back(ob);
            }
        }
    }

    DetectInvalidatedBlocks(g_orderBlocks, candles);
    CombineOrderBlocks();
    SortOrderBlocks();
}

void DrawOrderBlocks(Gdiplus::Graphics& g, const RECT& chartRect) {
    if (candles.empty() || g_globalPriceRange == 0) return;
    float margin = 40.0f;
    float w = static_cast<float>(chartRect.right - chartRect.left) - margin * 2;
    float h = static_cast<float>(chartRect.bottom - chartRect.top) - margin * 2;
    float chartAreaWidth = w - 80.0f;
    float chartAreaHeight = h - 30.0f;
    float chartAreaX = static_cast<float>(chartRect.left) + margin;
    float chartAreaY = static_cast<float>(chartRect.top) + margin;
    float currentCandleWidth = (candles.empty() ? 1.0f : (chartAreaWidth / candles.size()) * g_zoomLevel);
    if (currentCandleWidth < 1.0f) currentCandleWidth = 1.0f;
    for (auto& block : g_orderBlocks) {
        if (block.isValid == INVALIDATED && !g_showHistoricZones) continue;
        if (g_showOnlyTrendOBs && block.blockTrend == TREND_NEUTRAL) continue;

        float xStartScreen = chartAreaX + (block.startCandleIndex * currentCandleWidth) + g_scrollOffset;
        
        float xEndScreen;
        if (block.isValid == VALID || block.isValid == POTENTIAL) {
            xEndScreen = chartAreaX + chartAreaWidth;
        } else {
            long invalidationCandleIndex = -1;
            for(size_t i = 0; i < candles.size(); ++i) {
                if (candles[i].timestamp >= block.endTime) {
                    invalidationCandleIndex = i;
                    break;
                }
            }
            if (invalidationCandleIndex == -1) {
                xEndScreen = chartAreaX + chartAreaWidth;
            } else {
                xEndScreen = chartAreaX + (invalidationCandleIndex * currentCandleWidth) + g_scrollOffset + currentCandleWidth;
            }
        }

        xStartScreen = std::max(xStartScreen, chartAreaX);
        xEndScreen = std::min(xEndScreen, chartAreaX + chartAreaWidth);

        if (xEndScreen <= xStartScreen) continue;
        float topScreenY = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(block.high) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
        float bottomScreenY = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(block.low) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
        float rectHeight = bottomScreenY - topScreenY;
        if (rectHeight < 1) rectHeight = 1;

        Gdiplus::Color fillColor = block.displayColor;
        if (block.isValid == INVALIDATED) {
            fillColor = Gdiplus::Color(80, fillColor.GetR(), fillColor.GetG(), fillColor.GetB());
        } else {
            fillColor = Gdiplus::Color(120, fillColor.GetR(), fillColor.GetG(), fillColor.GetB());
        }
        
        Gdiplus::SolidBrush brush(fillColor);
        Gdiplus::RectF mainRect(xStartScreen, topScreenY, xEndScreen - xStartScreen, rectHeight);
        g.FillRectangle(&brush, mainRect);
        
        Gdiplus::Pen pen(block.displayColor, 1.5f);
        g.DrawRectangle(&pen, mainRect);
        float midpointY = topScreenY + rectHeight / 2;
        Gdiplus::Pen midpointPen(Gdiplus::Color(255, 255, 255, 255), 1);
        midpointPen.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawLine(&midpointPen, mainRect.X, midpointY, mainRect.X + mainRect.Width, midpointY);

        float barHeight = 0.0f;
        if (g_showVolumetricInfo && block.volume > 0) {
            float totalVolume = static_cast<float>(block.highVolume + block.lowVolume);
            float buyerRatio = (totalVolume > 0) ? (static_cast<float>(block.highVolume) / totalVolume) : 0.0f;
            float sellerRatio = (totalVolume > 0) ?
                (static_cast<float>(block.lowVolume) / totalVolume) : 0.0f;
            
            barHeight = std::min(mainRect.Height * 0.2f, 15.0f);
            float barY = mainRect.Y + mainRect.Height - barHeight - 2;

            float currentBarWidth = mainRect.Width * 0.8f;
            float barXOffset = (mainRect.Width - currentBarWidth) / 2;
            
            Gdiplus::SolidBrush buyerBrush(Gdiplus::Color(255, 0, 255, 0));
            Gdiplus::SolidBrush sellerBrush(Gdiplus::Color(255, 255, 0, 0));

            g.FillRectangle(&buyerBrush, mainRect.X + barXOffset, barY, currentBarWidth * buyerRatio, barHeight);
            g.FillRectangle(&sellerBrush, mainRect.X + barXOffset + (currentBarWidth * buyerRatio), barY, currentBarWidth * sellerRatio, barHeight);
            
            std::wstringstream ssVolume;
            ssVolume.precision(0);
            ssVolume << L"V: " << std::fixed << (buyerRatio * 100.0f) << L"% / " << (sellerRatio * 100.0f) << L"%";
            std::wstring volumeStr = ssVolume.str();
            
            Gdiplus::Font volumeFont(L"Arial", 10, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            Gdiplus::SolidBrush volumeTextBrush(g_textColor);
            Gdiplus::StringFormat volumeFormat;
            volumeFormat.SetAlignment(Gdiplus::StringAlignmentCenter);
            volumeFormat.SetLineAlignment(Gdiplus::StringAlignmentFar);
            Gdiplus::RectF volumeTextRect(mainRect.X, mainRect.Y, mainRect.Width, mainRect.Height - barHeight - 5);
            g.DrawString(volumeStr.c_str(), -1, &volumeFont, volumeTextRect, &volumeFormat, &volumeTextBrush);
        }

        std::wstringstream wss;
        wss << L"OB";
        if (!block.combinedTimeframes.empty()) {
            wss << L" [";
            for (size_t i = 0; i < block.combinedTimeframes.size(); i++) {
                if (i > 0) wss << L"+";
                wss << std::wstring(block.combinedTimeframes[i].begin(), block.combinedTimeframes[i].end());
            }
            wss << L"]";
        }
        
        if (block.isValid == INVALIDATED) {
            wss << L" (Broken)";
        }

        Gdiplus::Font font(L"Arial", std::min(16.0f, (mainRect.Height - barHeight - 5) / 2.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::StringFormat format;
        format.SetAlignment(Gdiplus::StringAlignmentCenter);
        format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::SolidBrush textBrush(g_textColor);
        
        Gdiplus::RectF textLayoutRect(mainRect.X, mainRect.Y, mainRect.Width, mainRect.Height - barHeight - 5);
        g.DrawString(wss.str().c_str(), -1, &font, textLayoutRect, &format, &textBrush);
    }
}