#include "VolumeProfile.h"
#include "../enums.h"
#include "../structs.h"
#include <algorithm>
#include <iostream>
#include <limits>

std::vector<VolumeProfileData> g_volumeProfiles;

void CalculateVolumeProfile() {
    g_volumeProfiles.clear();
    if (candles.empty()) {
        return;
    }

    if (g_currentInterval == "5m" || g_currentInterval == "15m") {
        // Logique pour 5m et 15m : profils par session
        auto isNewSession = [&](int current, int previous) {
            tm prevTime, currTime;
            localtime_s(&prevTime, &candles[previous].timestamp);
            localtime_s(&currTime, &candles[current].timestamp);
            return prevTime.tm_yday != currTime.tm_yday || prevTime.tm_year != currTime.tm_year;
        };

        int currentSessionStart = 0;
        for (size_t i = 1; i < candles.size(); ++i) {
            if (isNewSession(i, i - 1) || i == candles.size() - 1) {
                int sessionEnd = (i == candles.size() - 1) ? i : i - 1;
                VolumeProfileData profile;

                double sessionMaxPrice = candles[currentSessionStart].high;
                double sessionMinPrice = candles[currentSessionStart].low;
                double totalSessionVolume = 0.0;

                for (int j = currentSessionStart; j <= sessionEnd; ++j) {
                    if (candles[j].high > sessionMaxPrice) sessionMaxPrice = candles[j].high;
                    if (candles[j].low < sessionMinPrice) sessionMinPrice = candles[j].low;
                    totalSessionVolume += candles[j].volume;
                }

                profile.maxSessionPrice = sessionMaxPrice;
                profile.minSessionPrice = sessionMinPrice;
                profile.startCandleIndex = currentSessionStart;
                profile.endCandleIndex = sessionEnd;

                double sessionPriceRange = sessionMaxPrice - sessionMinPrice;
                if (sessionPriceRange == 0) sessionPriceRange = 1.0;
                int numBuckets = 100;
                double priceBucketSize = sessionPriceRange / numBuckets;
                if (priceBucketSize == 0) priceBucketSize = 0.01;
                
                double abovePOC = 0.0;
                double belowPOC = 0.0;

                for (int j = currentSessionStart; j <= sessionEnd; ++j) {
                    int startBucket = static_cast<int>((candles[j].low - sessionMinPrice) / priceBucketSize);
                    int endBucket = static_cast<int>((candles[j].high - sessionMinPrice) / priceBucketSize);
                    
                    if (startBucket < 0) startBucket = 0;
                    if (endBucket >= numBuckets) endBucket = numBuckets - 1;

                    if (startBucket > endBucket) std::swap(startBucket, endBucket);

                    double volumePerSubBucket = candles[j].volume / (endBucket - startBucket + 1);

                    for (int k = startBucket; k <= endBucket; ++k) {
                        profile.volumePerPriceBucket[k] += volumePerSubBucket;
                        if (candles[j].close >= candles[j].open) {
                            profile.volumeBuyPerBucket[k] += volumePerSubBucket;
                        } else {
                            profile.volumeSellPerBucket[k] += volumePerSubBucket;
                        }
                    }
                }
                
                if (totalSessionVolume > 0 && !profile.volumePerPriceBucket.empty()) {
                    double maxVol = 0.0;
                    int pocBucketIndex = -1;
                    for (const auto& pair : profile.volumePerPriceBucket) {
                        if (pair.second > maxVol) {
                            maxVol = pair.second;
                            pocBucketIndex = pair.first;
                        }
                    }
                    profile.maxVolume = maxVol;
                    if (pocBucketIndex != -1) {
                        profile.pocPrice = sessionMinPrice + pocBucketIndex * priceBucketSize;
                    }

                    std::vector<std::pair<int, double>> sortedBuckets;
                    for(const auto& pair : profile.volumePerPriceBucket) sortedBuckets.push_back(pair);
                    std::sort(sortedBuckets.begin(), sortedBuckets.end(), [](const std::pair<int, double>& a, const std::pair<int, double>& b) { return a.second > b.second; });

                    double accumulatedVolume = 0;
                    double va_threshold = totalSessionVolume * 0.7;
                    int minBucketIndex = std::numeric_limits<int>::max();
                    int maxBucketIndex = std::numeric_limits<int>::min();

                    for (const auto& pair : sortedBuckets) {
                        accumulatedVolume += pair.second;
                        if (pair.first < minBucketIndex) minBucketIndex = pair.first;
                        if (pair.first > maxBucketIndex) maxBucketIndex = pair.first;
                        if (accumulatedVolume >= va_threshold) break;
                    }
                    profile.vahPrice = sessionMinPrice + (maxBucketIndex + 1) * priceBucketSize;
                    profile.valPrice = sessionMinPrice + minBucketIndex * priceBucketSize;

                    // Détection LVN/HVN
                    for (int k = 2; k < numBuckets - 2; ++k) {
                        double currentVol = profile.volumePerPriceBucket[k];
                        double avgNeighborhood = (profile.volumePerPriceBucket[k - 2] + profile.volumePerPriceBucket[k - 1] + profile.volumePerPriceBucket[k + 1] + profile.volumePerPriceBucket[k + 2]) / 4.0;
                        if (currentVol < avgNeighborhood * 0.3) {
                            profile.lvnBuckets.push_back(k);
                        } else if (currentVol > avgNeighborhood * 1.5) {
                            profile.hvnBuckets.push_back(k);
                        }
                    }
                    // Classification de la forme du profil
                    for (const auto& pair : profile.volumePerPriceBucket) {
                        double price = profile.minSessionPrice + pair.first * priceBucketSize;
                        if (price > profile.pocPrice) abovePOC += pair.second;
                        else if (price < profile.pocPrice) belowPOC += pair.second;
                    }
                    double shapeRatio = abovePOC / belowPOC;
                    if (std::abs(shapeRatio - 1.0) < 0.2) profile.shapeType = "D";
                    else if (shapeRatio > 1.3) profile.shapeType = "P";
                    else if (shapeRatio < 0.7) profile.shapeType = "b";
                }

                g_volumeProfiles.push_back(profile);
                currentSessionStart = i;
            }
        }
    } else {
        // Logique pour les intervalles M1, 1h, 4h, 1d, 1w : un seul profil de volume sur toutes les bougies
        VolumeProfileData profile;

        double sessionMaxPrice = g_globalMaxPrice;
        double sessionMinPrice = g_globalMinPrice;
        double totalSessionVolume = 0.0;

        for (int j = 0; j < candles.size(); ++j) {
            if (candles[j].high > sessionMaxPrice) sessionMaxPrice = candles[j].high;
            if (candles[j].low < sessionMinPrice) sessionMinPrice = candles[j].low;
            totalSessionVolume += candles[j].volume;
        }

        profile.maxSessionPrice = sessionMaxPrice;
        profile.minSessionPrice = sessionMinPrice;
        profile.startCandleIndex = 0;
        profile.endCandleIndex = candles.size() - 1;

        double sessionPriceRange = sessionMaxPrice - sessionMinPrice;
        if (sessionPriceRange == 0) sessionPriceRange = 1.0;

        // Granularité ajustée
        int numBuckets = 100;
        if (g_currentInterval == "1d" || g_currentInterval == "1w") {
            numBuckets = 50;
        } else if (g_currentInterval == "1m") {
            numBuckets = 400;
        }
        
        double priceBucketSize = sessionPriceRange / numBuckets;
        if (priceBucketSize == 0) priceBucketSize = 0.01;
        
        for (int j = 0; j < candles.size(); ++j) {
            // Répartition du volume sur la mèche et le corps
            int startBucket = static_cast<int>((candles[j].low - sessionMinPrice) / priceBucketSize);
            int endBucket = static_cast<int>((candles[j].high - sessionMinPrice) / priceBucketSize);
            
            if (startBucket < 0) startBucket = 0;
            if (endBucket >= numBuckets) endBucket = numBuckets - 1;

            if (startBucket > endBucket) std::swap(startBucket, endBucket);

            double volumePerSubBucket = candles[j].volume / (endBucket - startBucket + 1);
            
            for (int k = startBucket; k <= endBucket; ++k) {
                profile.volumePerPriceBucket[k] += volumePerSubBucket;
                 if (candles[j].close >= candles[j].open) {
                    profile.volumeBuyPerBucket[k] += volumePerSubBucket;
                } else {
                    profile.volumeSellPerBucket[k] += volumePerSubBucket;
                }
            }
        }
        
        if (totalSessionVolume > 0 && !profile.volumePerPriceBucket.empty()) {
            double maxVol = 0.0;
            int pocBucketIndex = -1;
            for (const auto& pair : profile.volumePerPriceBucket) {
                if (pair.second > maxVol) {
                    maxVol = pair.second;
                    pocBucketIndex = pair.first;
                }
            }
            profile.maxVolume = maxVol;
            if (pocBucketIndex != -1) {
                profile.pocPrice = sessionMinPrice + pocBucketIndex * priceBucketSize;
            }

            std::vector<std::pair<int, double>> sortedBuckets;
            for(const auto& pair : profile.volumePerPriceBucket) sortedBuckets.push_back(pair);
            std::sort(sortedBuckets.begin(), sortedBuckets.end(), [](const std::pair<int, double>& a, const std::pair<int, double>& b) { return a.second > b.second; });

            double accumulatedVolume = 0;
            double va_threshold = totalSessionVolume * 0.7;
            int minBucketIndex = std::numeric_limits<int>::max();
            int maxBucketIndex = std::numeric_limits<int>::min();

            for (const auto& pair : sortedBuckets) {
                accumulatedVolume += pair.second;
                if (pair.first < minBucketIndex) minBucketIndex = pair.first;
                if (pair.first > maxBucketIndex) maxBucketIndex = pair.first;
                if (accumulatedVolume >= va_threshold) break;
            }
            profile.vahPrice = sessionMinPrice + (maxBucketIndex + 1) * priceBucketSize;
            profile.valPrice = sessionMinPrice + minBucketIndex * priceBucketSize;

            // Détection LVN/HVN
            for (int k = 2; k < numBuckets - 2; ++k) {
                double currentVol = profile.volumePerPriceBucket[k];
                double avgNeighborhood = (profile.volumePerPriceBucket[k - 2] + profile.volumePerPriceBucket[k - 1] + profile.volumePerPriceBucket[k + 1] + profile.volumePerPriceBucket[k + 2]) / 4.0;
                if (currentVol < avgNeighborhood * 0.3) {
                    profile.lvnBuckets.push_back(k);
                } else if (currentVol > avgNeighborhood * 1.5) {
                    profile.hvnBuckets.push_back(k);
                }
            }
        }
        g_volumeProfiles.push_back(profile);
    }
}

