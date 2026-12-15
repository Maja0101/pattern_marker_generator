#include <algorithm>
#include <cstddef>
#include <unordered_map>
#include <array>
#include <cmath>
#include <ranges>

#include <spdlog/spdlog.h>

#include "common/helpers.hpp"
#include "utils/config.hpp"
#include "geometry_calculations/calculations.hpp"
#include "geometry_calculations/ifp_pocket_calculations.hpp"
#include "pattern/svg_exporter.hpp"

namespace pmg::geometry::calculations::utils {

struct OuterCandidate {
    Clipper2Lib::Path64 path;
    int64_t areaSmm{0};
    int64_t holeAreaSmm{0};
    int64_t minX{0};
    int64_t maxX{0};
    int64_t minY{0};
    int64_t maxY{0};
};

void computeBoundsForCandidate(const Clipper2Lib::Path64& path, int64_t& minX,  int64_t& maxX, int64_t& minY, int64_t& maxY) {
    minX = maxX = path.front().x;
    minY = maxY = path.front().y;
    for(const auto& point : path) {
        minX = std::min(minX, point.x);
        maxX = std::max(maxX, point.x);
        minY = std::min(minY, point.y);
        maxY = std::max(maxY, point.y);
    }
}

std::array<int, 4> calculatePercentages(const std::array<int64_t, 4>& areas, const int64_t totalArea) {
    if (totalArea == 0) {
        return {0, 0, 0, 0};
    }

    std::array<int, 4> results;
    std::array<int64_t, 4> remainders;

    int sum = 0;
    const int PCS_SCALE = 100;
    for (int i = 0; i < 4; ++i) {
        results[i] = static_cast<int>((areas[i] * PCS_SCALE) / totalArea);
        remainders[i] = (areas[i] * PCS_SCALE) % totalArea;
        sum += results[i];
    }

    std::array<int, 4> indexes = {0, 1, 2, 3};

    std::ranges::stable_sort(indexes, [&](int a, int b) {
        return remainders[a] > remainders[b];
    });

    const int LEFT = 100 - sum;
    for (int i = 0; i < LEFT; ++i) {
        results[indexes[i]] += 1;
    }

    return results;
}

} // namespace pmg::geometry::calculations::utils

