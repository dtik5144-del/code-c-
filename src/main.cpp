#include <windows.h>
#include <gdiplus.h>
#include <wininet.h>
#include <vector>
#include <string>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <random>
#include <numeric>
#include <map>
#include <chrono>
#include <unordered_map>
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include "json.hpp"
#include "charts/Candlestick.h"
#include "charts/Footprint.h"
#include "charts/Heatmap.h"
#include "indicators/VolumeProfile.h"
#include "indicators/OrderBlock.h"
#include "indicators/Tape.h"
#include "indicators/TickStrike.h"
#include "tools/DrawingTools.h"

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "wininet.lib")

using json = nlohmann::json;
using namespace Gdiplus;
using namespace std;
using namespace std::chrono;

// Global Variables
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
PointF g_textDragOffset;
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
Color g_bullishOBColor = Color(255, 0, 128, 0);
Color g_bearishOBColor = Color(255, 128, 0, 0);
Color g_textColor = Color(255, 255, 255, 255);
std::vector<RECT> g_backgroundButtonsRects;
int g_hoveredBackgroundButton = -1;
BackgroundColorOption g_currentBackground = BG_BLACK;
size_t g_nextDrawingId = 0;
double g_globalMinPrice = 0.0f;
double g_globalMaxPrice = 0.0f;
double g_globalPriceRange = 1.0f;

std::wstring g_inputDialogResult;
double g_atrMultiplier = 3.5;
int g_swingLength = 10;
double g_obAtrMultiplier = 1.0;
int g_atrPeriodForOB = 14;
InvalidationMethod g_invalidationMethod = WICK;

// Heatmap, Footprint, TickStrike globals
Heatmap* g_heatmap = nullptr;
Footprint* g_footprint = nullptr;
TickStrike* g_tickstrike = nullptr;

// Function Declarations
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
std::string GetStockDataFromBinance(const std::string& symbol, const std::string& apiKey, const std::string& interval);
void ParseCandleData(const std::string& jsonData);
void GenerateDummyData(int numCandles, const std::string& interval);
std::string LoadApiKey();
void FetchAndParseData(const std::string& symbol, const std::string& apiKey, const std::string& interval);
void CalculateAllIndicators();
std::vector<double> calculateEMA(int period);
std::vector<double> calculateVWAP();
PointF ChartPointToScreen(ChartPoint chartPoint, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange, float scrollOffset);
ChartPoint ScreenToChartPoint(PointF screenPoint, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange, float scrollOffset);
bool IsPointInRect(int x, int y, const RECT& rect);
bool IsPointOnTextLabel(PointF mousePos, const TextLabel& label, Graphics& g, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange);
bool IsPointOnHorizontalLine(PointF mousePos, const HorizontalLine& line, float tolerance, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange);
bool IsPointInRectangleDrawing(PointF mousePos, const RectangleDrawing& rectDraw, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange);
bool IsPointNearBrushStroke(PointF mousePos, const BrushStroke& stroke, float tolerance, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange);
void LoadDummyData();
void DrawAll(Graphics& g, const RECT& rc);