void DrawVolumeProfile(Gdiplus::Graphics& g, const RECT& chartRect) {
    if (!g_indicatorsEnabled[INDICATOR_VOLUME_PROFILE] || g_volumeProfiles.empty()) return;

    float margin = 40.0f;
    float priceAxisWidth = 80.0f;
    float timeAxisHeight = 30.0f;
    float chartAreaX = static_cast<float>(chartRect.left) + margin;
    float chartAreaY = static_cast<float>(chartRect.top) + margin;
    float chartDrawAreaWidth = static_cast<float>(chartRect.right - chartRect.left) - margin * 2 - priceAxisWidth;
    float chartAreaHeight = static_cast<float>(chartRect.bottom - chartRect.top) - margin * 2 - timeAxisHeight;

    float currentCandleWidth = (candles.empty() ? 1.0f : (chartDrawAreaWidth / candles.size()) * g_zoomLevel);
    float profileWidth = 100.0f;

    // Couleurs améliorées
    Gdiplus::SolidBrush aboveVABrush(Gdiplus::Color(180, 255, 0, 0)); // Rouge vif pour la zone au-dessus du VAH
    Gdiplus::SolidBrush valueAreaBrush(Gdiplus::Color(180, 0, 191, 255)); // Cyan plus clair et plus visible
    Gdiplus::SolidBrush belowVALBrush(Gdiplus::Color(180, 0, 255, 0)); // Vert vif pour la zone en dessous de la VAL
    Gdiplus::SolidBrush pocBarBrush(Gdiplus::Color(255, 255, 255, 0)); // Jaune clair pour un meilleur contraste
    Gdiplus::Pen pocLinePen(Gdiplus::Color(255, 255, 0, 0), 1.0f);
    Gdiplus::Pen vaLinePen(Gdiplus::Color(255, 255, 165, 0), 1.0f);
    Gdiplus::Pen vahLinePen(Gdiplus::Color(255, 255, 0, 0), 1.0f); // Ligne VAH en rouge vif

    // Couleurs pour la polarisation du volume
    Gdiplus::SolidBrush buyDominantBrush(Gdiplus::Color(200, 0, 150, 0)); // Vert foncé
    Gdiplus::SolidBrush sellDominantBrush(Gdiplus::Color(200, 150, 0, 0)); // Rouge foncé
    
    Gdiplus::FontFamily fontFamily(L"Arial");
    Gdiplus::Font font(&fontFamily, 9, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::StringFormat stringFormatNear;
    stringFormatNear.SetAlignment(Gdiplus::StringAlignmentNear);
    stringFormatNear.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::StringFormat stringFormatFar;
    stringFormatFar.SetAlignment(Gdiplus::StringAlignmentFar);
    stringFormatFar.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    
    // Logique pour les intervalles longs (1h, 4h, 1d, 1w) et M1 : un seul profil à droite
    bool isStaticMode = (g_currentInterval == "1h" || g_currentInterval == "4h" || g_currentInterval == "1d" || g_currentInterval == "1w" || g_currentInterval == "1m");

    if (isStaticMode && !g_volumeProfiles.empty()) {
        const auto& profile = g_volumeProfiles[0];
        
        double sessionPriceRange = profile.maxSessionPrice - profile.minSessionPrice;
        if (sessionPriceRange == 0) sessionPriceRange = 1.0;
        int numBuckets = 100;
        if (g_currentInterval == "1d" || g_currentInterval == "1w") numBuckets = 50;
        else if (g_currentInterval == "1m") numBuckets = 400; // Granularité fine pour M1
        double priceBucketSize = sessionPriceRange / numBuckets;
        if (priceBucketSize == 0) priceBucketSize = 0.01;
        float profileDrawX = chartAreaX + chartDrawAreaWidth;
        
        if (profile.maxVolume > 0) {
            for (const auto& bucket : profile.volumePerPriceBucket) {
                double price = profile.minSessionPrice + bucket.first * priceBucketSize;
                float yBucketTop = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(price + priceBucketSize) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
                float yBucketBottom = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(price) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
                float barHeight = std::abs(yBucketTop - yBucketBottom);
                if (barHeight < 1.0f) continue;
                
                float barWidth = (static_cast<float>(bucket.second) / static_cast<float>(profile.maxVolume)) * profileWidth;
                if (barWidth < 1.0f) barWidth = 1.0f;
                
                Gdiplus::RectF barRect(profileDrawX, yBucketTop, barWidth, barHeight);
                Gdiplus::SolidBrush* currentBrush;

                if (price >= profile.valPrice && price <= profile.vahPrice) {
                    currentBrush = &valueAreaBrush;
                } else if (price < profile.valPrice) {
                    currentBrush = &belowVALBrush;
                } else {
                    currentBrush = &aboveVABrush;
                }
                
                if (std::abs(price - profile.pocPrice) < priceBucketSize) {
                    currentBrush = &pocBarBrush;
                }
                
                g.FillRectangle(currentBrush, barRect);
            }
        }
        
        // Dessin des lignes statiques
        if (profile.pocPrice != 0.0) {
            float yPOC = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(profile.pocPrice) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
            g.DrawLine(&pocLinePen, chartAreaX, yPOC, chartAreaX + chartDrawAreaWidth, yPOC);
        }
        if (profile.vahPrice != 0.0) {
            float yVAH = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(profile.vahPrice) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
            g.DrawLine(&vahLinePen, chartAreaX, yVAH, chartAreaX + chartDrawAreaWidth, yVAH);
        }
        if (profile.valPrice != 0.0) {
            float yVAL = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(profile.valPrice) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
            g.DrawLine(&vaLinePen, chartAreaX, yVAL, chartAreaX + chartDrawAreaWidth, yVAL);
        }

        // Dessin des LVN et HVN pour le profil statique
        Gdiplus::Pen lvnPen(Gdiplus::Color(180, 255, 255, 255), 1.0f); // Blanc cassé pour les LVN
        Gdiplus::Pen hvnPen(Gdiplus::Color(180, 255, 255, 0), 1.0f); // Jaune pour les HVN

        for (int bucketIndex : profile.lvnBuckets) {
            double price = profile.minSessionPrice + bucketIndex * priceBucketSize;
            float y = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(price) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
            g.DrawLine(&lvnPen, chartAreaX, y, chartAreaX + chartDrawAreaWidth, y);
        }
        for (int bucketIndex : profile.hvnBuckets) {
            double price = profile.minSessionPrice + bucketIndex * priceBucketSize;
            float y = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(price) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
            g.DrawLine(&hvnPen, chartAreaX, y, chartAreaX + chartDrawAreaWidth, y);
        }


    } else {
        // Logique pour les intervalles M5 et M15 (profils par session)
        for (const auto& profile : g_volumeProfiles) {
            float sessionWidth = (profile.endCandleIndex - profile.startCandleIndex + 1) * currentCandleWidth;
            float sessionX = chartAreaX + (profile.startCandleIndex * currentCandleWidth) + g_scrollOffset;

            if (sessionX + sessionWidth < chartAreaX || sessionX > chartAreaX + chartDrawAreaWidth) continue;

            double sessionPriceRange = profile.maxSessionPrice - profile.minSessionPrice;
            if (sessionPriceRange == 0) sessionPriceRange = 1.0;
            int numBuckets = 100;
            double priceBucketSize = sessionPriceRange / numBuckets;
            if (priceBucketSize == 0) priceBucketSize = 0.01;
            
            float profileDrawX = sessionX;

            if (profile.maxVolume > 0) {
                for (const auto& bucket : profile.volumePerPriceBucket) {
                    double price = profile.minSessionPrice + bucket.first * priceBucketSize;
                    
                    float yBucketTop = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(price + priceBucketSize) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
                    float yBucketBottom = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(price) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
                    float barHeight = std::abs(yBucketTop - yBucketBottom);
                    if (barHeight < 1.0f) continue;
                    
                    float barWidth = (static_cast<float>(bucket.second) / static_cast<float>(profile.maxVolume)) * profileWidth;
                    if (barWidth < 1.0f) barWidth = 1.0f;
                    
                    Gdiplus::RectF barRect(profileDrawX, yBucketTop, barWidth, barHeight);
                    Gdiplus::SolidBrush* currentBrush;
                    
                    // Couleur du volume en fonction de la dominance acheteur/vendeur
                    if (profile.volumeBuyPerBucket.count(bucket.first) && profile.volumeSellPerBucket.count(bucket.first)) {
                        if (profile.volumeBuyPerBucket.at(bucket.first) > profile.volumeSellPerBucket.at(bucket.first)) {
                            currentBrush = &buyDominantBrush;
                        } else {
                            currentBrush = &sellDominantBrush;
                        }
                    } else if (profile.volumeBuyPerBucket.count(bucket.first)) {
                             currentBrush = &buyDominantBrush;
                    } else if (profile.volumeSellPerBucket.count(bucket.first)) {
                             currentBrush = &sellDominantBrush;
                    } else {
                             currentBrush = &valueAreaBrush; // Couleur par défaut si aucun volume dominant
                    }
                    if (std::abs(price - profile.pocPrice) < priceBucketSize) {
                             currentBrush = &pocBarBrush;
                    }
                    
                    g.FillRectangle(currentBrush, barRect);
                }
            }
            
            if (profile.pocPrice != 0.0) {
                float yPOC = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(profile.pocPrice) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
                g.DrawLine(&pocLinePen, sessionX, yPOC, sessionX + sessionWidth, yPOC);
            }
            if (profile.vahPrice != 0.0) {
                float yVAH = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(profile.vahPrice) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
                g.DrawLine(&vahLinePen, sessionX, yVAH, sessionX + sessionWidth, yVAH);
            }
            if (profile.valPrice != 0.0) {
                float yVAL = chartAreaY + chartAreaHeight * (1 - (static_cast<float>(profile.valPrice) - static_cast<float>(g_globalMinPrice)) / static_cast<float>(g_globalPriceRange));
                g.DrawLine(&vaLinePen, sessionX, yVAL, sessionX + sessionWidth, yVAL);
            }
        }
    }
}