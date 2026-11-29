#include <array>
#include <format>
#include <fstream>
#include <iomanip>
#include <map>
#include <span>
#include <sstream>

#include "pattern/svg_exporter.hpp"
#include "pattern/nested_item.hpp"
#include "pattern/shapes.hpp"

namespace pmg::visualisation {

namespace {

struct PieceColors {
    std::string stroke;
    std::string border;
};

constexpr const char* SHEET_BACKGROUND = "#FAF7F7";
const PieceColors DEBUG_COLORS{"#D9D9D9", "#301560"};
const std::array<PieceColors, 12> PALETTE{{
    {"#DBD4FB", "#32266D"},
    {"#EDC4E1", "#6D2658"},
    {"#D3E6B0", "#21751A"},
    {"#BFA5E3", "#44266D"},
    {"#DFAAB7", "#6D2638"},
    {"#AFD7AC", "#2A6D26"},
    {"#CDA6DD", "#58266D"},
    {"#D09AC7", "#6D2662"},
    {"#CED39C", "#686D26"},
    {"#AFBAE4", "#26356D"},
    {"#CEA1A5", "#6D262C"},
    {"#A0D4BC", "#266D4C"},
}};

bool renderLayout(const std::string& filepath,
                  const pattern::Fabric& fabric,
                  std::span<const pattern::NestedItem> items,
                  int64_t includedSeamAllowance,
                  int64_t includedCuttingAllowance,
                  const std::map<int64_t, PieceColors>* colors)
{
    std::ofstream out(filepath);
    if (!out.is_open()) {
        return false;
    }

    const double BORDER_WIDTH = 1.0;
    const int SCALE_TO_MM = 1000;
    const double WIDTH = static_cast<double>(fabric.getBoundingBox().Height()) / SCALE_TO_MM;
    const double HEIGHT = static_cast<double>(fabric.getBoundingBox().Width()) / SCALE_TO_MM;

    out << std::fixed << std::setprecision(3);

    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
        << "width=\"" << WIDTH << "mm\" "
        << "height=\"" << HEIGHT << "mm\" "
        << "viewBox=\"0 0 " << WIDTH << " " << HEIGHT << "\">\n\n";

    out << "  <!-- Sheet Frame -->\n";
    out << "  <g transform=\"rotate(90) scale(1, -1)\">\n";
    out << "  <polygon points=\"";
    for (size_t i = 0; i < fabric.getBoundary().size(); ++i) {
        out << fabric.getBoundary()[i].x / SCALE_TO_MM << "," << fabric.getBoundary()[i].y / SCALE_TO_MM;
        if (i + 1 < fabric.getBoundary().size()) {
            out << " ";
        }
    }
    out << "\" fill=\"" << SHEET_BACKGROUND << "\" stroke=\"#404040\" stroke-width=\"0.5\" />\n\n";
    
    out << "  <!-- Placed Pieces -->\n";
    
    size_t idCounter = 0;
    for (const auto& item : items) {
        if (item.isLocked()) {
            const auto* variant = item.getVariant();
            if (!variant) continue;

            const PieceColors& itemColors = colors ? colors->at(variant->getPieceId()) : DEBUG_COLORS;
            const double GAP_WIDTH = static_cast<double>(
                colors ? variant->getCuttingAllowance() : includedCuttingAllowance) / SCALE_TO_MM;
            const double STRIPE_WIDTH = static_cast<double>(
                colors ? variant->getSeamAllowance() : includedSeamAllowance) / SCALE_TO_MM;
            const auto POS = item.getPosition();

            // Change the coordinates of points for display
            std::ostringstream pointsStream;
            for (const auto& pt : variant->getBoundaryForVariant(item.isFlipped())) {
                double worldX = static_cast<double>(POS.x + pt.x) / SCALE_TO_MM;
                double worldY = static_cast<double>(POS.y + pt.y) / SCALE_TO_MM;

                pointsStream << worldX << "," << worldY << " ";
            }
            const std::string POINTS = pointsStream.str();
            std::string clipId = std::format("clip_{}", std::to_string(idCounter++));

            // Calculate total strokes width
            const double MULTIPLIER = 2.0;
            double strokeStripe      = MULTIPLIER * (BORDER_WIDTH + GAP_WIDTH + STRIPE_WIDTH);
            double strokeGap         = MULTIPLIER * (BORDER_WIDTH + GAP_WIDTH);
            double strokeOuterBorder = MULTIPLIER * BORDER_WIDTH;

            // Output clipPath definition
            out << "  <clipPath id=\"" << clipId << "\">\n"
                << "    <polygon points=\"" << POINTS << "\" />\n"
                << "  </clipPath>\n";

            // Output polygon referencing the clipPath
            out << "  <g clip-path=\"url(#" << clipId << ")\">\n"
            << "    <polygon points=\"" << POINTS << "\" fill=\"" << itemColors.stroke << "\" fill-opacity=\"0.45\" />\n"
            << "    <polygon points=\"" << POINTS << R"(" fill="none" stroke=")" << itemColors.stroke << R"(" fill-opacity="0.45" stroke-width=")" << strokeStripe << "\" />\n"
            << "    <polygon points=\"" << POINTS << R"(" fill="none" stroke=")" << SHEET_BACKGROUND << "\" stroke-width=\"" << strokeGap << "\" />\n"
            << "    <polygon points=\"" << POINTS << R"(" fill="none" stroke=")" << itemColors.border << "\" stroke-width=\"" << strokeOuterBorder << "\" />\n"
            << "  </g>\n";
        }
    }

    out << "  </g>\n\n";
    out << "</svg>\n";
    out.close();

    return !out.fail();
}

} // namespace

bool SvgExporter::exportLayout(const std::string& filepath,
                               const pattern::Fabric& fabric,
                               const std::vector<pattern::NestedItem>& items,
                               int64_t includedSeamAllowance,
                               int64_t includedCuttingAllowance)
{
    return renderLayout(filepath, fabric, items, includedSeamAllowance, includedCuttingAllowance, nullptr);
}

bool SvgExporter::exportFinalLayouts(const std::string& filepathPrefix,
                                     const pattern::Fabric& fabric,
                                     const std::vector<pattern::NestedItem>& items)
{
    // All items must be placed. Additional colors are generated if the palette is too small.

    std::map<int64_t, PieceColors> colors;
    for (const auto& item : items) {
        if (!item.isLocked() || !item.getVariant()) {
            return false;
        }
        colors.emplace(item.getVariant()->getPieceId(), DEBUG_COLORS);
    }

    size_t index = 0;
    for (auto& [id, color] : colors) {
        if (index < PALETTE.size()) {
            color = PALETTE[index];
        } else {
            const double hue = 360.0 * static_cast<double>(index - PALETTE.size()) /
                               static_cast<double>(colors.size() - PALETTE.size());
            color = {
                std::format("hsl({:.12f}, 48%, 77%)", hue),
                std::format("hsl({:.12f}, 48%, 29%)", hue)
            };
        }
        ++index;
    }

    const std::span<const pattern::NestedItem> allItems(items);
    for (size_t count = 1; count <= items.size(); ++count) {
        const std::string filepath = std::format("{}_{}.svg", filepathPrefix, count);
        if (!renderLayout(filepath, fabric, allItems.first(count), 0, 0, &colors)) {
            return false;
        }
    }
    return true;
}

} // namespace pmg::visualisation