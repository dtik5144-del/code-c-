#include "DrawingTools.h"
#include <algorithm>
#include <cmath>

// Définitions des variables globales
std::vector<CandleData> candles;
float g_scrollOffset = 0.0f;
float g_zoomLevel = 1.0f;
bool g_isPanning = false;
POINT g_lastMousePos;
int g_mouseHoverX = -1;
int g_mouseHoverY = -1;
int g_hoveredCandleIndex = -1;
std::vector<std::string> g_timeframeStrings = {"1m", "5m", "15m", "1h", "4h", "1d", "1w"};
std::string g_currentInterval = "5m";
std::vector<RECT> g_timeframeButtonRects;
int g_hoveredTimeframeButton = -1;
DrawingTool g_currentTool = TOOL_NONE;
std::vector<RECT> g_toolButtonRects;
int g_hoveredToolButton = -1;
std::vector<BrushStroke> g_brushStrokes;
std::vector<HorizontalLine> g_horizontalLines;
std::vector<RectangleDrawing> g_rectangles;
std::vector<TextLabel> g_textLabels;
BrushStroke g_currentBrushStroke;
RectangleDrawing g_currentRectangleDrawing;
bool g_isDrawingRectangle = false;
int g_selectedTextLabelIndex = -1;
bool g_isMovingText = false;
Gdiplus::PointF g_textDragOffset;
std::vector<bool> g_indicatorsEnabled(INDICATOR_COUNT, false);
std::vector<RECT> g_indicatorButtonRects;
int g_hoveredIndicatorButton = -1;
std::vector<double> g_ema50;
std::vector<double> g_ema100;
std::vector<double> g_ema200;
std::vector<double> g_vwap;
std::vector<OrderBlockInfo> g_orderBlocks;
std::vector<double> g_atrValues;
bool g_showHistoricZones = true;
bool g_showVolumetricInfo = true;
bool g_showOnlyTrendOBs = false;
Gdiplus::Color g_bullishOBColor = Gdiplus::Color(255, 0, 128, 0);
Gdiplus::Color g_bearishOBColor = Gdiplus::Color(255, 128, 0, 0);
Gdiplus::Color g_textColor = Gdiplus::Color(255, 255, 255, 255);
std::vector<RECT> g_backgroundButtonsRects;
int g_hoveredBackgroundButton = -1;
BackgroundColorOption g_currentBackground = BG_BLACK;
size_t g_nextDrawingId = 0;
double g_globalMinPrice = 0.0;
double g_globalMaxPrice = 1.0;
double g_globalPriceRange = 1.0;
std::wstring g_inputDialogResult;
double g_atrMultiplier = 3.5;
int g_swingLength = 10;
double g_obAtrMultiplier = 1.0;
int g_atrPeriodForOB = 14;
InvalidationMethod g_invalidationMethod = WICK;

void DrawTimeframeSelector(Gdiplus::Graphics& g, const RECT& rect) {
    Gdiplus::SolidBrush backgroundBrush(Gdiplus::Color(50, 50, 50));
    g.FillRectangle(&backgroundBrush, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
    
    Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 255, 255));
    Gdiplus::FontFamily fontFamily(L"Arial");
    Gdiplus::Font font(&fontFamily, 12, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    
    int buttonWidth = 60;
    int buttonHeight = 25;
    int margin = 5;
    int x = rect.left + margin;
    int y = rect.top + margin;
    
    g_timeframeButtonRects.clear();
    
    for (size_t i = 0; i < g_timeframeStrings.size(); ++i) {
        RECT buttonRect = {x, y, x + buttonWidth, y + buttonHeight};
        g_timeframeButtonRects.push_back(buttonRect);
        
        Gdiplus::Color buttonColor = (g_currentInterval == g_timeframeStrings[i]) ? 
            Gdiplus::Color(100, 100, 200) : 
            (g_hoveredTimeframeButton == i ? Gdiplus::Color(80, 80, 80) : Gdiplus::Color(60, 60, 60));
        
        Gdiplus::SolidBrush brush(buttonColor);
        g.FillRectangle(&brush, x, y, buttonWidth, buttonHeight);
        
        std::wstring wstr(g_timeframeStrings[i].begin(), g_timeframeStrings[i].end());
        Gdiplus::PointF point(x + 5, y + 5);
        g.DrawString(wstr.c_str(), -1, &font, point, &textBrush);
        
        x += buttonWidth + margin;
    }
}

