#ifndef TICKSTRIKE_H
#define TICKSTRIKE_H

#include <vector>
#include <mutex>
#include <cstdint>
#include <gdiplus.h>
#include <functional>

struct Tick {
    int64_t ts;       // timestamp (seconds)
    double price;
    double volume;
    bool aggressiveBuy; // true = buy, false = sell
};

struct Strike {
    int64_t startTs;
    int64_t endTs;
    double avgPrice;
    double totalVolume;
    bool buySide;   // true = buy strike, false = sell strike
    int tickCount;
};

struct TickStrikeConfig {
    int timeWindowSec = 5;   // grouping window in seconds
    int minTicks = 5;        // minimum ticks for strike
    double minTotalVolume = 0.0;
};

class TickStrike {
public:
    TickStrike(const TickStrikeConfig& cfg);
    ~TickStrike();

    void addTick(const Tick& t);
    std::vector<Strike> getStrikes();
    void draw(Gdiplus::Graphics& g, const Gdiplus::Rect& rect, std::function<int64_t(int)> indexToTs);
    void clear();

private:
    TickStrikeConfig cfg_;
    std::mutex mutex_;
    std::vector<Tick> recentTicks_;
    std::vector<Strike> strikes_;

    void tryDetectLocked();
};

#endif // TICKSTRIKE_H
