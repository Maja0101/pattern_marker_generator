#include <catch2/catch_amalgamated.hpp>
#include <clipper2/clipper.h>

#include "pattern/shapes.hpp"
#include "geometry_calculations/calculations.hpp"
#include "pattern/nesting_result.hpp"

TEST_CASE("Calculating score for nesting result", "[evaluation]") {
    SECTION("Regular fabric") {
        std::vector<pmg::geometry::Point64> fabricPts = {
            {      0,      0},  
            {2000000,      0},  
            {2000000, 500000}, 
            {      0, 500000}  
        };
        pmg::pattern::Fabric fabric(fabricPts, 90);

        SECTION("No fabric left") {
            Clipper2Lib::Paths64 placedItems = {
                {
                    {      0,      0},  
                    {2000000,      0},  
                    {2000000, 200000}, 
                    {      0, 200000}
                },
                {
                    {      0, 200000},  
                    { 400000, 200000},  
                    { 400000, 500000}, 
                    {      0, 500000}
                },
                {
                    { 400000, 200000},  
                    {2000000, 200000},  
                    {2000000, 500000}, 
                    { 400000, 500000}
                }
            };
            int64_t maxRightPoint = 2000000;
            
            pmg::pattern::NestingStats result = pmg::geometry::calculations::evaluate(placedItems, fabric, maxRightPoint);

            REQUIRE(result.usableScrapCount == 0);
            REQUIRE(result.usableScrapsArea == 0);
            REQUIRE(result.usableScrapsPercentage == 0);

            REQUIRE(result.effectiveScrapsArea == 0);
            REQUIRE(result.effectiveScrapsPercentage == 0);

            REQUIRE(result.remainingFabricLength == 0);
            REQUIRE(result.remainingFabricArea == 0);
            REQUIRE(result.remainingFabricPercentage == 0);

            REQUIRE(result.wasteArea == 0);
            REQUIRE(result.wastePercentage == 0);
        }

        SECTION("No items") {
            Clipper2Lib::Paths64 placedItems;
            int64_t maxRightPoint = 0;
            
            pmg::pattern::NestingStats result = pmg::geometry::calculations::evaluate(placedItems, fabric, maxRightPoint);

            REQUIRE(result.usableScrapCount == 0);
            REQUIRE(result.usableScrapsArea == 0);
            REQUIRE(result.usableScrapsPercentage == 0);

            REQUIRE(result.effectiveScrapsArea == 0);
            REQUIRE(result.effectiveScrapsPercentage == 0);

            REQUIRE(result.remainingFabricLength == 2000);
            REQUIRE(result.remainingFabricArea == 1000000);
            REQUIRE(result.remainingFabricPercentage == 100);

            REQUIRE(result.wasteArea == 0);
            REQUIRE(result.wastePercentage == 0);
        }

        SECTION("Straight edge of items") {
            Clipper2Lib::Paths64 placedItems = {
                {
                    {      0,      0},  
                    { 400000,      0},  
                    { 400000, 200000}, 
                    {      0, 200000}
                },
                {
                    {      0, 200000},  
                    { 400000, 200000},  
                    { 400000, 500000}, 
                    {      0, 500000}
                }
            };
            int64_t maxRightPoint = 400000;
            
            pmg::pattern::NestingStats result = pmg::geometry::calculations::evaluate(placedItems, fabric, maxRightPoint);

            REQUIRE(result.usableScrapCount == 0);
            REQUIRE(result.usableScrapsArea == 0);
            REQUIRE(result.usableScrapsPercentage == 0);

            REQUIRE(result.effectiveScrapsArea == 0);
            REQUIRE(result.effectiveScrapsPercentage == 0);

            REQUIRE(result.remainingFabricLength == 1600);
            REQUIRE(result.remainingFabricArea == 800000);
            REQUIRE(result.remainingFabricPercentage == 80);

            REQUIRE(result.wasteArea == 0);
            REQUIRE(result.wastePercentage == 0);
        }

        SECTION("Uneven edge of items") {
            Clipper2Lib::Paths64 placedItems = {
                {
                    {      0,      0},  
                    { 400000,      0},  
                    { 400000, 200000}, 
                    {      0, 200000}
                },
                {
                    {      0, 200000},  
                    { 600000, 200000},  
                    { 600000, 500000}, 
                    {      0, 500000}
                }
            };
            int64_t maxRightPoint = 600000;
            
            pmg::pattern::NestingStats result = pmg::geometry::calculations::evaluate(placedItems, fabric, maxRightPoint);

            REQUIRE(result.usableScrapCount == 0);
            REQUIRE(result.usableScrapsArea == 0);
            REQUIRE(result.usableScrapsPercentage == 0);

            REQUIRE(result.effectiveScrapsArea == 0);
            REQUIRE(result.effectiveScrapsPercentage == 0);

            REQUIRE(result.remainingFabricLength == 1400);
            
            REQUIRE(result.remainingFabricArea == 740000);
            REQUIRE(result.remainingFabricPercentage == 74);

            REQUIRE(result.wasteArea == 0);
            REQUIRE(result.wastePercentage == 0);
        }

        SECTION("Scraps smaller than minimum") {
            SECTION("Too narrow scrap") {
                Clipper2Lib::Paths64 placedItems = {
                    {
                        {      0,      0},  
                        { 100000,      0},  
                        { 100000, 500000}, 
                        {      0, 500000}
                    },
                    {
                        { 900000,      0},  
                        {1000000,      0},  
                        {1000000, 500000}, 
                        { 900000, 500000}
                    },
                    {
                        { 300000,      0},  
                        { 700000,      0},  
                        { 700000, 200000}, 
                        { 300000, 200000}
                    },
                    {
                        { 300000, 300000},  
                        { 700000, 300000},  
                        { 700000, 500000}, 
                        { 300000, 500000}
                    }
                };
                int64_t maxRightPoint = 1000000;
                
                pmg::pattern::NestingStats result = pmg::geometry::calculations::evaluate(placedItems, fabric, maxRightPoint);

                REQUIRE(result.usableScrapCount == 2);
                REQUIRE(result.usableScrapsArea == 200000);
                REQUIRE(result.usableScrapsPercentage == 20);

                REQUIRE(result.effectiveScrapsArea == 200000);
                REQUIRE(result.effectiveScrapsPercentage == 20);

                REQUIRE(result.remainingFabricLength == 1000);
                REQUIRE(result.remainingFabricArea == 500000);
                REQUIRE(result.remainingFabricPercentage == 50);

                REQUIRE(result.wasteArea == 40000);
                REQUIRE(result.wastePercentage == 4);                
            }

            SECTION("Scrap with too small area") {
                Clipper2Lib::Paths64 placedItems = {
                    {
                        {      0,      0},  
                        { 300000,      0},  
                        { 300000, 500000}, 
                        {      0, 500000}
                    },
                    {
                        { 300000,      0},  
                        {1000000,      0},  
                        {1000000, 500000}, 
                        { 450000, 500000},
                        { 450000, 300000},
                        { 300000, 300000}
                    }
                };
                int64_t maxRightPoint = 1000000;
                
                pmg::pattern::NestingStats result = pmg::geometry::calculations::evaluate(placedItems, fabric, maxRightPoint);

                REQUIRE(result.usableScrapCount == 0);
                REQUIRE(result.usableScrapsArea == 0);
                REQUIRE(result.usableScrapsPercentage == 0);

                REQUIRE(result.effectiveScrapsArea == 0);
                REQUIRE(result.effectiveScrapsPercentage == 0);

                REQUIRE(result.remainingFabricLength == 1000);
                REQUIRE(result.remainingFabricArea == 500000);
                REQUIRE(result.remainingFabricPercentage == 50);

                REQUIRE(result.wasteArea == 30000);
                REQUIRE(result.wastePercentage == 3);    
            }

            SECTION("Irregular scrap with smaller effective area") {
                Clipper2Lib::Paths64 placedItems = {
                    {
                        {      0,      0},  
                        { 200000,      0},  
                        { 200000, 200000}, 
                        {      0, 200000}
                    },
                    {
                        { 400000,      0},  
                        { 600000,      0},  
                        { 600000, 500000}, 
                        {      0, 500000},
                        {      0, 400000},
                        { 400000, 400000}
                    }
                };
                int64_t maxRightPoint = 600000;
                
                pmg::pattern::NestingStats result = pmg::geometry::calculations::evaluate(placedItems, fabric, maxRightPoint);

                REQUIRE(result.usableScrapCount == 1);
                REQUIRE(result.usableScrapsArea == 120000);
                REQUIRE(result.usableScrapsPercentage == 12);

                REQUIRE(result.effectiveScrapsArea == 102857);
                REQUIRE(result.effectiveScrapsPercentage == 10);

                REQUIRE(result.remainingFabricLength == 1400);
                REQUIRE(result.remainingFabricArea == 700000);
                REQUIRE(result.remainingFabricPercentage == 70);

                REQUIRE(result.wasteArea == 0);
                REQUIRE(result.wastePercentage == 0);    
            }
        }
    }

    SECTION("Irregular fabric") {
        std::vector<pmg::geometry::Point64> fabricPts = {
            {      0,      0},  
            { 400000,      0},  
            {1000000,      0}, 
            {1000000, 600000}, 
            { 800000, 600000}, 
            { 800000,1000000}, 
            { 400000,1000000}, 
            {      0,1000000}  
        };
        pmg::pattern::Fabric fabric(fabricPts, 270);

        Clipper2Lib::Paths64 placedItems = {
            {
                {      0,      0},  
                { 400000,      0},  
                { 400000,1000000}, 
                {      0,1000000}
            }
        };
        int64_t maxRightPoint = 400000;
        
        pmg::pattern::NestingStats result = pmg::geometry::calculations::evaluate(placedItems, fabric, maxRightPoint);

        REQUIRE(result.usableScrapCount == 0);
        REQUIRE(result.usableScrapsArea == 0);
        REQUIRE(result.usableScrapsPercentage == 0);

        REQUIRE(result.effectiveScrapsArea == 0);
        REQUIRE(result.effectiveScrapsPercentage == 0);

        REQUIRE(result.remainingFabricLength == 600);
        REQUIRE(result.remainingFabricArea == 520000);
        REQUIRE(result.remainingFabricPercentage == 57);

        REQUIRE(result.wasteArea == 0);
        REQUIRE(result.wastePercentage == 0);
    }

    SECTION("Scattered layout") {
        pmg::pattern::Fabric fabric(1500000, 1700000, false);

        Clipper2Lib::Paths64 placedItems = {
            {
                {       0,       0},  
                {  200000,       0},
                {  200000, 1500000},  
                {       0, 1500000}, 
            },
            {
                {  700000,  500000},  
                { 1200000,  500000},
                { 1200000, 1000000},  
                {  700000, 1000000}, 
            }
        };
        int64_t maxRightPoint = 1200000;
        
        pmg::pattern::NestingStats result = pmg::geometry::calculations::evaluate(placedItems, fabric, maxRightPoint);

        REQUIRE(result.usableScrapsArea == 0);
        REQUIRE(result.usableScrapCount == 0);
        REQUIRE(result.usableScrapsPercentage == 0);

        REQUIRE(result.effectiveScrapsArea == 0);
        REQUIRE(result.effectiveScrapsPercentage == 0);

        REQUIRE(result.remainingFabricLength == 500);
        
        REQUIRE(result.remainingFabricArea == 2000000);
        REQUIRE(result.remainingFabricPercentage == 78);

        REQUIRE(result.wasteArea == 0);
        REQUIRE(result.wastePercentage == 0);
    }
}