void DrawDrawingToolsSelector(Gdiplus::Graphics& g, const RECT& rect) {
    Gdiplus::SolidBrush backgroundBrush(Gdiplus::Color(60, 60, 60));
    g.FillRectangle(&backgroundBrush, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
    
    Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 255, 255));
    Gdiplus::FontFamily fontFamily(L"Arial");
    Gdiplus::Font font(&fontFamily, 12, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    
    const wchar_t* toolNames[] = {L"None", L"Brush", L"Line", L"Rect", L"Buy", L"Sell", L"Delete"};
    int buttonWidth = 60;
    int buttonHeight = 25;
    int margin = 5;
    int x = rect.left + margin;
    int y = rect.top + margin;
    
    g_toolButtonRects.clear();
    
    for (int i = 0; i <= TOOL_DELETE; ++i) {
        RECT buttonRect = {x, y, x + buttonWidth, y + buttonHeight};
        g_toolButtonRects.push_back(buttonRect);
        
        Gdiplus::Color buttonColor = (g_currentTool == i) ? 
            Gdiplus::Color(100, 100, 200) : 
            (g_hoveredToolButton == i ? Gdiplus::Color(80, 80, 80) : Gdiplus::Color(60, 60, 60));
        
        Gdiplus::SolidBrush brush(buttonColor);
        g.FillRectangle(&brush, x, y, buttonWidth, buttonHeight);
        
        Gdiplus::PointF point(x + 5, y + 5);
        g.DrawString(toolNames[i], -1, &font, point, &textBrush);
        
        x += buttonWidth + margin;
    }
}

void DrawIndicatorsSelector(Gdiplus::Graphics& g, const RECT& rect) {
    Gdiplus::SolidBrush backgroundBrush(Gdiplus::Color(70, 70, 70));
    g.FillRectangle(&backgroundBrush, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
    
    Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 255, 255));
    Gdiplus::FontFamily fontFamily(L"Arial");
    Gdiplus::Font font(&fontFamily, 12, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    
    const wchar_t* indicatorNames[] = {
        L"EMA50", L"EMA100", L"EMA200", L"VWAP", 
        L"OB", L"Trend OB", L"VP", L"Param OB"
    };
    
    int buttonWidth = 80;
    int buttonHeight = 25;
    int margin = 5;
    int x = rect.left + margin;
    int y = rect.top + margin;
    
    g_indicatorButtonRects.clear();
    
    for (int i = 0; i < INDICATOR_COUNT; ++i) {
        RECT buttonRect = {x, y, x + buttonWidth, y + buttonHeight};
        g_indicatorButtonRects.push_back(buttonRect);
        
        Gdiplus::Color buttonColor = g_indicatorsEnabled[i] ? 
            Gdiplus::Color(100, 200, 100) : 
            (g_hoveredIndicatorButton == i ? Gdiplus::Color(80, 80, 80) : Gdiplus::Color(60, 60, 60));
        
        Gdiplus::SolidBrush brush(buttonColor);
        g.FillRectangle(&brush, x, y, buttonWidth, buttonHeight);
        
        Gdiplus::PointF point(x + 5, y + 5);
        g.DrawString(indicatorNames[i], -1, &font, point, &textBrush);
        
        x += buttonWidth + margin;
    }
}

void DrawBackgroundSelector(Gdiplus::Graphics& g, const RECT& rect) {
    Gdiplus::SolidBrush backgroundBrush(Gdiplus::Color(80, 80, 80));
    g.FillRectangle(&backgroundBrush, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
    
    Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 255, 255));
    Gdiplus::FontFamily fontFamily(L"Arial");
    Gdiplus::Font font(&fontFamily, 12, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    
    const wchar_t* bgNames[] = {L"Black", L"Grey", L"Blue"};
    int buttonWidth = 60;
    int buttonHeight = 25;
    int margin = 5;
    int x = rect.right - (buttonWidth + margin) * 3;
    int y = rect.top + margin;
    
    g_backgroundButtonsRects.clear();
    
    for (int i = 0; i <= BG_BLUE; ++i) {
        RECT buttonRect = {x, y, x + buttonWidth, y + buttonHeight};
        g_backgroundButtonsRects.push_back(buttonRect);
        
        Gdiplus::Color buttonColor = (g_currentBackground == i) ? 
            Gdiplus::Color(100, 100, 200) : 
            (g_hoveredBackgroundButton == i ? Gdiplus::Color(80, 80, 80) : Gdiplus::Color(60, 60, 60));
        
        Gdiplus::SolidBrush brush(buttonColor);
        g.FillRectangle(&brush, x, y, buttonWidth, buttonHeight);
        
        Gdiplus::PointF point(x + 5, y + 5);
        g.DrawString(bgNames[i], -1, &font, point, &textBrush);
        
        x += buttonWidth + margin;
    }
}

