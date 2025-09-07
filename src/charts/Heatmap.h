// Heatmap.h
#pragma once
#include <vector>
#include <deque>
#include <mutex>
#include <chrono>

struct HeatTrade {
    double price;
    double size;
    std::chrono::system_clock::time_point ts;
};

class Heatmap {
public:
    Heatmap(double minPrice, double maxPrice, double bucketSize, size_t timeBuckets);
    void addTrade(const HeatTrade& t);

    // convert internal grid to renderable 2D matrix (time x price buckets)
    std::vector<std::vector<double>> snapshotGrid();

    void render(void* gdiplusGraphics, int x, int y, int width, int height);

private:
    double min_price_;
    double max_price_;
    double bucket_size_;
    size_t priceBuckets_;
    size_t timeBuckets_; // number of time slices to keep (rolling)

    std::mutex mtx_;
    // circular time buffer: newest at back
    std::deque<std::vector<double>> grid_; // each element = priceBuckets_ vector of intensities

    size_t priceIndex(double price) const;
    void rotateIfNeeded();
};
