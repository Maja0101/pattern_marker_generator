#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_DEBUG

#include <vector>
#include <memory>
#include <iostream>

#include <spdlog/spdlog.h>
#include <clipper2/clipper.h>

#include "utils/logger_setup.hpp"
#include "utils/timer.hpp"
#include "utils/config.hpp"
#include "common/geometry_types.hpp"
#include "geometry_preparation/transformations.hpp"
#include "pattern/pattern_piece.hpp"
#include "pattern/shapes.hpp"
#include "pattern/nested_item.hpp"
#include "nesting/basic_algorithm.hpp"
#include "nesting/advanced_algorithm.hpp"
#include "nesting/stats_recalculation.hpp"
#include "pattern/nesting_result.hpp"
#include "pattern/svg_exporter.hpp"
#include "sample_input.hpp"

using namespace pmg;

int main()
{
    logging::initialize();

    if constexpr (config::MAIN_DEBUG) {

        if constexpr (config::DEVELOPMENT) SPDLOG_INFO("Starting Pattern Marker Generator...");

        std::vector<geometry::Point64> fabricPts = {
            {0, 2345098},
            {127522, 1043100},
            {724809, 150000},
            {1181583, 162641},
            {1533761, 468115},
            {1550000, 2600000},
            {820761, 2589409}
        };
        
        // Verify the result of the algorithm
        pattern::Fabric fabric(fabricPts, 180, false);
        nesting::AdvancedAlgorithm alg(fabric);
        std::vector<pmg::pattern::PatternPiece> testPieces = samples::getTestPieces2();
        pattern::NestingResult result = alg.execute(testPieces);


        if constexpr (config::DEVELOPMENT) SPDLOG_INFO(std::format("The nesting was{} finished", (result.wasSuccessful ? "" : "n't")));
        if constexpr (config::DEVELOPMENT) SPDLOG_INFO(std::format("The minmal length of fabric needed is {} mm", result.minLength));
        if constexpr (config::DEVELOPMENT) SPDLOG_INFO(std::format("Execution time: {} ms", result.executionTime));

        if constexpr (config::DEVELOPMENT) SPDLOG_INFO(std::format("Scraps: {}, {} smm {}% Fabric: {} mm, {} smm {}% Waste: {} smm {}%", 
            result.stats.usableScrapCount, result.stats.usableScrapsArea, result.stats.usableScrapsPercentage,
            result.stats.remainingFabricLength, result.stats.remainingFabricArea, result.stats.remainingFabricPercentage,
            result.stats.wasteArea, result.stats.wastePercentage)
        );
        
        if constexpr (config::DEBUG_MODE_DETAILED) {
            for (const auto& p : result.positions) {
                SPDLOG_INFO(std::format("{} {} {} {} ({}, {})", p.id, p.rotationAngle, p.isMirrored, p.isFlipped180, p.x, p.y));
            }
        }

        if constexpr (config::DEVELOPMENT) visualisation::SvgExporter::exportFinalLayouts("layout", fabric, alg.getItemsQueue());

    }

    return 0;
}