void DrawUserDrawings(Gdiplus::Graphics& g, const RECT& chartRect) {
    float margin = 40.0f;
    float w = static_cast<float>(chartRect.right - chartRect.left) - margin * 2;
    float chartAreaWidth = w - 80.0f;
    float currentCandleWidth = (candles.empty() || candles.size() < 1) ? 1.0f : (chartAreaWidth / candles.size()) * g_zoomLevel;
    
    // Draw horizontal lines
    for (const auto& line : g_horizontalLines) {
        if (line.timeframe != g_currentInterval) continue;
        
        float screenY = margin + (chartRect.bottom - chartRect.top - margin * 2 - 30.0f) * 
                        (1 - (line.price - g_globalMinPrice) / g_globalPriceRange);
        
        Gdiplus::Pen pen(line.color, 2.0f);
        pen.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawLine(&pen, chartRect.left + margin, screenY, 
                  chartRect.right - margin - 80.0f, screenY);
    }
    
    // Draw rectangles
    for (const auto& rect : g_rectangles) {
        if (rect.timeframe != g_currentInterval) continue;
        
        Gdiplus::PointF p1 = Gdiplus::PointF(
            chartRect.left + margin + rect.p1_chart.candleIndexFloat * currentCandleWidth + g_scrollOffset,
            margin + (chartRect.bottom - chartRect.top - margin * 2 - 30.0f) * 
            (1 - (rect.p1_chart.priceFloat - g_globalMinPrice) / g_globalPriceRange)
        );
        
        Gdiplus::PointF p2 = Gdiplus::PointF(
            chartRect.left + margin + rect.p2_chart.candleIndexFloat * currentCandleWidth + g_scrollOffset,
            margin + (chartRect.bottom - chartRect.top - margin * 2 - 30.0f) * 
            (1 - (rect.p2_chart.priceFloat - g_globalMinPrice) / g_globalPriceRange)
        );
        
        Gdiplus::Pen pen(rect.color, 2.0f);
        g.DrawRectangle(&pen, 
            std::min(p1.X, p2.X), std::min(p1.Y, p2.Y),
            std::abs(p1.X - p2.X), std::abs(p1.Y - p2.Y)
        );
    }
    
    // Draw brush strokes
    for (const auto& stroke : g_brushStrokes) {
        if (stroke.timeframe != g_currentInterval || stroke.chartPoints.size() < 2) continue;
        
        Gdiplus::Pen pen(stroke.color, stroke.thickness);
        
        for (size_t i = 0; i < stroke.chartPoints.size() - 1; ++i) {
            Gdiplus::PointF p1 = Gdiplus::PointF(
                chartRect.left + margin + stroke.chartPoints[i].candleIndexFloat * currentCandleWidth + g_scrollOffset,
                margin + (chartRect.bottom - chartRect.top - margin * 2 - 30.0f) * 
                (1 - (stroke.chartPoints[i].priceFloat - g_globalMinPrice) / g_globalPriceRange)
            );
            
            Gdiplus::PointF p2 = Gdiplus::PointF(
                chartRect.left + margin + stroke.chartPoints[i+1].candleIndexFloat * currentCandleWidth + g_scrollOffset,
                margin + (chartRect.bottom - chartRect.top - margin * 2 - 30.0f) * 
                (1 - (stroke.chartPoints[i+1].priceFloat - g_globalMinPrice) / g_globalPriceRange)
            );
            
            g.DrawLine(&pen, p1, p2);
        }
    }
    
    // Draw text labels
    Gdiplus::FontFamily fontFamily(L"Arial");
    Gdiplus::Font font(&fontFamily, 12, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    
    for (const auto& label : g_textLabels) {
        if (label.timeframe != g_currentInterval) continue;
        
        Gdiplus::PointF screenPos = Gdiplus::PointF(
            chartRect.left + margin + label.chartPosition.candleIndexFloat * currentCandleWidth + g_scrollOffset,
            margin + (chartRect.bottom - chartRect.top - margin * 2 - 30.0f) * 
            (1 - (label.chartPosition.priceFloat - g_globalMinPrice) / g_globalPriceRange)
        );
        
        Gdiplus::SolidBrush brush(label.color);
        g.DrawString(label.text.c_str(), -1, &font, screenPos, &brush);
    }
    
    // Draw current rectangle being drawn
    if (g_isDrawingRectangle) {
        Gdiplus::PointF p1 = Gdiplus::PointF(
            chartRect.left + margin + g_currentRectangleDrawing.p1_chart.candleIndexFloat * currentCandleWidth + g_scrollOffset,
            margin + (chartRect.bottom - chartRect.top - margin * 2 - 30.0f) * 
            (1 - (g_currentRectangleDrawing.p1_chart.priceFloat - g_globalMinPrice) / g_globalPriceRange)
        );
        
        Gdiplus::PointF p2 = Gdiplus::PointF(
            chartRect.left + margin + g_currentRectangleDrawing.p2_chart.candleIndexFloat * currentCandleWidth + g_scrollOffset,
            margin + (chartRect.bottom - chartRect.top - margin * 2 - 30.0f) * 
            (1 - (g_currentRectangleDrawing.p2_chart.priceFloat - g_globalMinPrice) / g_globalPriceRange)
        );
        
        Gdiplus::Pen pen(g_currentRectangleDrawing.color, 2.0f);
        pen.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawRectangle(&pen, 
            std::min(p1.X, p2.X), std::min(p1.Y, p2.Y),
            std::abs(p1.X - p2.X), std::abs(p1.Y - p2.Y)
        );
    }
}