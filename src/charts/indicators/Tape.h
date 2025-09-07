// TimeAndSales.h
#pragma once
#include <deque>
#include <mutex>
#include <string>
#include <chrono>

struct TSItem {
    double price;
    double size;
    bool isBuyer;
    std::chrono::system_clock::time_point ts;
};

class TimeAndSales {
public:
    TimeAndSales(size_t capacity = 1024);
    void push(const TSItem& t);
    std::deque<TSItem> snapshot(); // copy of current buffer

    void render(void* gdiplusGraphics, int x, int y, int width, int height);

private:
    size_t capacity_;
    std::deque<TSItem> buffer_;
    std::mutex mtx_;
};
