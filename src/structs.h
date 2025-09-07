#pragma once

#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <map>
#include <ctime>
#include "enums.h"

struct CandleData {
    time_t timestamp;
    double open;
    double high;
    double low;
    double close;
    double volume;
    double buyerVolume;
    double sellerVolume;
};

struct OrderBlockInfo {
    time_t startTime;
    time_t endTime;
    double high;
    double low;
    double volume;
    double highVolume;
    double lowVolume;
    bool isBullish;
    BlockValidity isValid;
    std::string timeframe;
    std::vector<std::string> combinedTimeframes;
    TrendDirection blockTrend;
    int startCandleIndex;
    int endCandleIndex;
    Gdiplus::Color displayColor;
};

struct VolumeProfileData {
    std::map<int, double> volumePerPriceBucket;
    std::map<int, double> volumeBuyPerBucket;
    std::map<int, double> volumeSellPerBucket;
    double pocPrice = 0.0;
    double vahPrice = 0.0;
    double valPrice = 0.0;
    double maxVolume = 0.0;
    double minSessionPrice = 0.0;
    double maxSessionPrice = 0.0;
    int startCandleIndex = 0;
    int endCandleIndex = 0;
    std::string shapeType = "D";
    std::vector<int> lvnBuckets;
    std::vector<int> hvnBuckets;
};

struct ChartPoint {
    float candleIndexFloat;
    float priceFloat;
};

struct BrushStroke {
    std::vector<ChartPoint> chartPoints;
    Gdiplus::Color color;
    float thickness;
    size_t id;
    std::string timeframe;
};

struct HorizontalLine {
    float price;
    Gdiplus::Color color;
    size_t id;
    std::string timeframe;
};

struct RectangleDrawing {
    ChartPoint p1_chart, p2_chart;
    Gdiplus::Color color;
    size_t id;
    std::string timeframe;
};

struct TextLabel {
    ChartPoint chartPosition;
    std::wstring text;
    Gdiplus::Color color;
    size_t id;
    std::string timeframe;
};