namespace pmg::geometry::calculations {

Clipper2Lib::Point64 toClipperPoint(const Point64 &point)
{
    return Clipper2Lib::Point64{ point.x, point.y };
}

Clipper2Lib::Paths64 transaltePaths(const Clipper2Lib::Paths64 &paths, const Clipper2Lib::Point64 &point)
{
    Clipper2Lib::Paths64 result = paths;
    for (auto& path : result) {
        for (auto& p : path) {
            p.x += point.x;
            p.y += point.y;
        }
    }
    return result;
}

Point64 rotatePointCcwBy(const Point64 &point, int angle) {
    const int GRAINLINE_CCW = 360 - angle;
    return transformPolygon({ point }, GRAINLINE_CCW, false, false)[0];
}
Point64 rotatePointCwBy(const Point64 &point, int angle)
{
    return transformPolygon({ point }, angle, false, false)[0];
};

Clipper2Lib::Point64 snapToBoundaries(Clipper2Lib::Point64 point, const Clipper2Lib::Paths64 &ifpPaths, const std::vector<Clipper2Lib::Paths64> &originalNfps, int64_t epsilon)
{
    // Snap to IFP 
    for (const auto& path : ifpPaths) {
        for (const auto& ref : path) {
            if (std::abs(point.x - ref.x) <= epsilon) point.x = ref.x;
            if (std::abs(point.y - ref.y) <= epsilon) point.y = ref.y;
        }
    }

    // Snap to original NFP
    auto snap = [&](auto& val, auto target) {
        if (std::abs(val - target) <= epsilon) val = target;
    };

    for (const auto& ref : originalNfps | std::views::join | std::views::join) {
        snap(point.x, ref.x);
        snap(point.y, ref.y);
    }

    return point;
}

std::vector<pattern::NestedItem> prepareItems(std::vector<pattern::PatternPiece> &patternPieces)
{
    size_t total = 0;
    for (auto& piece : patternPieces) {
        for (const auto& variant : piece.getVariants()) {
            total += variant.getRequiredQuantity();
        }
    }

    std::vector<pattern::NestedItem> items;
    items.reserve(total);

    for (auto& piece : patternPieces) {

        if constexpr (config::DEBUG_MODE_DETAILED) {
            SPDLOG_INFO(piece.toString());
        }

        for (auto& variant : piece.getVariants()) {

            if constexpr (config::DEBUG_MODE_DETAILED) {
                SPDLOG_INFO(variant.toString());
            }

            items.insert(items.end(), variant.getRequiredQuantity(), pattern::NestedItem(&variant));
        }
    }

    if constexpr (config::DEBUG_MODE_DETAILED) {
        for (const auto& item : items) {
            SPDLOG_INFO(item.toString());
        }
    }
    
    return items;
}

std::vector<pattern::PieceVariant> getAllVariants(std::vector<pattern::PatternPiece> &patternPieces)
{
    if constexpr (config::DEBUG_MODE_DETAILED) {
        SPDLOG_INFO(std::format("Number of pattern pieces: {}", patternPieces.size()));
    }

    std::unordered_map<int64_t, pattern::PieceVariant> variantMap;

    for (auto& piece : patternPieces) {

        if constexpr (config::DEBUG_MODE_DETAILED) {
            SPDLOG_INFO(std::format("Pattern pieces no. {}", piece.getId()));
            SPDLOG_INFO(std::format("Number of variants: {}", piece.getVariants().size()));
        }

        for (auto& variant : piece.getVariants()) {
            variantMap.try_emplace(variant.getGlobalId(false), variant);
        }
    }

    if constexpr (config::DEBUG_MODE_DETAILED) {
        SPDLOG_INFO(std::format("Processed variants: {}", variantMap.size()));
    }

    std::vector<pattern::PieceVariant> allVariants;
    allVariants.reserve(variantMap.size());

    for (const auto& [id, variant] : variantMap) {
        allVariants.push_back(variant);
    }

    if constexpr (config::DEBUG_MODE_DETAILED) {
        SPDLOG_INFO(std::format("Number of all variants: {}", allVariants.size()));
    }

    return allVariants;
}

bool isOnEdge(const Clipper2Lib::Path64 &path, const Clipper2Lib::Paths64 &fabricPaths, int64_t tolerance)
{
    if (fabricPaths.empty() || fabricPaths[0].size() < 3 || path.empty() || tolerance < 0) return false;

    const Clipper2Lib::Paths64 innerFabric = Clipper2Lib::InflatePaths(
        fabricPaths,
        -static_cast<double>(tolerance),
        Clipper2Lib::JoinType::Round, 
        Clipper2Lib::EndType::Polygon
    );

    const Clipper2Lib::Paths64 innerEdgeBand = Clipper2Lib::Difference(
        fabricPaths,
        innerFabric,
        Clipper2Lib::FillRule::NonZero
    );

    const Clipper2Lib::Paths64 overlap = Clipper2Lib::Intersect(
        Clipper2Lib::Paths64{ path },
        innerEdgeBand,
        Clipper2Lib::FillRule::NonZero
    );

    return !overlap.empty();
}

double calculateSolidity(const Clipper2Lib::Path64 &scrapPath)
{
    // Solidity is calculated as scrap area divided by scrap's convex hull area
    double scrapArea = std::abs(Clipper2Lib::Area(scrapPath));
    if (scrapArea <= 0) return 0.0;

    Clipper2Lib::Path64 scrapConvexHull = toClipperPath(utils::calculateConvexHull(fromClipperPath(scrapPath)));
    double convexHullArea = std::abs(Clipper2Lib::Area(scrapConvexHull));
    if (convexHullArea <= 0) return 0.0;

    double solidity = scrapArea / convexHullArea;
    return std::min(1.0, std::max(0.0, solidity));
}

pattern::NestingStats evaluate(const Clipper2Lib::Paths64 &allPlacedItems, const pattern::Fabric &fabric, int64_t maxRightPoint)
{
    pattern::NestingStats result;
    
    constexpr int SCALE = 1000; // converstion from internal units to mm
    constexpr int PCS_SCALE = 100; // multiplier for calculating percenatges 
    constexpr int MIN_SCRAP_WIDTH = 150000; // set min scrap width to 15 cm in internal units
    constexpr int64_t MIN_SCRAP_AREA = 40000; // set min scrap area to 0.04 sm in smm
    constexpr int64_t ABSOLUTE_MIN_REMAINING_FABRIC_WIDTH = 500000; // set min remaining fabric width to 50 cm in internal units
    
    const int64_t FABRIC_AREA_SCALE = static_cast<int64_t>(SCALE) * SCALE;
    const int64_t RELATIVE_MIN_REMAINING_FABRIC_WIDTH = std::min(fabric.getBoundingBox().Height(), ABSOLUTE_MIN_REMAINING_FABRIC_WIDTH);
    const int64_t MIN_REMAINING_FABRIC_AREA = RELATIVE_MIN_REMAINING_FABRIC_WIDTH * RELATIVE_MIN_REMAINING_FABRIC_WIDTH / FABRIC_AREA_SCALE;

    // Prepare fabric and placed items for calculation
    Clipper2Lib::Paths64 fabricAsPaths = { fabric.getPath() };
    Clipper2Lib::Paths64 allItemsCombined = Clipper2Lib::Union(allPlacedItems, Clipper2Lib::FillRule::NonZero);

    // Calculate total fabric are in smm
    result.totalFabricArea = std::abs(static_cast<int64_t>(Clipper2Lib::Area(fabricAsPaths))) / FABRIC_AREA_SCALE;

    // Calculate the paths of all parts of unused fabric
    Clipper2Lib::Paths64 rawUnusedFabric = Clipper2Lib::Difference(
        fabricAsPaths,
        allItemsCombined,
        Clipper2Lib::FillRule::NonZero
    );

    if constexpr (config::DEBUG_MODE_DETAILED) {
        for (const auto& path : rawUnusedFabric) {
            for (const auto& point : path) {
                SPDLOG_INFO(std::format("raw unused fabric part point ({}, {})", point.x, point.y));
            }
        }
    }
    
    // Clean up unused fabric
    // Deflating and Inflating raw unused fabric parts' paths discard the tiny and narrow scraps that are not usable
    const double DELTA = (MIN_SCRAP_WIDTH / 2.0);
    Clipper2Lib::Paths64 cleanedUnusedFabric = Clipper2Lib::InflatePaths(
        rawUnusedFabric,
        -DELTA,
        Clipper2Lib::JoinType::Miter, 
        Clipper2Lib::EndType::Polygon
    );

    cleanedUnusedFabric = Clipper2Lib::InflatePaths(
        cleanedUnusedFabric,
        DELTA,
        Clipper2Lib::JoinType::Miter, 
        Clipper2Lib::EndType::Polygon
    );

    if constexpr (config::DEBUG_MODE_DETAILED) {
        for (const auto& path : cleanedUnusedFabric) {
            for (const auto& point : path) {
                SPDLOG_INFO(std::format("cleaned unused fabric part point ({}, {})", point.x, point.y));
            }
        }
    }

    result.usableScrapCount = 0;
    result.usableScrapsArea = 0;
    result.effectiveScrapsArea = 0;
    result.remainingFabricArea = 0;
    result.effectiveRemainingFabricArea = 0;

    // Seprate outer contours from holes
    std::vector<utils::OuterCandidate> outerCandidates;
    std::vector<std::pair<Clipper2Lib::Point64, int64_t>> holes;

    for (const auto& path : cleanedUnusedFabric) {
        const double signedArea = Clipper2Lib::Area(path);
        const int64_t area = std::abs(static_cast<int64_t>(signedArea)) / FABRIC_AREA_SCALE;

        if (area <= 0) continue;

        if (signedArea < 0.0) {
            holes.emplace_back(path.front(), area);
        } else {
            utils::OuterCandidate candidate;
            candidate.path = path;
            candidate.areaSmm = area;
            candidate.holeAreaSmm = 0;
            utils::computeBoundsForCandidate(path, candidate.minX, candidate.maxX, candidate.minY, candidate.maxY);
            outerCandidates.push_back(std::move(candidate));
        }
    }

    // Attach holes to its outer countours
    if (!holes.empty() && !outerCandidates.empty()) {
        if (outerCandidates.size() == 1) {
            for (const auto& [holePoint, holeArea] : holes) {
                outerCandidates[0].holeAreaSmm += holeArea;
            }
        } else {
            for (const auto& [holePoint, holeArea] : holes) {
                size_t bestIdx = outerCandidates.size();
                int64_t smallestArea = std::numeric_limits<int64_t>::max();

                for (size_t i = 0; i < outerCandidates.size();  ++i) {
                    const auto& candidate = outerCandidates[i];

                    if (holePoint.x < candidate.minX || holePoint.x > candidate.maxX ||
                        holePoint.y < candidate.minY || holePoint.y > candidate.maxY) {
                        continue;
                    }

                    if (candidate.areaSmm < smallestArea && 
                        Clipper2Lib::PointInPolygon(holePoint, candidate.path) != Clipper2Lib::PointInPolygonResult::IsOutside) {
                        smallestArea = candidate.areaSmm;
                        bestIdx = i;
                    }
                }

                if (bestIdx < outerCandidates.size()) {
                    outerCandidates[bestIdx].holeAreaSmm += holeArea;
                }
            }
        }
    }

    // Classify each part as the scrap or the remaining fabric
    for (const auto& candidate : outerCandidates) {
        const int64_t netArea = std::max<int64_t>(0, candidate.areaSmm - candidate.holeAreaSmm);

        if (netArea <= 0) continue;

        const bool hasHole = (candidate.holeAreaSmm > 0);
        const bool onOuterEdge = isOnEdge(candidate.path, fabricAsPaths);
        const bool meetsRemainingArea = netArea >= MIN_REMAINING_FABRIC_AREA;
        const bool isWideEnough = (candidate.maxY - candidate.minY) >= RELATIVE_MIN_REMAINING_FABRIC_WIDTH;

        const bool isRemainingFabric = onOuterEdge && meetsRemainingArea && isWideEnough;

        double solidity = calculateSolidity(candidate.path);

        if (hasHole && candidate.areaSmm > 0 && solidity > 0.0) {
            const double holeRatio = static_cast<double>(candidate.holeAreaSmm) / static_cast<double>(candidate.areaSmm);
            solidity = std::max(0.0, solidity * (1.0 - holeRatio));
        }

        if (isRemainingFabric) {
            result.remainingFabricArea += netArea;

            if (solidity == 1.0) {
                result.effectiveRemainingFabricArea += netArea;
            } else if (solidity > 0.0) {
                result.effectiveRemainingFabricArea += static_cast<int64_t>(static_cast<long double>(netArea) * solidity);
            }
        } else if (netArea >= MIN_SCRAP_AREA) {
            ++result.usableScrapCount;
            result.usableScrapsArea += netArea;

            if (solidity == 1.0) {
                result.effectiveScrapsArea += netArea;
            } else if (solidity > 0.0) {
                result.effectiveScrapsArea += static_cast<int64_t>(static_cast<long double>(netArea) * solidity);
            }
        }
    }

    // Calculate remaining fabric length
    result.totalFabricLength = (fabric.getBoundingBox().right) / SCALE;
    result.remainingFabricLength = (fabric.getBoundingBox().right - maxRightPoint) / SCALE;

    //Calculate waste
    int64_t usedArea = std::abs(static_cast<int64_t>(Clipper2Lib::Area(allItemsCombined))) / FABRIC_AREA_SCALE;
    result.wasteArea = result.totalFabricArea - usedArea - result.remainingFabricArea - result.usableScrapsArea;
    
    if constexpr (config::DEBUG_MODE_DETAILED) {
        SPDLOG_INFO(std::format("fabricArea {} usedArea {} remainingFabricArea {} usableScrapsArea {} wasteArea {}", 
            result.totalFabricArea, usedArea, result.remainingFabricArea, result.usableScrapsArea, result.wasteArea));
    }

    // Calculate percentages
    auto [
        usedAreaPercentage, 
        remainingFabricPercentage, 
        usableScrapsPercentage, 
        wastePercentage
    ] = utils::calculatePercentages({
        usedArea,
        result.remainingFabricArea,
        result.usableScrapsArea,
        result.wasteArea
    }, result.totalFabricArea);

    result.remainingFabricPercentage = remainingFabricPercentage;
    result.usableScrapsPercentage = usableScrapsPercentage;
    result.wastePercentage = wastePercentage;

    result.effectiveScrapsPercentage = static_cast<int>((result.effectiveScrapsArea * PCS_SCALE + (result.totalFabricArea / 2)) / result.totalFabricArea);
    result.effectiveRemainingFabricPercentage = static_cast<int>((result.effectiveRemainingFabricArea * PCS_SCALE + (result.totalFabricArea / 2)) / result.totalFabricArea);

    if constexpr (config::DEBUG_MODE_DETAILED) {
        SPDLOG_INFO(std::format("usedAreaPercentage {} remainingFabricPercentage {} effectiveRemainingFabricPercentage {}, usableScrapsPercentage {} effectiveScrapsPercentage {} wastePercentage {}", 
            usedArea * 100 / result.totalFabricArea, result.remainingFabricPercentage, result.effectiveRemainingFabricPercentage, result.usableScrapsPercentage, result.effectiveScrapsPercentage, result.wastePercentage));
    }

    return result;
}

pattern::NestingStats recalculateStats(const pattern::Fabric &fabric, std::vector<pattern::NestedItem> &nestedItems, const std::vector<pattern::ItemPlacement> &newPlacements)
{
    const int SCALE = 1000;
    Clipper2Lib::Paths64 placedItemsPaths;

    size_t n = newPlacements.size();
    int64_t maxRightPoint = 0;
    for (size_t i = 0; i < n; ++i) {
        const int64_t placementX = static_cast<int64_t>(std::llround(newPlacements[i].x * static_cast<double>(SCALE)));
        const int64_t placementY = static_cast<int64_t>(std::llround(newPlacements[i].y * static_cast<double>(SCALE)));

        geometry::Point64 unrotated = rotatePointCcwBy(
            geometry::Point64{placementX, placementY}, 
            fabric.getGrainline()
        );

        geometry::Point64 fabricRefPoint = fabric.getReferencePoint();
        geometry::Point64 refPoint = nestedItems[i].getVariant()->getReferencePoint();

        Point64 rawPosition{
            (fabricRefPoint.y - refPoint.y) - unrotated.y,
            unrotated.x - (fabricRefPoint.x - refPoint.x)
        };

        if constexpr (config::DEBUG_MODE_DETAILED) {
            SPDLOG_INFO(std::format("{} {} {}; {} {} {} {} {}", 
                unrotated.toString(),
                fabricRefPoint.toString(),
                refPoint.toString(),
                nestedItems[i].getVariant()->getPieceId(), 
                nestedItems[i].getVariant()->getRotationAngle(), 
                nestedItems[i].getVariant()->getIsMirrored(), 
                nestedItems[i].isFlipped(), rawPosition.toString()
            ));
        }

        placedItemsPaths.push_back(nestedItems[i].getItemPathAtPosition(rawPosition.x, rawPosition.y));
        nestedItems[i].lockInPosition(rawPosition.x, rawPosition.y);
        maxRightPoint = std::max(nestedItems[i].getItemBoundingBoxAtPosition().right, maxRightPoint);
    }

    if constexpr (config::DEBUG_MODE_DETAILED) {
        SPDLOG_INFO(std::format("{} {}", newPlacements.size(), nestedItems.size()));
        for (size_t i = 0; i < nestedItems.size(); ++i) {
            SPDLOG_INFO(std::format("ip: {} {} {} {} ({}, {}); ni: {} {} {} {} {}", 
                newPlacements[i].id, newPlacements[i].rotationAngle, newPlacements[i].isMirrored, newPlacements[i].isFlipped180, newPlacements[i].x, newPlacements[i].y,
                nestedItems[i].getVariant()->getPieceId(), nestedItems[i].getVariant()->getRotationAngle(), nestedItems[i].getVariant()->getIsMirrored(), nestedItems[i].isFlipped(), nestedItems[i].getPosition().toString()
            ));
        }
    }

    if constexpr (config::DEBUG_MODE_DETAILED) {
        visualisation::SvgExporter::exportLayout(
            "recreated_layout.svg", 
            fabric,
            nestedItems,
            nestedItems[0].getVariant()->getSeamAllowance(),
            nestedItems[0].getVariant()->getCuttingAllowance()
        );
    }

    return geometry::calculations::evaluate(placedItemsPaths, fabric, maxRightPoint);
}

} // namespace pmg::geometry::calculations