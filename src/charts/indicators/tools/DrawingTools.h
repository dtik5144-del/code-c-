#pragma once

#include <windows.h>
#include <gdiplus.h>
#include <vector>
#include <string>

// Enums
enum DrawingTool {
    TOOL_NONE,
    TOOL_BRUSH,
    TOOL_HORIZONTAL_LINE,
    TOOL_RECTANGLE,
    TOOL_BUY,
    TOOL_SELL,
    TOOL_DELETE
};

enum IndicatorType {
    INDICATOR_EMA50,
    INDICATOR_EMA100,
    INDICATOR_EMA200,
    INDICATOR_VWAP,
    INDICATOR_ORDERBLOCK,
    INDICATOR_SHOW_TREND_OB,
    INDICATOR_VOLUME_PROFILE,
    INDICATOR_PARAM_OB,
    INDICATOR_COUNT
};

enum BackgroundColorOption {
    BG_BLACK,
    BG_GREY,
    BG_BLUE
};

enum InvalidationMethod {
    WICK,
    CLOSE
};

// Structs
struct ChartPoint {
    float candleIndexFloat;
    float priceFloat;
};

struct BrushStroke {
    std::vector<ChartPoint> chartPoints;
    Gdiplus::Color color;
    float thickness;
    std::string timeframe;
    size_t id;
};

struct HorizontalLine {
    double price;
    Gdiplus::Color color;
    std::string timeframe;
    size_t id;
};

struct RectangleDrawing {
    ChartPoint p1_chart;
    ChartPoint p2_chart;
    Gdiplus::Color color;
    std::string timeframe;
    size_t id;
};

struct TextLabel {
    ChartPoint chartPosition;
    std::wstring text;
    Gdiplus::Color color;
    std::string timeframe;
    size_t id;
};

struct OrderBlockInfo {
    int startIndex;
    int endIndex;
    bool isBullish;
    double high;
    double low;
    std::string timeframe;
};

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

// Function declarations
void DrawTimeframeSelector(Gdiplus::Graphics& g, const RECT& rect);
void DrawDrawingToolsSelector(Gdiplus::Graphics& g, const RECT& rect);
void DrawIndicatorsSelector(Gdiplus::Graphics& g, const RECT& rect);
void DrawBackgroundSelector(Gdiplus::Graphics& g, const RECT& rect);
void DrawUserDrawings(Gdiplus::Graphics& g, const RECT& chartRect);

// Global variables declarations
extern std::vector<CandleData> candles;
extern float g_scrollOffset;
extern float g_zoomLevel;
extern bool g_isPanning;
extern POINT g_lastMousePos;
extern int g_mouseHoverX;
extern int g_mouseHoverY;
extern int g_hoveredCandleIndex;
extern std::vector<std::string> g_timeframeStrings;
extern std::string g_currentInterval;
extern std::vector<RECT> g_timeframeButtonRects;
extern int g_hoveredTimeframeButton;
extern DrawingTool g_currentTool;
extern std::vector<RECT> g_toolButtonRects;
extern int g_hoveredToolButton;
extern std::vector<BrushStroke> g_brushStrokes;
extern std::vector<HorizontalLine> g_horizontalLines;
extern std::vector<RectangleDrawing> g_rectangles;
extern std::vector<TextLabel> g_textLabels;
extern BrushStroke g_currentBrushStroke;
extern RectangleDrawing g_currentRectangleDrawing;
extern bool g_isDrawingRectangle;
extern int g_selectedTextLabelIndex;
extern bool g_isMovingText;
extern Gdiplus::PointF g_textDragOffset;
extern std::vector<bool> g_indicatorsEnabled;
extern std::vector<RECT> g_indicatorButtonRects;
extern int g_hoveredIndicatorButton;
extern std::vector<double> g_ema50;
extern std::vector<double> g_ema100;
extern std::vector<double> g_ema200;
extern std::vector<double> g_vwap;
extern std::vector<OrderBlockInfo> g_orderBlocks;
extern std::vector<double> g_atrValues;
extern bool g_showHistoricZones;
extern bool g_showVolumetricInfo;
extern bool g_showOnlyTrendOBs;
extern Gdiplus::Color g_bullishOBColor;
extern Gdiplus::Color g_bearishOBColor;
extern Gdiplus::Color g_textColor;
extern std::vector<RECT> g_backgroundButtonsRects;
extern int g_hoveredBackgroundButton;
extern BackgroundColorOption g_currentBackground;
extern size_t g_nextDrawingId;
extern double g_globalMinPrice;
extern double g_globalMaxPrice;
extern double g_globalPriceRange;
extern std::wstring g_inputDialogResult;
extern double g_atrMultiplier;
extern int g_swingLength;
extern double g_obAtrMultiplier;
extern int g_atrPeriodForOB;
extern InvalidationMethod g_invalidationMethod;