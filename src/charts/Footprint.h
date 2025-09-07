// Footprint.h
#pragma once
#include <vector>
#include <map>
#include <mutex>
#include <chrono>

struct Trade {
    double price;
    double size;
    bool isBuyer; // true if buyer-initiated (buy), false if sell
    std::chrono::system_clock::time_point ts;
};

struct Bucket {
    double price;       // bucket center price
    double buyVolume;   // volume from buyer-initiated trades
    double sellVolume;  // volume from seller-initiated trades
};

class FootprintChart {
public:
    FootprintChart(double bucketSize, std::chrono::seconds intervalSeconds);
    // ingest
    void addTrade(const Trade& t);

    // call periodically to roll / finalize interval
    void tick();

    // get aggregated buckets for the *current* (or last) interval (thread-safe)
    std::vector<Bucket> getLatestBuckets();

    // rendering (GDI+ Graphics pointer)
    void render(void* gdiplusGraphics, int x, int y, int width, int height);

    // configuration
    void setBucketSize(double s);
    void setInterval(std::chrono::seconds s);

private:
    double bucket_size_;
    std::chrono::seconds interval_;
    std::mutex mtx_;

    // current interval start time
    std::chrono::system_clock::time_point interval_start_;

    // aggregation: price -> (buy,sell)
    std::map<long long, Bucket> current_aggr_; // key = bucket index
    std::vector<Bucket> last_buckets_; // finalized buckets to render

    long long priceToIndex(double price) const;
    double indexToPrice(long long idx) const;
};