std::wstring GetInputTextFromUser(HWND hwnd, const std::wstring& prompt, const std::wstring& defaultText) {
    MessageBoxW(hwnd, (L"Cette fonctionnalité est en cours de développement.\n" + prompt + L"\nLa valeur actuelle est: " + defaultText).c_str(), L"Paramètre OB", MB_OK);
    return defaultText;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

    // Crée les objets pour Heatmap, Footprint, TickStrike
    g_heatmap = new Heatmap({200, 10.0});
    g_footprint = new Footprint({50, 5.0});
    g_tickstrike = new TickStrike({5, 5, 20.0});
    LoadDummyData();

    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "TradingViewClone";
    RegisterClassEx(&wc);

    HWND hwnd = CreateWindowEx(0, "TradingViewClone", "TradingView Clone - BTC/USDT",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        1200, 800, nullptr, nullptr, hInstance, nullptr);
    if (hwnd == nullptr) {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    std::string apiKey = LoadApiKey();
    FetchAndParseData("BTCUSDT", apiKey, g_currentInterval);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // Cleanup
    delete g_heatmap;
    delete g_footprint;
    delete g_tickstrike;

    GdiplusShutdown(gdiplusToken);
    return static_cast<int>(msg.wParam);
}

// Fonctions utilitaires
std::string GetStockDataFromBinance(const std::string& symbol, const std::string& apiKey, const std::string& interval) {
    HINTERNET hInternet = InternetOpen("BinanceClient", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
    if (!hInternet) {
        std::cerr << "Erreur : InternetOpen a échoué. Code d'erreur : " << GetLastError() << std::endl;
        return "";
    }

    std::string url = "/api/v3/klines?symbol=" + symbol + "&interval=" + interval + "&limit=500";
    HINTERNET hConnect = InternetConnectA(hInternet, "api.binance.com", INTERNET_DEFAULT_HTTPS_PORT, NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
    if (!hConnect) {
        std::cerr << "Erreur de connexion à Binance. Code d'erreur : " << GetLastError() << std::endl;
        InternetCloseHandle(hInternet);
        return "";
    }

    HINTERNET hRequest = HttpOpenRequestA(hConnect, "GET", url.c_str(), NULL, NULL, NULL, INTERNET_FLAG_SECURE, 0);
    if (!hRequest) {
        std::cerr << "Erreur : HttpOpenRequest a échoué. Code d'erreur : " << GetLastError() << std::endl;
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return "";
    }

    if (!HttpSendRequestA(hRequest, NULL, 0, NULL, 0)) {
        std::cerr << "Erreur lors de l'envoi de la requête : " << GetLastError() << std::endl;
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return "";
    }

    char buffer[4096];
    DWORD bytesRead;
    std::ostringstream response;
    while (InternetReadFile(hRequest, buffer, sizeof(buffer), &bytesRead) && bytesRead != 0) {
        response.write(buffer, bytesRead);
    }

    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);

    return response.str();
}

void ParseCandleData(const std::string& jsonData) {
    candles.clear();
    try {
        auto j = json::parse(jsonData);
        if (!j.is_array()) {
            std::cerr << "Erreur : La réponse JSON de Binance n'est pas un tableau."
                << std::endl;
            return;
        }
        std::vector<CandleData> tempCandles;
        for (const auto& kline : j) {
            if (!kline.is_array() || kline.size() < 11) {
                std::cerr << "Avertissement : Élément kline malformé ou incomplet."
                    << std::endl;
                continue;
            }
            try {
                time_t timestampS = static_cast<time_t>(kline[0].get<long long>() / 1000);
                double open = std::stod(kline[1].get<std::string>());
                double high = std::stod(kline[2].get<std::string>());
                double low = std::stod(kline[3].get<std::string>());
                double close = std::stod(kline[4].get<std::string>());
                double volume = std::stod(kline[5].get<std::string>());
                double buyerVolume = std::stod(kline[9].get<std::string>());
                double sellerVolume = volume - buyerVolume;
                tempCandles.push_back(CandleData{ timestampS, open, high, low, close, volume, buyerVolume, sellerVolume });
            } catch (const std::exception& inner_e) {
                std::cerr << "Erreur lors de l'extraction des données de bougie Binance : " << inner_e.what() << std::endl;
            }
        }
        candles = tempCandles;
    } catch (const json::parse_error& e) {
        std::cerr << "Erreur lors de l'analyse JSON (Binance) : " << e.what() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Erreur lors de l'analyse des données JSON (Binance générique) : " << e.what() << std::endl;
    }
}

void GenerateDummyData(int numCandles, const std::string& interval) {
    candles.clear();
    std::mt19937 rng(std::time(nullptr));
    std::uniform_real_distribution<double> priceDist(200.0, 300.0);
    std::uniform_real_distribution<double> changeDist(-5.0, 5.0);
    std::uniform_int_distribution<long> volumeDist(100000, 5000000);

    double lastClose = priceDist(rng);
    long intervalSeconds = 0;
    if (interval.back() == 'm') {
        intervalSeconds = std::stoi(interval.substr(0, interval.length() - 1)) * 60;
    } else if (interval.back() == 'h') {
        intervalSeconds = std::stoi(interval.substr(0, interval.length() - 1)) * 60 * 60;
    } else if (interval.back() == 'd') {
        intervalSeconds = std::stoi(interval.substr(0, interval.length() - 1)) * 24 * 60 * 60;
    } else if (interval.back() == 'w') {
        intervalSeconds = std::stoi(interval.substr(0, interval.length() - 1)) * 7 * 24 * 60 * 60;
    } else {
        intervalSeconds = 5 * 60;
    }

    for (int i = 0; i < numCandles; ++i) {
        CandleData c;
        c.timestamp = static_cast<time_t>(std::time(nullptr) - (numCandles - 1 - i) * intervalSeconds);
        c.open = lastClose;
        c.close = c.open + changeDist(rng);
        c.high = std::max({c.open, c.close, c.open + std::abs(changeDist(rng) / 2.0)});
        c.low = std::min({c.open, c.close, c.open - std::abs(changeDist(rng) / 2.0)});
        c.volume = static_cast<double>(volumeDist(rng));

        if (c.close >= c.open) {
            c.buyerVolume = c.volume * (0.5 + (static_cast<double>(rand()) / RAND_MAX) * 0.4);
            c.sellerVolume = c.volume - c.buyerVolume;
        } else {
            c.sellerVolume = c.volume * (0.5 + (static_cast<double>(rand()) / RAND_MAX) * 0.4);
            c.buyerVolume = c.volume - c.sellerVolume;
        }

        c.open = std::clamp(c.open, 150.0, 350.0);
        c.close = std::clamp(c.close, 150.0, 350.0);
        c.high = std::clamp(c.high, 150.0, 350.0);
        c.low = std::clamp(c.low, 150.0, 350.0);
        candles.push_back(c);
        lastClose = c.close;
    }
    std::cerr << "Génération de " << numCandles << " bougies de données de test pour l'intervalle " << interval << "."
        << std::endl;
}

std::string LoadApiKey() {
    std::ifstream keyFile("api_key.txt");
    if (keyFile.is_open()) {
        std::string apiKey;
        std::getline(keyFile, apiKey);
        return apiKey;
    }
    return "";
}

void FetchAndParseData(const std::string& symbol, const std::string& apiKey, const std::string& interval) {
    std::cerr << "Fetching data for interval: " << interval << std::endl;
    
    std::string rawJson = GetStockDataFromBinance(symbol, apiKey, interval);
    if (rawJson.empty()) {
        std::cerr << "Erreur : Impossible de récupérer les données de Binance. Tentative de génération de données de test."
            << std::endl;
        GenerateDummyData(200, interval);
    } else {
        std::cerr << "Réponse JSON de Binance (tronquée) : " << rawJson.substr(0, std::min((size_t)200, rawJson.length())) << "..." << std::endl;
        ParseCandleData(rawJson);
        if (candles.empty()) {
            std::cerr << "Aucune bougie parsée depuis l'API. Tentative de génération de données de test."
                << std::endl;
            GenerateDummyData(200, interval);
        }
    }
    std::cerr << "Nombre final de bougies chargées/générées : " << candles.size() << std::endl;
    if (!candles.empty()) {
        g_globalMaxPrice = candles[0].high;
        g_globalMinPrice = candles[0].low;
        for (const auto& candle : candles) {
            if (candle.high > g_globalMaxPrice) g_globalMaxPrice = candle.high;
            if (candle.low < g_globalMinPrice) g_globalMinPrice = candle.low;
        }
        g_globalPriceRange = g_globalMaxPrice - g_globalMinPrice;
        if (g_globalPriceRange == 0) g_globalPriceRange = 1.0;
        double globalPadding = g_globalPriceRange * 0.1;
        g_globalMaxPrice += globalPadding;
        g_globalMinPrice -= globalPadding;
        g_globalPriceRange = g_globalMaxPrice - g_globalMinPrice;
        if (g_globalPriceRange == 0) g_globalPriceRange = 1.0;
    } else {
        g_globalMinPrice = 0.0;
        g_globalMaxPrice = 1.0;
        g_globalPriceRange = 1.0;
    }

    g_scrollOffset = 0.0f;
    g_zoomLevel = 1.0f;
    g_currentTool = TOOL_NONE;
    g_isDrawingRectangle = false;
    g_isMovingText = false;
    g_selectedTextLabelIndex = -1;
    CalculateAllIndicators();
}

void CalculateAllIndicators() {
    if (candles.empty()) {
        g_ema50.clear();
        g_ema100.clear();
        g_ema200.clear();
        g_vwap.clear();
        g_orderBlocks.clear();
        g_atrValues.clear();
        g_volumeProfiles.clear();
        return;
    }
    g_ema50 = calculateEMA(50);
    g_ema100 = calculateEMA(100);
    g_ema200 = calculateEMA(200);
    g_vwap = calculateVWAP();
    DetectOrderBlocks(candles);
    CalculateVolumeProfile();
}

std::vector<double> calculateEMA(int period) {
    std::vector<double> ema(candles.size());
    if (candles.empty() || period <= 0 || period > candles.size()) return ema;
    double multiplier = 2.0 / (period + 1);
    double sum = 0;
    for (int i = 0; i < period; ++i) sum += candles[i].close;
    ema[period - 1] = sum / period;
    for (int i = period; i < candles.size(); ++i) {
        ema[i] = ((candles[i].close - ema[i-1]) * multiplier) + ema[i-1];
    }
    return ema;
}

std::vector<double> calculateVWAP() {
    std::vector<double> vwap(candles.size());
    if (candles.empty()) return vwap;
    double cumulativeTPV = 0;
    double cumulativeVolume = 0;
    for (size_t i = 0; i < candles.size(); ++i) {
        double typicalPrice = (candles[i].high + candles[i].low + candles[i].close) / 3.0;
        cumulativeTPV += typicalPrice * candles[i].volume;
        cumulativeVolume += candles[i].volume;
        if (cumulativeVolume > 0) {
            vwap[i] = cumulativeTPV / cumulativeVolume;
        } else {
            vwap[i] = candles[i].close;
        }
    }
    return vwap;
}

PointF ChartPointToScreen(ChartPoint chartPoint, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange, float scrollOffset) {
    float w = static_cast<float>(chartRect.right - chartRect.left) - margin * 2;
    float h = static_cast<float>(chartRect.bottom - chartRect.top) - margin * 2;
    float chartAreaWidth = w - 80.0f;
    float chartAreaHeight = h - 30.0f;
    float chartAreaX = static_cast<float>(chartRect.left) + margin;
    float chartAreaY = static_cast<float>(chartRect.top) + margin;
    float screenX = chartAreaX + (chartPoint.candleIndexFloat * currentCandleWidth) + scrollOffset;
    float screenY = chartAreaY + chartAreaHeight * (1 - (chartPoint.priceFloat - static_cast<float>(globalMinPrice)) / static_cast<float>(globalPriceRange));
    return PointF(screenX, screenY);
}

ChartPoint ScreenToChartPoint(PointF screenPoint, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange, float scrollOffset) {
    float w = static_cast<float>(chartRect.right - chartRect.left) - margin * 2;
    float h = static_cast<float>(chartRect.bottom - chartRect.top) - margin * 2;
    float chartAreaWidth = w - 80.0f;
    float chartAreaHeight = h - 30.0f;
    float chartAreaX = static_cast<float>(chartRect.left) + margin;
    float chartAreaY = static_cast<float>(chartRect.top) + margin;
    float relativeX = screenPoint.X - (chartAreaX + scrollOffset);
    float relativeY = screenPoint.Y - chartAreaY;
    float candleIndexFloat = (relativeX / currentCandleWidth);
    float priceFloat = static_cast<float>(globalMinPrice) + static_cast<float>(globalPriceRange) * (1 - (relativeY / chartAreaHeight));
    return {candleIndexFloat, priceFloat};
}

bool IsPointInRect(int x, int y, const RECT& rect) {
    return x >= rect.left && x <= rect.right && y >= rect.top && y <= rect.bottom;
}

bool IsPointOnTextLabel(PointF mousePos, const TextLabel& label, Graphics& g, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange) {
    Gdiplus::FontFamily fontFamily(L"Arial");
    Gdiplus::Font textFont(&fontFamily, 12, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::RectF textBounds;
    HDC hdc = GetDC(NULL);
    Graphics tempG(hdc);
    tempG.MeasureString(label.text.c_str(), -1, &textFont, PointF(0, 0), &textBounds);
    ReleaseDC(NULL, hdc);
    PointF screenPos = ChartPointToScreen(label.chartPosition, chartRect, margin, currentCandleWidth, globalMinPrice, globalPriceRange, g_scrollOffset);
    Gdiplus::RectF actualBounds(screenPos.X, screenPos.Y, textBounds.Width, textBounds.Height);
    return actualBounds.Contains(mousePos);
}

bool IsPointOnHorizontalLine(PointF mousePos, const HorizontalLine& line, float tolerance, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange) {
    float screenY = ChartPointToScreen({0, (float)line.price}, chartRect, margin, currentCandleWidth, globalMinPrice, globalPriceRange, g_scrollOffset).Y;
    float chartLeft = static_cast<float>(chartRect.left) + margin;
    float chartRight = static_cast<float>(chartRect.right) - margin - 80.0f;
    return mousePos.X >= chartLeft && mousePos.X <= chartRight && std::abs(mousePos.Y - screenY) <= tolerance;
}

bool IsPointInRectangleDrawing(PointF mousePos, const RectangleDrawing& rectDraw, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange) {
    PointF screenP1 = ChartPointToScreen(rectDraw.p1_chart, chartRect, margin, currentCandleWidth, globalMinPrice, globalPriceRange, g_scrollOffset);
    PointF screenP2 = ChartPointToScreen(rectDraw.p2_chart, chartRect, margin, currentCandleWidth, globalMinPrice, globalPriceRange, g_scrollOffset);
    Gdiplus::RectF actualRect(std::min(screenP1.X, screenP2.X), std::min(screenP1.Y, screenP2.Y),
        std::abs(screenP1.X - screenP2.X), std::abs(screenP1.Y - screenP2.Y));
    return actualRect.Contains(mousePos);
}

bool IsPointNearBrushStroke(PointF mousePos, const BrushStroke& stroke, float tolerance, const RECT& chartRect, float margin, float currentCandleWidth, double globalMinPrice, double globalPriceRange) {
    if (stroke.chartPoints.size() < 2) return false;
    std::vector<PointF> screenPoints;
    for(const auto& cp : stroke.chartPoints) {
        screenPoints.push_back(ChartPointToScreen(cp, chartRect, margin, currentCandleWidth, globalMinPrice, globalPriceRange, g_scrollOffset));
    }
    for (size_t i = 0; i < screenPoints.size() - 1; ++i) {
        PointF p1 = screenPoints[i];
        PointF p2 = screenPoints[i+1];
        float dx = p2.X - p1.X;
        float dy = p2.Y - p1.Y;
        float lenSq = dx * dx + dy * dy;
        if (lenSq == 0) {
            if (std::sqrt(std::pow(mousePos.X - p1.X, 2) + std::pow(mousePos.Y - p1.Y, 2)) <= tolerance) return true;
            continue;
        }
        float t = ((mousePos.X - p1.X) * dx + (mousePos.Y - p1.Y) * dy) / lenSq;
        t = std::clamp(t, 0.0f, 1.0f);
        PointF closestPoint(p1.X + t * dx, p1.Y + t * dy);
        float distSq = std::pow(mousePos.X - closestPoint.X, 2) + std::pow(mousePos.Y - closestPoint.Y, 2);
        if (std::sqrt(distSq) <= tolerance) return true;
    }
    return false;
}

void LoadDummyData() {
    // --- Heatmap ---
    std::vector<HeatmapLevel> lvls;
    for (int i = 0; i < 50; i++) {
        lvls.push_back({ 100.0 + i, (double)(rand() % 1000) });
    }
    g_heatmap->updateLevels(lvls);

    // --- Footprint ---
    FootprintBar bar;
    bar.ts = time(nullptr);
    for (int i = 0; i < 20; i++) {
        bar.cells.push_back({ 100.0 + i, double(rand() % 200), double(rand() % 200) });
    }
    bar.delta = 0;
    bar.totalVolume = 0;
    for (auto& c : bar.cells) {
        bar.delta += (c.askVolume - c.bidVolume);
        bar.totalVolume += (c.askVolume + c.bidVolume);
    }
    bar.pocPrice = bar.cells[10].price;
    g_footprint->addBar(bar);

    // --- TickStrike ---
    int64_t now = time(nullptr);
    for (int i = 0; i < 30; i++) {
        Tick t;
        t.ts = now + i;
        t.price = 100.0 + (rand() % 20);
        t.volume = (rand() % 50) + 1;
        t.aggressiveBuy = (rand() % 2 == 0);
        g_tickstrike->addTick(t);
    }
}

void DrawAll(Graphics& g, const RECT& rc) {
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;

    int panelW = w / 3;

    // Heatmap panel
    Rect rHeat(rc.left, rc.top, panelW, h);
    g_heatmap->draw(g, rHeat, 100.0, 150.0);

    // Footprint panel
    Rect rFoot(rc.left + panelW, rc.top, panelW, h);
    g_footprint->draw(g, rFoot);

    // TickStrike panel
    Rect rTick(rc.left + 2 * panelW, rc.top, panelW, h);
    auto indexToTs = [](int x) { return (int64_t)time(nullptr) - 50 + x; };
    g_tickstrike->draw(g, rTick, indexToTs);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            break;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            Graphics g(hdc);

            RECT clientRect;
            GetClientRect(hwnd, &clientRect);
            Gdiplus::Color backgroundColor;
            if (g_currentBackground == BG_GREY) {
                backgroundColor = Gdiplus::Color(255, 30, 30, 30);
            } else if (g_currentBackground == BG_BLUE) {
                backgroundColor = Gdiplus::Color(255, 10, 15, 30);
            } else {
                backgroundColor = Gdiplus::Color(255, 0, 0, 0);
            }

            Gdiplus::Bitmap backBuffer(clientRect.right, clientRect.bottom, &g);
            Graphics* bufferGraphics = Graphics::FromImage(&backBuffer);
            bufferGraphics->Clear(backgroundColor);

            int topBarHeight = 35;
            int secondBarHeight = 35;
            int thirdBarHeight = 35;
            RECT timeframeSelectorRect = {clientRect.left, clientRect.top, clientRect.right, clientRect.top + topBarHeight};
            RECT drawingToolsSelectorRect = {clientRect.left, clientRect.top + topBarHeight, clientRect.right, clientRect.top + topBarHeight + secondBarHeight};
            RECT indicatorsSelectorRect = {clientRect.left, clientRect.top + topBarHeight + secondBarHeight, clientRect.right, clientRect.top + topBarHeight + secondBarHeight + thirdBarHeight};
            RECT backgroundSelectorRect = {clientRect.left, clientRect.top, clientRect.right, clientRect.top + topBarHeight};
            
            RECT chartRect = {clientRect.left, clientRect.top + topBarHeight + secondBarHeight + thirdBarHeight, clientRect.right, clientRect.bottom};
            DrawTimeframeSelector(*bufferGraphics, timeframeSelectorRect);
            DrawDrawingToolsSelector(*bufferGraphics, drawingToolsSelectorRect);
            DrawIndicatorsSelector(*bufferGraphics, indicatorsSelectorRect);
            DrawBackgroundSelector(*bufferGraphics, backgroundSelectorRect);
            
            // Dessiner le Volume Profile AVANT le graphique pour qu'il soit en arrière-plan
            if (g_indicatorsEnabled[INDICATOR_VOLUME_PROFILE]) {
                DrawVolumeProfile(*bufferGraphics, chartRect);
            }

            // Dessiner le graphique des bougies, les indicateurs et les dessins
            DrawCandlestickChart(*bufferGraphics, chartRect);
            DrawUserDrawings(*bufferGraphics, chartRect);
            
            float margin = 40.0f;
            float w = static_cast<float>(clientRect.right - clientRect.left) - margin * 2;
            float chartAreaWidth = w - 80.0f;
            float currentCandleWidth = 0.0f;
            int startIndex = 0;
            int endIndex = 0;
            
            if (!candles.empty()) {
                currentCandleWidth = (chartAreaWidth / candles.size()) * g_zoomLevel;
                if (currentCandleWidth < 1.0f) currentCandleWidth = 1.0f;
                startIndex = static_cast<int>(std::floor(-g_scrollOffset / currentCandleWidth));
                endIndex = static_cast<int>(std::ceil((chartAreaWidth - g_scrollOffset) / currentCandleWidth));
                startIndex = std::clamp(startIndex, 0, static_cast<int>(candles.size()) - 1);
                endIndex = std::clamp(endIndex, 0, static_cast<int>(candles.size()) - 1);
            }

            if (g_hoveredCandleIndex != -1 && g_hoveredCandleIndex >= startIndex && g_hoveredCandleIndex <= endIndex) {
                Gdiplus::Pen crosshairPen(Gdiplus::Color(150, 255, 255, 255), 1);
                crosshairPen.SetDashStyle(Gdiplus::DashStyleDot);
                float hoveredX = (float)clientRect.left + margin + (g_hoveredCandleIndex * currentCandleWidth) + g_scrollOffset + currentCandleWidth / 2;
                bufferGraphics->DrawLine(&crosshairPen, hoveredX, static_cast<float>(chartRect.top) + margin, hoveredX, static_cast<float>(chartRect.bottom) - margin - 30.0f);
                bufferGraphics->DrawLine(&crosshairPen, static_cast<float>(clientRect.left) + margin, static_cast<float>(g_mouseHoverY), static_cast<float>(clientRect.right) - margin - 80.0f, static_cast<float>(g_mouseHoverY));
                
                if (!candles.empty()) {
                    CandleData hoveredCandle = candles[g_hoveredCandleIndex];
                    std::time_t time = hoveredCandle.timestamp;
                    std::tm tm_struct;
                    localtime_s(&tm_struct, &time);

                    std::wstringstream tooltipSs;
                    tooltipSs << L"Date: " << std::put_time(&tm_struct, L"%d/%m/%Y %H:%M") << L"\n"
                                   << L"O: " << std::fixed << std::setprecision(2) << hoveredCandle.open << L"\n"
                                   << L"H: " << std::fixed << std::setprecision(2)
                                   << hoveredCandle.high << L"\n"
                                   << L"L: " << std::fixed << std::setprecision(2) << hoveredCandle.low << L"\n"
                                   << L"C: " << std::fixed << std::setprecision(2) << hoveredCandle.close << L"\n"
                                   << L"V: " << hoveredCandle.volume;
                    std::wstring tooltipStr = tooltipSs.str();
                    Gdiplus::SolidBrush tooltipBackgroundBrush(Gdiplus::Color(200, 50, 50, 50));
                    Gdiplus::SolidBrush tooltipTextBrush(Gdiplus::Color(255, 255, 255, 255));
                    Gdiplus::RectF textBounds;
                    Gdiplus::FontFamily fontFamily(L"Arial");
                    Gdiplus::Font tooltipFont(&fontFamily, 9, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
                    bufferGraphics->MeasureString(tooltipStr.c_str(), -1, &tooltipFont, Gdiplus::PointF(0, 0), &textBounds);
                    float tooltipWidth = textBounds.Width + 10;
                    float tooltipHeight = textBounds.Height + 10;
                    float tooltipX = hoveredX + 10;
                    if (tooltipX + tooltipWidth > clientRect.right - margin - 80.0f) tooltipX = hoveredX - tooltipWidth - 10;
                    float tooltipY = static_cast<float>(g_mouseHoverY) - tooltipHeight / 2;
                    if (tooltipY < chartRect.top + margin) tooltipY = chartRect.top + margin;
                    if (tooltipY + tooltipHeight > chartRect.bottom - margin - 30.0f) tooltipY = chartRect.bottom - margin - 30.0f - tooltipHeight;
                    bufferGraphics->FillRectangle(&tooltipBackgroundBrush, tooltipX, tooltipY, tooltipWidth, tooltipHeight);
                    bufferGraphics->DrawString(tooltipStr.c_str(), -1, &tooltipFont, Gdiplus::PointF(tooltipX + 5, tooltipY + 5), &tooltipTextBrush);
                }
            }


            g.DrawImage(&backBuffer, 0, 0);
            delete bufferGraphics;
            EndPaint(hwnd, &ps);
            break;
        }
        case WM_SIZE:
            InvalidateRect(hwnd, nullptr, TRUE);
            break;
        case WM_LBUTTONDOWN: {
            int mouseX = LOWORD(lParam);
            int mouseY = HIWORD(lParam);
            PointF mousePos(static_cast<float>(mouseX), static_cast<float>(mouseY));

            RECT clientRectForChart;
            GetClientRect(hwnd, &clientRectForChart);
            int topBarHeight = 35;
            int secondBarHeight = 35;
            int thirdBarHeight = 35;
            RECT chartRect = {clientRectForChart.left, clientRectForChart.top + topBarHeight + secondBarHeight + thirdBarHeight, clientRectForChart.right, clientRectForChart.bottom};
            float margin = 40.0f;
            float w = static_cast<float>(clientRectForChart.right - clientRectForChart.left) - margin * 2;
            float chartAreaWidth = (candles.empty() || candles.size() < 1) ? 1.0f : (w - 80.0f);
            float currentCandleWidth = (candles.empty() || candles.size() < 1) ? 1.0f : (chartAreaWidth / candles.size()) * g_zoomLevel;

            for (size_t i = 0; i < g_timeframeButtonRects.size(); ++i) {
                if (IsPointInRect(mouseX, mouseY, g_timeframeButtonRects[i])) {
                    if (g_currentInterval != g_timeframeStrings[i]) {
                        g_currentInterval = g_timeframeStrings[i];
                        std::string apiKey = LoadApiKey();
                        FetchAndParseData("BTCUSDT", apiKey, g_currentInterval);
                        InvalidateRect(hwnd, nullptr, TRUE);
                    }
                    return 0;
                }
            }

            for (size_t i = 0; i < g_toolButtonRects.size(); ++i) {
                if (IsPointInRect(mouseX, mouseY, g_toolButtonRects[i])) {
                    g_currentTool = static_cast<DrawingTool>(i);
                    g_isDrawingRectangle = false;
                    g_isMovingText = false;
                    g_selectedTextLabelIndex = -1;
                    InvalidateRect(hwnd, nullptr, TRUE);
                    return 0;
                }
            }
            
            for (size_t i = 0; i < g_indicatorButtonRects.size(); ++i) {
                if (IsPointInRect(mouseX, mouseY, g_indicatorButtonRects[i])) {
                    if (i == INDICATOR_ORDERBLOCK) {
                        g_indicatorsEnabled[INDICATOR_ORDERBLOCK] = !g_indicatorsEnabled[INDICATOR_ORDERBLOCK];
                        if (!g_indicatorsEnabled[INDICATOR_ORDERBLOCK]) {
                            g_showOnlyTrendOBs = false;
                        }
                    } else if (i == INDICATOR_SHOW_TREND_OB) {
                        if (g_indicatorsEnabled[INDICATOR_ORDERBLOCK]) {
                            g_showOnlyTrendOBs = !g_showOnlyTrendOBs;
                        } else {
                            g_showOnlyTrendOBs = false;
                        }
                    } else if (i == INDICATOR_VOLUME_PROFILE) {
                        g_indicatorsEnabled[INDICATOR_VOLUME_PROFILE] = !g_indicatorsEnabled[INDICATOR_VOLUME_PROFILE];
                    } else if (i == INDICATOR_PARAM_OB) {
                        // Action pour le bouton "Param OB"
                        std::wstringstream prompt;
                        prompt << L"Paramètres actuels:\n";
                        prompt << L"Swing Length: " << g_swingLength << L"\n";
                        prompt << L"OB ATR Multiplier: " << g_obAtrMultiplier << L"\n";
                        prompt << L"ATR Period: " << g_atrPeriodForOB << L"\n";
                        prompt << L"Invalidation Method: " << (g_invalidationMethod == WICK ? L"Wick" : L"Close") << L"\n";
                        
                        GetInputTextFromUser(hwnd, prompt.str(), L"");
                    }
                    else {
                        g_indicatorsEnabled[i] = !g_indicatorsEnabled[i];
                    }
                    CalculateAllIndicators();
                    InvalidateRect(hwnd, nullptr, TRUE);
                    return 0;
                }
            }
            
            for (size_t i = 0; i < g_backgroundButtonsRects.size(); ++i) {
                if (IsPointInRect(mouseX, mouseY, g_backgroundButtonsRects[i])) {
                    g_currentBackground = static_cast<BackgroundColorOption>(i);
                    InvalidateRect(hwnd, nullptr, TRUE);
                    return 0;
                }
            }

            if (PtInRect(&chartRect, {mouseX, mouseY})) {
                if (g_currentTool == TOOL_BRUSH) {
                    g_currentBrushStroke.chartPoints.clear();
                    g_currentBrushStroke.color = Gdiplus::Color(255, 255, 255, 255);
                    g_currentBrushStroke.thickness = 2.0f;
                    g_currentBrushStroke.timeframe = g_currentInterval;
                    g_currentBrushStroke.chartPoints.push_back(ScreenToChartPoint(mousePos, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange, g_scrollOffset));
                    SetCapture(hwnd);
                } else if (g_currentTool == TOOL_HORIZONTAL_LINE) {
                    HorizontalLine newLine;
                    newLine.price = ScreenToChartPoint(mousePos, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange, g_scrollOffset).priceFloat;
                    newLine.color = Gdiplus::Color(255, 255, 0, 255);
                    newLine.id = g_nextDrawingId++;
                    newLine.timeframe = g_currentInterval;
                    g_horizontalLines.push_back(newLine);
                    // NOTE: SQLite save omitted from V17 version.
                    g_currentTool = TOOL_NONE;
                    InvalidateRect(hwnd, nullptr, TRUE);
                } else if (g_currentTool == TOOL_RECTANGLE) {
                    g_currentRectangleDrawing.p1_chart = ScreenToChartPoint(mousePos, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange, g_scrollOffset);
                    g_currentRectangleDrawing.p2_chart = g_currentRectangleDrawing.p1_chart;
                    g_currentRectangleDrawing.color = Gdiplus::Color(255, 255, 165, 0);
                    g_currentRectangleDrawing.id = g_nextDrawingId++;
                    g_currentRectangleDrawing.timeframe = g_currentInterval;
                    g_isDrawingRectangle = true;
                    SetCapture(hwnd);
                } else if (g_currentTool == TOOL_BUY || g_currentTool == TOOL_SELL) {
                    TextLabel newLabel;
                    newLabel.chartPosition = ScreenToChartPoint(mousePos, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange, g_scrollOffset);
                    newLabel.id = g_nextDrawingId++;
                    newLabel.timeframe = g_currentInterval;
                    if (g_currentTool == TOOL_BUY) {
                        newLabel.text = L"Buy";
                        newLabel.color = Gdiplus::Color(255, 0, 255, 0);
                    } else {
                        newLabel.text = L"Sell";
                        newLabel.color = Gdiplus::Color(255, 255, 0, 0);
                    }
                    
                    g_textLabels.push_back(newLabel);
                    // NOTE: SQLite save omitted from V17 version.
                    g_currentTool = TOOL_NONE;
                    InvalidateRect(hwnd, nullptr, TRUE);
                } else if (g_currentTool == TOOL_DELETE) {
                    bool deleted = false;
                    HDC hdcTemp = GetDC(NULL);
                    Graphics tempG(hdcTemp);
                    
                    for (int i = g_textLabels.size() - 1; i >= 0; --i) {
                        if (g_textLabels[i].timeframe == g_currentInterval && IsPointOnTextLabel(mousePos, g_textLabels[i], tempG, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange)) {
                            // NOTE: SQLite delete omitted.
                            g_textLabels.erase(g_textLabels.begin() + i);
                            deleted = true; break;
                        }
                    }
                    if (deleted) { ReleaseDC(NULL, hdcTemp); InvalidateRect(hwnd, nullptr, TRUE); return 0; }
                    
                    for (int i = g_rectangles.size() - 1; i >= 0; --i) {
                        if (g_rectangles[i].timeframe == g_currentInterval && IsPointInRectangleDrawing(mousePos, g_rectangles[i], chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange)) {
                            
                            // NOTE: SQLite delete omitted.
                            g_rectangles.erase(g_rectangles.begin() + i);
                            deleted = true; break;
                        }
                    }
                    if (deleted) { ReleaseDC(NULL, hdcTemp); InvalidateRect(hwnd, nullptr, TRUE); return 0; }

                    for (int i = g_horizontalLines.size() - 1; i >= 0; --i) {
                        if (g_horizontalLines[i].timeframe == g_currentInterval && IsPointOnHorizontalLine(mousePos, g_horizontalLines[i], 5.0f, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange)) {
                            
                            // NOTE: SQLite delete omitted.
                            g_horizontalLines.erase(g_horizontalLines.begin() + i);
                            deleted = true; break;
                        }
                    }
                    if (deleted) { ReleaseDC(NULL, hdcTemp); InvalidateRect(hwnd, nullptr, TRUE); return 0; }

                    for (int i = g_brushStrokes.size() - 1; i >= 0; --i) {
                        if (g_brushStrokes[i].timeframe == g_currentInterval && IsPointNearBrushStroke(mousePos, g_brushStrokes[i], 5.0f, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange)) {
                            
                            // NOTE: SQLite delete omitted.
                            g_brushStrokes.erase(g_brushStrokes.begin() + i);
                            deleted = true; break;
                        }
                    }
                    if (deleted) { ReleaseDC(NULL, hdcTemp); InvalidateRect(hwnd, nullptr, TRUE); return 0; }
                    
                    ReleaseDC(NULL, hdcTemp);
                } else if (g_currentTool == TOOL_NONE) {
                    g_selectedTextLabelIndex = -1;
                    HDC hdcTemp = GetDC(NULL);
                    Graphics tempG(hdcTemp);
                    for (size_t i = 0; i < g_textLabels.size(); ++i) {
                        if (g_textLabels[i].timeframe == g_currentInterval && IsPointOnTextLabel(mousePos, g_textLabels[i], tempG, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange)) {
                            g_selectedTextLabelIndex = i;
                            g_isMovingText = true;
                            PointF currentTextScreenPos = ChartPointToScreen(g_textLabels[i].chartPosition, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange, g_scrollOffset);
                            g_textDragOffset = PointF(mousePos.X - currentTextScreenPos.X, mousePos.Y - currentTextScreenPos.Y);
                            SetCapture(hwnd);
                            ReleaseDC(NULL, hdcTemp);
                            return 0;
                        }
                    }
                    ReleaseDC(NULL, hdcTemp);
                    g_isPanning = true;
                    g_lastMousePos.x = mouseX;
                    g_lastMousePos.y = mouseY;
                    SetCapture(hwnd);
                }
            } else {
                g_isPanning = true;
                g_lastMousePos.x = mouseX;
                g_lastMousePos.y = mouseY;
                SetCapture(hwnd);
            }
            break;
        }
        case WM_RBUTTONDOWN: {
            int mouseX = LOWORD(lParam);
            int mouseY = HIWORD(lParam);
            PointF mousePos(static_cast<float>(mouseX), static_cast<float>(mouseY));

            RECT clientRectForChart;
            GetClientRect(hwnd, &clientRectForChart);
            int topBarHeight = 35; int secondBarHeight = 35;
            int thirdBarHeight = 35;
            RECT chartRect = {clientRectForChart.left, clientRectForChart.top + topBarHeight + secondBarHeight + thirdBarHeight, clientRectForChart.right, clientRectForChart.bottom};
            float margin = 40.0f;
            float w = static_cast<float>(clientRectForChart.right - clientRectForChart.left) - margin * 2;
            float chartAreaWidth = (candles.empty() || candles.size() < 1) ? 1.0f : (w - 80.0f);
            float currentCandleWidth = (candles.empty() || candles.size() < 1) ? 1.0f : (chartAreaWidth / candles.size()) * g_zoomLevel;
            if (g_currentTool == TOOL_NONE && PtInRect(&chartRect, {mouseX, mouseY})) {
                HDC hdcTemp = GetDC(NULL);
                Graphics tempG(hdcTemp);
                for (size_t i = 0; i < g_textLabels.size(); ++i) {
                    if (g_textLabels[i].timeframe == g_currentInterval && IsPointOnTextLabel(mousePos, g_textLabels[i], tempG, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange)) {
                        std::wstring newText = GetInputTextFromUser(hwnd, L"Renommer l'étiquette :", g_textLabels[i].text);
                        if (!newText.empty()) {
                            g_textLabels[i].text = newText;
                            // NOTE: SQLite update omitted.
                            InvalidateRect(hwnd, nullptr, TRUE);
                        }
                        ReleaseDC(NULL, hdcTemp);
                        return 0;
                    }
                }
                ReleaseDC(NULL, hdcTemp);
            }
            break;
        }
        case WM_LBUTTONUP: {
            if (g_isDrawingRectangle) {
                g_isDrawingRectangle = false;
                g_rectangles.push_back(g_currentRectangleDrawing);
                // NOTE: SQLite save omitted.
                ReleaseCapture();
                InvalidateRect(hwnd, nullptr, TRUE);
            }
            if (g_currentTool == TOOL_BRUSH && GetCapture() == hwnd) {
                if (!g_currentBrushStroke.chartPoints.empty()) {
                    g_currentBrushStroke.id = g_nextDrawingId++;
                    g_brushStrokes.push_back(g_currentBrushStroke);
                    // NOTE: SQLite save omitted.
                }
                g_currentBrushStroke.chartPoints.clear();
                ReleaseCapture();
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            if (g_isMovingText) {
                if (g_selectedTextLabelIndex != -1) {
                    // NOTE: SQLite update omitted.
                }
                g_isMovingText = false;
                g_selectedTextLabelIndex = -1;
                ReleaseCapture();
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            if (g_isPanning) {
                g_isPanning = false;
                ReleaseCapture();
            }
            break;
        }
        case WM_MOUSEMOVE: {
            int mouseX = LOWORD(lParam);
            int mouseY = HIWORD(lParam);
            g_mouseHoverX = mouseX;
            g_mouseHoverY = mouseY;

            RECT clientRectForChart;
            GetClientRect(hwnd, &clientRectForChart);
            int topBarHeight = 35;
            int secondBarHeight = 35; int thirdBarHeight = 35;
            RECT chartRect = {clientRectForChart.left, clientRectForChart.top + topBarHeight + secondBarHeight + thirdBarHeight, clientRectForChart.right, clientRectForChart.bottom};
            float margin = 40.0f;
            float w = static_cast<float>(clientRectForChart.right - clientRectForChart.left) - margin * 2;
            float chartAreaWidth = (candles.empty() || candles.size() < 1) ? 1.0f : (w - 80.0f);
            float currentCandleWidth = (candles.empty() || candles.size() < 1) ? 1.0f : (chartAreaWidth / candles.size()) * g_zoomLevel;
            if (PtInRect(&chartRect, {mouseX, mouseY})) {
                ChartPoint chartPoint = ScreenToChartPoint(PointF(static_cast<float>(mouseX), static_cast<float>(mouseY)), chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange, g_scrollOffset);
                int candleIndex = static_cast<int>(chartPoint.candleIndexFloat);
                if (candleIndex >= 0 && candleIndex < candles.size()) {
                    g_hoveredCandleIndex = candleIndex;
                } else {
                    g_hoveredCandleIndex = -1;
                }
            } else {
                g_hoveredCandleIndex = -1;
            }

            g_hoveredTimeframeButton = -1;
            for (size_t i = 0; i < g_timeframeButtonRects.size(); ++i) {
                if (IsPointInRect(mouseX, mouseY, g_timeframeButtonRects[i])) {
                    g_hoveredTimeframeButton = i;
                    break;
                }
            }

            g_hoveredToolButton = -1;
            for (size_t i = 0; i < g_toolButtonRects.size(); ++i) {
                if (IsPointInRect(mouseX, mouseY, g_toolButtonRects[i])) {
                    g_hoveredToolButton = i;
                    break;
                }
            }

            g_hoveredIndicatorButton = -1;
            for (size_t i = 0; i < g_indicatorButtonRects.size(); ++i) {
                if (IsPointInRect(mouseX, mouseY, g_indicatorButtonRects[i])) {
                    g_hoveredIndicatorButton = i;
                    break;
                }
            }

            g_hoveredBackgroundButton = -1;
            for (size_t i = 0; i < g_backgroundButtonsRects.size(); ++i) {
                if (IsPointInRect(mouseX, mouseY, g_backgroundButtonsRects[i])) {
                    g_hoveredBackgroundButton = i;
                    break;
                }
            }

            if (g_isPanning) {
                int dx = mouseX - g_lastMousePos.x;
                int dy = mouseY - g_lastMousePos.y;
                g_lastMousePos.x = mouseX;
                g_lastMousePos.y = mouseY;
                g_scrollOffset += dx;
                InvalidateRect(hwnd, nullptr, TRUE);
            } else if (g_isMovingText && g_selectedTextLabelIndex != -1 && g_selectedTextLabelIndex < g_textLabels.size()) {
                PointF mousePos(static_cast<float>(mouseX), static_cast<float>(mouseY));
                PointF newTextPos(mousePos.X - g_textDragOffset.X, mousePos.Y - g_textDragOffset.Y);
                g_textLabels[g_selectedTextLabelIndex].chartPosition = ScreenToChartPoint(newTextPos, chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange, g_scrollOffset);
                InvalidateRect(hwnd, nullptr, TRUE);
            } else if (g_currentTool == TOOL_BRUSH && GetCapture() == hwnd) {
                g_currentBrushStroke.chartPoints.push_back(ScreenToChartPoint(PointF(static_cast<float>(mouseX), static_cast<float>(mouseY)), chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange, g_scrollOffset));
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (g_isDrawingRectangle && GetCapture() == hwnd) {
                g_currentRectangleDrawing.p2_chart = ScreenToChartPoint(PointF(static_cast<float>(mouseX), static_cast<float>(mouseY)), chartRect, margin, currentCandleWidth, g_globalMinPrice, g_globalPriceRange, g_scrollOffset);
                InvalidateRect(hwnd, nullptr, FALSE);
            } else {
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            break;
        }
        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            float zoomFactor = 1.1f;
            if (delta < 0) {
                zoomFactor = 1.0f / zoomFactor;
            }
            g_zoomLevel *= zoomFactor;
            g_zoomLevel = std::clamp(g_zoomLevel, 0.1f, 10.0f);
            CalculateAllIndicators();
            InvalidateRect(hwnd, nullptr, TRUE);
            break;
        }
        case WM_DESTROY: {
            PostQuitMessage(0);
            break;
        }
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}