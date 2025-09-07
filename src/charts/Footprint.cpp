// Footprint.cpp
#include "Footprint.h"
#include <algorithm>
#include <gdiplus.h> // GDI+ (Windows) - adapte si tu utilises autre chose
using namespace Gdiplus;

FootprintChart::FootprintChart(double bucketSize, std::chrono::seconds intervalSeconds)
    : bucket_size_(bucketSize), interval_(intervalSeconds) {
    interval_start_ = std::chrono::system_clock::now();
}

void FootprintChart::setBucketSize(double s) { bucket_size_ = s; }
void FootprintChart::setInterval(std::chrono::seconds s) { interval_ = s; }

long long FootprintChart::priceToIndex(double price) const {
    return static_cast<long long>(std::llround(price / bucket_size_));
}
double FootprintChart::indexToPrice(long long idx) const {
    return idx * bucket_size_;
}

void FootprintChart::addTrade(const Trade& t) {
    std::lock_guard<std::mutex> lock(mtx_);
    auto now = std::chrono::system_clock::now();
    if (now - interval_start_ >= interval_) {
        // finalize
        last_buckets_.clear();
        last_buckets_.reserve(current_aggr_.size());
        for (auto &kv : current_aggr_) last_buckets_.push_back(kv.second);
        current_aggr_.clear();
        interval_start_ = now;
    }

    long long idx = priceToIndex(t.price);
    auto it = current_aggr_.find(idx);
    if (it == current_aggr_.end()) {
        Bucket b;
        b.price = indexToPrice(idx);
        b.buyVolume = 0.0;
        b.sellVolume = 0.0;
        auto inserted = current_aggr_.emplace(idx, std::move(b));
        it = inserted.first;
    }
    if (t.isBuyer) it->second.buyVolume += t.size;
    else it->second.sellVolume += t.size;
}

void FootprintChart::tick() {
    std::lock_guard<std::mutex> lock(mtx_);
    auto now = std::chrono::system_clock::now();
    if (now - interval_start_ >= interval_) {
        last_buckets_.clear();
        for (auto &kv : current_aggr_) last_buckets_.push_back(kv.second);
        current_aggr_.clear();
        interval_start_ = now;
    }
}

std::vector<Bucket> FootprintChart::getLatestBuckets() {
    std::lock_guard<std::mutex> lock(mtx_);
    return last_buckets_;
}

void FootprintChart::render(void* gdiplusGraphics, int x, int y, int width, int height) {
    // Simple rendering: draw rectangles for each bucket (buy on left, sell on right)
    Graphics* g = static_cast<Graphics*>(gdiplusGraphics);
    if (!g) return;

    std::vector<Bucket> buckets;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        buckets = last_buckets_;
    }
    if (buckets.empty()) return;

    // compute max vol to scale
    double maxVol = 0.0;
    for (auto &b : buckets) maxVol = std::max(maxVol, std::max(b.buyVolume, b.sellVolume));
    if (maxVol <= 0.0) return;

    int n = static_cast<int>(buckets.size());
    int rowH = std::max(4, height / std::max(1, n)); // compute row height

    for (int i = 0; i < n; ++i) {
        const auto &b = buckets[i];
        int rowY = y + i * rowH;
        // left = buy, right = sell
        int buyW = static_cast<int>((b.buyVolume / maxVol) * (width / 2));
        int sellW = static_cast<int>((b.sellVolume / maxVol) * (width / 2));

        // buy rectangle (left)
        Rect buyRect(x, rowY, buyW, rowH - 1);
        // sell rectangle (right)
        Rect sellRect(x + width/2, rowY, sellW, rowH - 1);

        SolidBrush buyBrush(Color(200, 20, 120, 20)); // semi transparent green-ish
        SolidBrush sellBrush(Color(200, 120, 20, 20)); // semi transparent red-ish

        g->FillRectangle(&buyBrush, buyRect);
        g->FillRectangle(&sellBrush, sellRect);
    }
}
