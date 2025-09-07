// Heatmap.cpp
#include "Heatmap.h"
#include <algorithm>
#include <gdiplus.h>
using namespace Gdiplus;

Heatmap::Heatmap(double minPrice, double maxPrice, double bucketSize, size_t timeBuckets)
    : min_price_(minPrice), max_price_(maxPrice), bucket_size_(bucketSize), timeBuckets_(timeBuckets) {
    priceBuckets_ = static_cast<size_t>(std::max(1.0, std::floor((max_price_ - min_price_) / bucket_size_)));
    std::lock_guard<std::mutex> lock(mtx_);
    grid_.clear();
    for (size_t i = 0; i < timeBuckets_; ++i) grid_.emplace_back(priceBuckets_, 0.0);
}

size_t Heatmap::priceIndex(double price) const {
    if (price < min_price_) return 0;
    if (price >= max_price_) return priceBuckets_ - 1;
    return static_cast<size_t>((price - min_price_) / bucket_size_);
}

void Heatmap::rotateIfNeeded() {
    if (grid_.size() == 0) return;
    if (grid_.size() > timeBuckets_) {
        while (grid_.size() > timeBuckets_) grid_.pop_front();
    }
}

void Heatmap::addTrade(const HeatTrade& t) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (grid_.empty()) grid_.emplace_back(priceBuckets_, 0.0);
    size_t pidx = priceIndex(t.price);
    // add to newest time slice
    grid_.back()[pidx] += t.size;
}

std::vector<std::vector<double>> Heatmap::snapshotGrid() {
    std::lock_guard<std::mutex> lock(mtx_);
    std::vector<std::vector<double>> out;
    out.reserve(grid_.size());
    for (auto &v : grid_) out.push_back(v);
    return out;
}

void Heatmap::render(void* gdiplusGraphics, int x, int y, int width, int height) {
    Graphics* g = static_cast<Graphics*>(gdiplusGraphics);
    if (!g) return;

    auto grid = snapshotGrid();
    if (grid.empty()) return;

    size_t tcount = grid.size();
    size_t pcount = priceBuckets_;
    // find max for normalization
    double maxv = 0.0;
    for (auto &row : grid) for (double v : row) if (v > maxv) maxv = v;
    if (maxv <= 0.0) maxv = 1.0;

    int cellW = std::max(1, width / static_cast<int>(tcount));
    int cellH = std::max(1, height / static_cast<int>(pcount));

    for (size_t ti = 0; ti < tcount; ++ti) {
        for (size_t pi = 0; pi < pcount; ++pi) {
            double v = grid[tcount - 1 - ti][pi]; // newest on the right
            int alpha = static_cast<int>(std::min(255.0, (v / maxv) * 255.0));
            // create color ramp (blue -> yellow -> red) simplified
            Color c(alpha, static_cast<BYTE>(alpha), static_cast<BYTE>(255 - alpha/2), static_cast<BYTE>(alpha/2));
            SolidBrush brush(c);
            Rect r(x + static_cast<int>(ti)*cellW, y + static_cast<int>(pi)*cellH, cellW, cellH);
            g->FillRectangle(&brush, r);
        }
    }
}
