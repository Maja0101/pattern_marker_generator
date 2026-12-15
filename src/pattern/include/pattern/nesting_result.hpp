#pragma once

#include <cstdint>
#include <vector>

namespace pmg::pattern {

struct ItemPlacement {
    int64_t id;
    int rotationAngle;
    bool isMirrored;
    bool isFlipped180;
    double x;
    double y;
};

struct NestingStats {
    int64_t totalFabricArea{0};
    int64_t totalFabricLength{0};

    int usableScrapCount{0};
    int64_t usableScrapsArea{0};
    int usableScrapsPercentage{0};

    int64_t effectiveScrapsArea{0};
    int effectiveScrapsPercentage{0};

    int64_t remainingFabricLength{0};
    int64_t remainingFabricArea{0};
    int remainingFabricPercentage{0};

    int64_t effectiveRemainingFabricArea{0};
    int effectiveRemainingFabricPercentage{0};

    int64_t wasteArea{0};
    int wastePercentage{0};
};

struct NestingResult {
    bool wasSuccessful{false};
    int64_t minLength{0};
    int executionTime{0};
    NestingStats stats{};
    std::vector<ItemPlacement> positions{};
};

struct NestingScore {
    NestingResult result;
    double score{0.0};
};

} // namespace pmg::nesting