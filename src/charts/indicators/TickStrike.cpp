#include "TickStrike.h"
#include <numeric>
#include <algorithm>

using namespace Gdiplus;

TickStrike::TickStrike(const TickStrikeConfig& cfg) : cfg_(cfg) {}
TickStrike::~TickStrike() {}

void TickStrike::addTick(const Tick& t) {
    std::lock_guard<std::mutex> lk(mutex_);
    recentTicks_.push_back(t);

    // keep only last 60s of ticks
    int64_t cutoff = t.ts - 60;
    while (!recentTicks_.empty() && recentTicks_.front().ts < cutoff)
        recentTicks_.erase(recentTicks_.begin());

    tryDetectLocked();
}

void TickStrike::tryDetectLocked() {
    if (recentTicks_.size() < (size_t)cfg_.minTicks) return;

    size_t i = 0;
    while (i < recentTicks_.size()) {
        size_t j = i+1;
        bool side = recentTicks_[i].aggressiveBuy;
        double vol = recentTicks_[i].volume;
        int cnt = 1;
        int64_t startTs = recentTicks_[i].ts;
        int64_t endTs = startTs;

        while (j < recentTicks_.size() &&
               (recentTicks_[j].ts - startTs) <= cfg_.timeWindowSec &&
               recentTicks_[j].aggressiveBuy == side) {
            vol += recentTicks_[j].volume;
            endTs = recentTicks_[j].ts;
            ++cnt; ++j;
        }

        if (cnt >= cfg_.minTicks && vol >= cfg_.minTotalVolume) {
            double weighted = 0.0; 
            double tv = 0.0;
            for (size_t k=i; k<j; ++k) {
                weighted += recentTicks_[k].price * recentTicks_[k].volume;
                tv += recentTicks_[k].volume;
            }
            Strike s;
            s.startTs = startTs;
            s.endTs = endTs;
            s.avgPrice = (tv > 0 ? weighted/tv : recentTicks_[i].price);
            s.totalVolume = vol;
            s.buySide = side;
            s.tickCount = cnt;

            strikes_.push_back(s);

            // consume ticks used for this strike
            recentTicks_.erase(recentTicks_.begin()+i, recentTicks_.begin()+j);
            i = 0;
        } else {
            ++i;
        }
    }

    if (strikes_.size() > 500)
        strikes_.erase(strikes_.begin(), strikes_.begin() + (strikes_.size()-500));
}

std::vector<Strike> TickStrike::getStrikes() {
    std::lock_guard<std::mutex> lk(mutex_);
    return strikes_;
}

void TickStrike::draw(Graphics& g, const Rect& rect, std::function<int64_t(int)> indexToTs) {
    std::vector<Strike> snap;
    {
        std::lock_guard<std::mutex> lk(mutex_);
        snap = strikes_;
    }

    for (const auto &s : snap) {
        int x0 = -1, x1 = -1;
        for (int xi=0; xi<rect.Width; ++xi) {
            int64_t ts = indexToTs(xi);
            if (x0==-1 && ts >= s.startTs) x0 = xi;
            if (ts <= s.endTs) x1 = xi;
        }
        if (x0==-1) x0 = 0;
        if (x1==-1) x1 = rect.Width-1;

        Rect band(rect.X + x0, rect.Y, (x1 - x0 + 1), rect.Height);
        Color c = s.buySide ? Color(80, 0, 200, 0) : Color(80, 200, 0, 0);
        SolidBrush br(c);
        g.FillRectangle(&br, band);

        Pen pen(Color(180, c.GetR(), c.GetG(), c.GetB()));
        g.DrawRectangle(&pen, band);
    }
}

void TickStrike::clear() {
    std::lock_guard<std::mutex> lk(mutex_);
    recentTicks_.clear();
    strikes_.clear();
}
