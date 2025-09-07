// TimeAndSales.cpp
#include "TimeAndSales.h"
#include <gdiplus.h>
#include <sstream>
using namespace Gdiplus;

TimeAndSales::TimeAndSales(size_t capacity) : capacity_(capacity) {}

void TimeAndSales::push(const TSItem& t) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (buffer_.size() >= capacity_) buffer_.pop_front();
    buffer_.push_back(t);
}

std::deque<TSItem> TimeAndSales::snapshot() {
    std::lock_guard<std::mutex> lock(mtx_);
    return buffer_;
}

void TimeAndSales::render(void* gdiplusGraphics, int x, int y, int width, int height) {
    Graphics* g = static_cast<Graphics*>(gdiplusGraphics);
    if (!g) return;

    auto snap = snapshot();
    // simple textual rendering (price / size / side) top->bottom
    FontFamily fontFamily(L"Segoe UI");
    Font font(&fontFamily, 9, FontStyleRegular, UnitPixel);
    SolidBrush buyBrush(Color(255, 0, 180, 0));
    SolidBrush sellBrush(Color(255, 180, 0, 0));
    SolidBrush textBrush(Color(255, 220, 220, 220));

    int lineH = 14;
    int maxLines = height / lineH;
    int start = static_cast<int>(snap.size()) - maxLines;
    if (start < 0) start = 0;
    int yPos = y;
    for (size_t i = start; i < snap.size(); ++i) {
        const auto &it = snap[i];
        std::wstring ws;
        {
            std::wostringstream wss;
            wss.precision(8);
            wss << L"$" << it.price << L"  " << it.size << (it.isBuyer ? L" B" : L" S");
            ws = wss.str();
        }
        SolidBrush& brush = it.isBuyer ? buyBrush : sellBrush;
        g->DrawString(ws.c_str(), -1, &font, PointF((REAL)x + 2, (REAL)yPos), &textBrush);
        // small colored square to indicate side
        g->FillRectangle(&brush, Rect(x + width - 12, yPos + 2, 8, 8));
        yPos += lineH;
    }
}
