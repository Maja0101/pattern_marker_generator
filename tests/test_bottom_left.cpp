#include <catch2/catch_amalgamated.hpp>

#include "nesting/bottom_left.hpp"
#include "pattern/shapes.hpp"
#include "geometry_calculations/nfp_ifp_calculations.hpp"
#include "pattern/nfp_key.hpp"

TEST_CASE("Nesting pieces with Bottom Left", "[BottomLeft]") {
    struct ExpectedItem {
        int64_t x;
        int64_t y;
        bool locked;
    };

    auto checkNestedItem = [](const pmg::pattern::NestedItem& item, ExpectedItem expected) {
        CHECK(item.getPosition().x == expected.x);
        CHECK(item.getPosition().y == expected.y);
        CHECK(item.isLocked() == expected.locked);
    };

    SECTION("Regular fabric") {
        std::vector<pmg::geometry::Point64> fabricPts = {
            {      0,       0},
            {2000000,       0},
            {2000000, 2000000},
            {      0, 2000000}
        };
        pmg::pattern::Fabric fabric(fabricPts);
        
        SECTION("No pieces to place") {
            std::unordered_map<int64_t, Clipper2Lib::Paths64> ifpEmptyCache;
            std::unordered_map<pmg::pattern::NFPKey, Clipper2Lib::Paths64> nfpEmptyCache;
            pmg::nesting::BottomLeft bottomLeft(fabric, ifpEmptyCache, nfpEmptyCache);

            std::vector<pmg::pattern::NestedItem> items;

            REQUIRE(bottomLeft.performNesting(items).wasSuccessful);
            REQUIRE(items.empty());
        }

        SECTION("One piece to place") {
            std::vector<pmg::geometry::Point64> variantPts = {
                {2500,    0},
                {5000,    0},
                {5000, 5000},
                {   0, 5000},
                {   0, 2500},
                {2500, 2500}
            };

            pmg::pattern::PieceVariant variant(1, 1, 0, false, 1, false, 0, 0, variantPts);

            std::vector<pmg::pattern::NestedItem> items = { pmg::pattern::NestedItem(&variant) };
            std::vector<pmg::pattern::PieceVariant> variants = { variant };

            std::unordered_map<int64_t, Clipper2Lib::Paths64> ifpCache = pmg::geometry::calculations::calculateIFPCache(fabric, variants);;
            std::unordered_map<pmg::pattern::NFPKey, Clipper2Lib::Paths64> nfpCache = pmg::geometry::calculations::calculateNFPCache(variants);;
            pmg::nesting::BottomLeft bottomLeft(fabric, ifpCache, nfpCache);

            REQUIRE(items.size() == 1);
            checkNestedItem(items[0], {0, 0, false});

            REQUIRE(bottomLeft.performNesting(items).wasSuccessful);
            REQUIRE(items.size() == 1);
            checkNestedItem(items[0], {0, 0, true});
        }

        SECTION("Multiple pieces to place") {
            SECTION("Rectangle shapes") {
                std::vector<pmg::geometry::Point64> rectanglePts = {
                    {     0,      0},  
                    {400000,      0},  
                    {400000, 200000}, 
                    {     0, 200000}  
                };
                std::vector<pmg::geometry::Point64> tallRectPts = {
                    {     0,       0},  
                    {200000,       0},  
                    {200000, 1800000}, 
                    {     0, 1800000}  
                };
                std::vector<pmg::geometry::Point64> smallRectPts = {
                    {     0,      0},  
                    {200000,      0},  
                    {200000, 100000}, 
                    {     0, 100000}  
                };

                pmg::pattern::PieceVariant variant1(1, 1, 0, false, 1, false, 0, 0, rectanglePts);
                pmg::pattern::PieceVariant variant2(2, 2, 0, false, 1, false, 0, 0, tallRectPts);
                pmg::pattern::PieceVariant variant3(3, 3, 0, false, 1, false, 0, 0, smallRectPts);

                std::vector<pmg::pattern::NestedItem> items = { 
                    pmg::pattern::NestedItem(&variant1), 
                    pmg::pattern::NestedItem(&variant2),
                    pmg::pattern::NestedItem(&variant3)
                };

                std::vector<pmg::pattern::PieceVariant> variants = { variant1, variant2, variant3 };

                std::unordered_map<int64_t, Clipper2Lib::Paths64> ifpCache = pmg::geometry::calculations::calculateIFPCache(fabric, variants);;
                std::unordered_map<pmg::pattern::NFPKey, Clipper2Lib::Paths64> nfpCache = pmg::geometry::calculations::calculateNFPCache(variants);;
                pmg::nesting::BottomLeft bottomLeft(fabric, ifpCache, nfpCache);

                REQUIRE(items.size() == 3);
                for (size_t i = 0; i < items.size(); ++i) {
                    CAPTURE(i);
                    checkNestedItem(items[i], {0, 0, false});
                }

                REQUIRE(bottomLeft.performNesting(items).wasSuccessful);
                
                const std::vector<ExpectedItem> expected = {
                    {0, 0, true},
                    {0, 200000, true},
                    {200000, 200000, true}
                };
                
                REQUIRE(items.size() == 3);
                for (size_t i = 0; i < items.size(); ++i) {
                    CAPTURE(i);
                    checkNestedItem(items[i], expected[i]);
                }
            }

            SECTION("Irregular shapes") {
                std::vector<pmg::geometry::Point64> firstTrainglePts = {
                    {      0,      0},  
                    {1000000,      0},  
                    {      0, 500000}
                };
                std::vector<pmg::geometry::Point64> secondTrainglePts = {
                    {1000000,      0},  
                    {1000000, 500000},  
                    {      0, 500000}
                };

                pmg::pattern::PieceVariant variant1(1, 1, 0, false, 1, false, 0, 0, firstTrainglePts);
                pmg::pattern::PieceVariant variant2(2, 2, 0, false, 1, false, 0, 0, secondTrainglePts);

                std::vector<pmg::pattern::NestedItem> items = { 
                    pmg::pattern::NestedItem(&variant1), 
                    pmg::pattern::NestedItem(&variant2)
                };

                std::vector<pmg::pattern::PieceVariant> variants = { variant1, variant2 };

                std::unordered_map<int64_t, Clipper2Lib::Paths64> ifpCache = pmg::geometry::calculations::calculateIFPCache(fabric, variants);;
                std::unordered_map<pmg::pattern::NFPKey, Clipper2Lib::Paths64> nfpCache = pmg::geometry::calculations::calculateNFPCache(variants);;
                pmg::nesting::BottomLeft bottomLeft(fabric, ifpCache, nfpCache);

                REQUIRE(items.size() == 2);
                for (size_t i = 0; i < items.size(); ++i) {
                    CAPTURE(i);
                    checkNestedItem(items[i], {0, 0, false});
                }

                REQUIRE(bottomLeft.performNesting(items).wasSuccessful);
                
                REQUIRE(items.size() == 2);
                for (size_t i = 0; i < items.size(); ++i) {
                    CAPTURE(i);
                    checkNestedItem(items[i], {0, 0, true});
                }
            }

            SECTION("Hole filling") {
                std::vector<pmg::geometry::Point64> invVShape = {
                    {      0,      0},  
                    { 400000,      0},  
                    { 400000, 600000},
                    {      0, 600000},
                    {      0, 400000},
                    { 200000, 400000},
                    { 200000, 200000},
                    {      0, 200000}
                };
                std::vector<pmg::geometry::Point64> rectShape = {
                    {     0,      0},  
                    {200000,      0},  
                    {200000, 100000}, 
                    {     0, 100000}  
                };

                pmg::pattern::PieceVariant variant1(1, 1, 0, false, 1, false, 0, 0, invVShape);
                pmg::pattern::PieceVariant variant2(2, 2, 0, false, 1, false, 0, 0, rectShape);

                std::vector<pmg::pattern::NestedItem> items = { 
                    pmg::pattern::NestedItem(&variant1), 
                    pmg::pattern::NestedItem(&variant2)
                };

                std::vector<pmg::pattern::PieceVariant> variants = { variant1, variant2 };

                std::unordered_map<int64_t, Clipper2Lib::Paths64> ifpCache = pmg::geometry::calculations::calculateIFPCache(fabric, variants);;
                std::unordered_map<pmg::pattern::NFPKey, Clipper2Lib::Paths64> nfpCache = pmg::geometry::calculations::calculateNFPCache(variants);;
                pmg::nesting::BottomLeft bottomLeft(fabric, ifpCache, nfpCache);

                REQUIRE(items.size() == 2);
                for (size_t i = 0; i < items.size(); ++i) {
                    CAPTURE(i);
                    checkNestedItem(items[i], {0, 0, false});
                }

                REQUIRE(bottomLeft.performNesting(items).wasSuccessful);
                
                const std::vector<ExpectedItem> expected = {
                    {0, 0, true},
                    {0, 200000, true}
                };
                
                REQUIRE(items.size() == 2);
                for (size_t i = 0; i < items.size(); ++i) {
                    CAPTURE(i);
                    checkNestedItem(items[i], expected[i]);
                }
            }
        }

        SECTION("Impossible to find placement") {
            std::vector<pmg::geometry::Point64> squarePts = {
                {      0,       0},  
                { 900000,       0},  
                { 900000,  900000}, 
                {      0,  900000}  
            };
            std::vector<pmg::geometry::Point64> rectanglePts = {
                {      0,       0},  
                {1500000,       0},  
                {1500000,  900000}, 
                {      0,  900000}  
            };

            pmg::pattern::PieceVariant variantSquare(1, 1, 0, false, 1, false, 0, 0, squarePts);
            pmg::pattern::PieceVariant variantRect(2, 2, 0, false, 1, false, 0, 0, rectanglePts);

            std::vector<pmg::pattern::NestedItem> items = { 
                pmg::pattern::NestedItem(&variantSquare), 
                pmg::pattern::NestedItem(&variantSquare), 
                pmg::pattern::NestedItem(&variantSquare), 
                pmg::pattern::NestedItem(&variantRect)
            };

            std::vector<pmg::pattern::PieceVariant> variants = { variantSquare, variantRect };

            std::unordered_map<int64_t, Clipper2Lib::Paths64> ifpCache = pmg::geometry::calculations::calculateIFPCache(fabric, variants);;
            std::unordered_map<pmg::pattern::NFPKey, Clipper2Lib::Paths64> nfpCache = pmg::geometry::calculations::calculateNFPCache(variants);;
            pmg::nesting::BottomLeft bottomLeft(fabric, ifpCache, nfpCache);

            for (size_t i = 0; i < items.size(); ++i) {
                CAPTURE(i);
                checkNestedItem(items[i], {0, 0, false});
            }

            REQUIRE(items.size() == 4);
            REQUIRE_FALSE(bottomLeft.performNesting(items).wasSuccessful);

            const std::vector<ExpectedItem> expected = {
                {0, 0, true},
                {0, 900000, true},
                {900000, 0, true},
                {0, 0, false}
            };

            REQUIRE(items.size() == 4);
            for (size_t i = 0; i < items.size(); ++i) {
                CAPTURE(i);
                checkNestedItem(items[i], expected[i]);
            }
        }
    }
}