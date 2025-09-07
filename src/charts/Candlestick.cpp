#include "Candlestick.h"
#include "indicators/VolumeProfile.h"
#include "indicators/OrderBlock.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <iomanip>

void DrawCandlestickChart(Gdiplus::Graphics& g, const RECT& rect) {
    float margin = 40.0f;
    float w = static_cast<float>(rect.right - rect.left) - margin * 2;
    float h = static_cast<float>(rect.bottom - rect.top) - margin * 2;
    float chartAreaHeight = h;
    float chartAreaWidth = w;
    float priceAxisWidth = 80.0f;
    float timeAxisHeight = 30.0f;
    
    // La zone de dessin du graphique est la zone centrale
    Gdiplus::RectF chartDrawArea(static_cast<float>(rect.left) + margin,
        static_cast<float>(rect.top) + margin,
        chartAreaWidth - priceAxisWidth,
        chartAreaHeight - timeAxisHeight);
    float chartAreaX = static_cast<float>(rect.left) + margin;
    float chartAreaY = static_cast<float>(rect.top) + margin;

    if (candles.empty()) return;

    // Détermination de la plage de prix et de l'index des bougies visibles
    float rawCandleWidth = chartDrawArea.Width / candles.size();
    float currentCandleWidth = rawCandleWidth * g_zoomLevel;
    if (currentCandleWidth < 1.0f) currentCandleWidth = 1.0f;
    int startIndex = static_cast<int>(std::floor(-g_scrollOffset / currentCandleWidth));
    int endIndex = static_cast<int>(std::ceil((chartDrawArea.Width - g_scrollOffset) / currentCandleWidth));
    startIndex = std::clamp(startIndex, 0, static_cast<int>(candles.size()) - 1);
    endIndex = std::clamp(endIndex, 0, static_cast<int>(candles.size()) - 1);

    if (startIndex > endIndex) return;
    double maxPrice = candles[startIndex].high;
    double minPrice = candles[startIndex].low;
    for (int i = startIndex; i <= endIndex; ++i) {
        if (candles[i].high > maxPrice) maxPrice = candles[i].high;
        if (candles[i].low < minPrice) minPrice = candles[i].low;
    }

    double priceRange = maxPrice - minPrice;
    if (priceRange == 0) priceRange = 1.0f;
    double pricePadding = priceRange * 0.1;
    maxPrice += pricePadding;
    minPrice -= pricePadding;
    priceRange = maxPrice - minPrice;

    g_globalMinPrice = minPrice;
    g_globalMaxPrice = maxPrice;
    g_globalPriceRange = priceRange;

    // Dessin des bougies
    Gdiplus::Pen redPen(Gdiplus::Color(255, 255, 0, 0), 1);
    Gdiplus::Pen greenPen(Gdiplus::Color(255, 0, 255, 0), 1);
    Gdiplus::SolidBrush redBrush(Gdiplus::Color(255, 255, 0, 0));
    Gdiplus::SolidBrush greenBrush(Gdiplus::Color(255, 0, 255, 0));
    for (int i = startIndex; i <= endIndex; ++i) {
        float x = chartDrawArea.X + (i * currentCandleWidth) + g_scrollOffset;
        if (currentCandleWidth < 1.0f) continue;
        float yOpen = chartDrawArea.Y + chartDrawArea.Height * (1 - (static_cast<float>(candles[i].open) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
        float yClose = chartDrawArea.Y + chartDrawArea.Height * (1 - (static_cast<float>(candles[i].close) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
        float yHigh = chartDrawArea.Y + chartDrawArea.Height * (1 - (static_cast<float>(candles[i].high) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
        float yLow = chartDrawArea.Y + chartDrawArea.Height * (1 - (static_cast<float>(candles[i].low) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
        Gdiplus::Pen* pen = (candles[i].close >= candles[i].open) ? &greenPen : &redPen;
        Gdiplus::SolidBrush* brush = (candles[i].close >= candles[i].open) ? &greenBrush : &redBrush;
        g.DrawLine(pen, Gdiplus::PointF(x + currentCandleWidth / 2, yHigh), Gdiplus::PointF(x + currentCandleWidth / 2, yLow));
        float top = std::min(yOpen, yClose);
        float height = std::abs(yClose - yOpen);
        if (height < 1) height = 1;
        g.FillRectangle(brush, x, top, currentCandleWidth - 1, height);
    }
    
    // Axes du graphique
    Gdiplus::Pen axisPen(Gdiplus::Color(255, 200, 200, 200), 1);
    g.DrawLine(&axisPen, chartDrawArea.GetRight(), chartDrawArea.GetTop(), chartDrawArea.GetRight(), chartDrawArea.GetBottom());
    g.DrawLine(&axisPen, chartDrawArea.GetLeft(), chartDrawArea.GetBottom(), chartDrawArea.GetRight(), chartDrawArea.GetBottom());
    
    Gdiplus::FontFamily fontFamily(L"Arial");
    Gdiplus::Font font(&fontFamily, 10, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 200, 200, 200));

    // Labels de l'axe des prix
    Gdiplus::StringFormat priceStringFormat;
    priceStringFormat.SetAlignment(Gdiplus::StringAlignmentNear);
    int numLabelsY = 5;
    for (int i = 0; i <= numLabelsY; ++i) {
        double price = minPrice + (maxPrice - minPrice) * i / numLabelsY;
        float yPos = chartDrawArea.Y + chartDrawArea.Height * (1 - (static_cast<float>(price) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
        std::wstringstream ss;
        ss.precision(2);
        ss << std::fixed << price;
        std::wstring priceStr = ss.str();
        g.DrawString(priceStr.c_str(), -1, &font, Gdiplus::PointF(chartDrawArea.GetRight() + 5, yPos - 7), &priceStringFormat, &textBrush);
    }
    
    // Labels de l'axe du temps
    Gdiplus::StringFormat timeStringFormat;
    timeStringFormat.SetAlignment(Gdiplus::StringAlignmentCenter);
    timeStringFormat.SetLineAlignment(Gdiplus::StringAlignmentNear);
    int numLabelsX = 4;
    for (int i = 0; i <= numLabelsX; ++i) {
        int candleIndex = startIndex + (endIndex - startIndex) * i / numLabelsX;
        if (candleIndex < 0 || candleIndex >= candles.size()) continue;
        CandleData currentCandle = candles[candleIndex];
        std::time_t time = currentCandle.timestamp;
        
        std::tm tm_struct;
        localtime_s(&tm_struct, &time); // Use localtime_s for safer handling
        
        std::wstringstream ssTime;
        if (g_currentInterval == "1m" || g_currentInterval == "5m" || g_currentInterval == "15m") {
            ssTime << std::put_time(&tm_struct, L"%H:%M\n%d/%m");
        } else if (g_currentInterval == "1h" || g_currentInterval == "4h") {
            ssTime << std::put_time(&tm_struct, L"%H:%M\n%d/%m");
        } else if (g_currentInterval == "1d" || g_currentInterval == "1w") {
            ssTime << std::put_time(&tm_struct, L"%d/%m/%Y");
        } else {
            ssTime << std::put_time(&tm_struct, L"%H:%M\n%d/%m");
        }
        
        std::wstring timeStr = ssTime.str();
        float xPos = chartAreaX + (candleIndex * currentCandleWidth) + g_scrollOffset + currentCandleWidth / 2;
        if (xPos >= chartDrawArea.GetLeft() && xPos <= chartDrawArea.GetRight()) {
            g.DrawString(timeStr.c_str(), -1, &font, Gdiplus::PointF(xPos, chartDrawArea.GetBottom() + 5), &timeStringFormat, &textBrush);
        }
    }
    
    // Dessin des indicateurs (EMA, VWAP)
    Gdiplus::Pen indicatorPen(Gdiplus::Color(255, 255, 255, 0), 1.5f);
    if (g_indicatorsEnabled[INDICATOR_EMA50] && !g_ema50.empty()) {
        indicatorPen.SetColor(Gdiplus::Color(255, 255, 255, 0)); // Jaune
        for (int i = startIndex; i < endIndex; ++i) {
            if (i + 1 >= g_ema50.size()) continue;
            float x1 = chartAreaX + (i * currentCandleWidth) + g_scrollOffset + currentCandleWidth / 2;
            float y1 = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(g_ema50[i]) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
            float x2 = chartAreaX + ((i + 1) * currentCandleWidth) + g_scrollOffset + currentCandleWidth / 2;
            float y2 = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(g_ema50[i+1]) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
            g.DrawLine(&indicatorPen, Gdiplus::PointF(x1, y1), Gdiplus::PointF(x2, y2));
        }
    }
    if (g_indicatorsEnabled[INDICATOR_EMA100] && !g_ema100.empty()) {
        indicatorPen.SetColor(Gdiplus::Color(255, 0, 255, 255)); // Cyan
        for (int i = startIndex; i < endIndex; ++i) {
            if (i + 1 >= g_ema100.size()) continue;
            float x1 = chartAreaX + (i * currentCandleWidth) + g_scrollOffset + currentCandleWidth / 2;
            float y1 = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(g_ema100[i]) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
            float x2 = chartAreaX + ((i + 1) * currentCandleWidth) + g_scrollOffset + currentCandleWidth / 2;
            float y2 = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(g_ema100[i+1]) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
            g.DrawLine(&indicatorPen, Gdiplus::PointF(x1, y1), Gdiplus::PointF(x2, y2));
        }
    }
    if (g_indicatorsEnabled[INDICATOR_EMA200] && !g_ema200.empty()) {
        indicatorPen.SetColor(Gdiplus::Color(255, 255, 0, 255)); // Magenta
        for (int i = startIndex; i < endIndex; ++i) {
            if (i + 1 >= g_ema200.size()) continue;
            float x1 = chartAreaX + (i * currentCandleWidth) + g_scrollOffset + currentCandleWidth / 2;
            float y1 = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(g_ema200[i]) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
            float x2 = chartAreaX + ((i + 1) * currentCandleWidth) + g_scrollOffset + currentCandleWidth / 2;
            float y2 = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(g_ema200[i+1]) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
            g.DrawLine(&indicatorPen, Gdiplus::PointF(x1, y1), Gdiplus::PointF(x2, y2));
        }
    }
    if (g_indicatorsEnabled[INDICATOR_VWAP] && !g_vwap.empty()) {
        indicatorPen.SetColor(Gdiplus::Color(255, 0, 255, 0)); // Vert
        for (int i = startIndex; i < endIndex; ++i) {
            if (i + 1 >= g_vwap.size()) continue;
            float x1 = chartAreaX + (i * currentCandleWidth) + g_scrollOffset + currentCandleWidth / 2;
            float y1 = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(g_vwap[i]) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
            float x2 = chartAreaX + ((i + 1) * currentCandleWidth) + g_scrollOffset + currentCandleWidth / 2;
            float y2 = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(g_vwap[i+1]) - static_cast<float>(minPrice)) / static_cast<float>(priceRange));
            g.DrawLine(&indicatorPen, Gdiplus::PointF(x1, y1), Gdiplus::PointF(x2, y2));
        }
    }
    
    if (g_indicatorsEnabled[INDICATOR_ORDERBLOCK]) {
        DrawOrderBlocks(g, rect);
    }
}