#pragma once

enum TrendDirection {
    TREND_UP,
    TREND_DOWN,
    TREND_NEUTRAL
};

enum BlockValidity {
    VALID,
    INVALIDATED,
    POTENTIAL
};

enum DrawingTool {
    TOOL_NONE,
    TOOL_BRUSH,
    TOOL_HORIZONTAL_LINE,
    TOOL_RECTANGLE,
    TOOL_BUY,
    TOOL_SELL,
    TOOL_DELETE,
    TOOL_COUNT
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

enum InvalidationMethod {
    WICK,
    CLOSE
};

enum BackgroundColorOption {
    BG_GREY,
    BG_BLUE,
    BG_BLACK,
    BG_COUNT
};