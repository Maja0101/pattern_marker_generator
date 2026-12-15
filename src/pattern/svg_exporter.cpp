#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <fstream>
#include <iomanip>
#include <limits>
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
const std::array<PieceColors, 8> PALETTE{{
    {"#a7cef2", "#203447"},
    {"#B6D482", "#1F611A"},
    {"#edb1db", "#9E3873"},
    {"#C7BAF8", "#5E2BAC"},
    {"#e4b79d", "#714932"},
    {"#f3dd7d", "#453907"},
    {"#F0D3B8", "#833B29"},
    {"#FF9797", "#8F0D0D"},
}};
const std::array<PieceColors, 20> PALETTE_20{{
    {"#d8d0c0", "#585040"},   
    {"#B6D482", "#1F611A"},
    {"#f5d3ee", "#a04080"},
    {"#d9ecb8", "#2d5e28"},
    {"#aaa1cc", "#352080"},
    {"#d0e880", "#4a6018"},
    {"#F0D3B8", "#833B29"},
    {"#e4b79d", "#714932"},
    {"#f3dd7d", "#453907"},
    {"#ffbbbb", "#8F0D0D"},
    {"#f5e0c8", "#6b4525"},
    {"#f5cd93", "#8b5515"},
    {"#f3bba3", "#883820"},
    {"#a0d7d1", "#1a5c58"},
    {"#edb1db", "#9E3873"},
    {"#e0d8fa", "#6b38b8"},
    {"#c8d8e0", "#385868"},
    {"#C7BAF8", "#5E2BAC"},
    {"#d4e6f9", "#2a4a6b"},
    {"#a7cef2", "#203447"},
}};

std::map<int64_t, PieceColors> makeColors(const std::vector<pattern::NestedItem>& items)
{
    std::map<int64_t, PieceColors> colors;
    for (const auto& item : items) {
        colors.emplace(item.getVariant()->getPieceId(), DEBUG_COLORS);
    }

    size_t index = 0;
    for (auto& [id, color] : colors) {
        if (index < PALETTE_20.size()) {
            color = PALETTE_20[index];
        } else {
            const double hue = 360.0 * static_cast<double>(index - PALETTE_20.size()) /
                               static_cast<double>(colors.size() - PALETTE_20.size());
            color = {
                std::format("hsl({:.12f}, 48%, 77%)", hue),
                std::format("hsl({:.12f}, 48%, 29%)", hue)
            };
        }
        ++index;
    }
    return colors;
}

void renderPiece(std::ostream& out, const std::string& points, size_t index,
                 const PieceColors& colors, int64_t seamAllowance, int64_t cuttingAllowance)
{
    constexpr double BORDER_WIDTH = 1.0;
    constexpr double SCALE_TO_MM = 1000.0;
    const double gap = static_cast<double>(cuttingAllowance) / SCALE_TO_MM;
    const double stripe = static_cast<double>(seamAllowance) / SCALE_TO_MM;
    const double strokeStripe = 2.0 * (BORDER_WIDTH + gap + stripe);
    const double strokeGap = 2.0 * (BORDER_WIDTH + gap);
    const double strokeOuterBorder = 2.0 * BORDER_WIDTH;
    const std::string clipId = std::format("clip_{}", index);

    out << "  <clipPath id=\"" << clipId << "\">\n"
        << "    <polygon points=\"" << points << "\" />\n"
        << "  </clipPath>\n";
    out << "  <g clip-path=\"url(#" << clipId << ")\">\n"
        << "    <polygon points=\"" << points << "\" fill=\"" << colors.stroke << "\" fill-opacity=\"0.45\" />\n"
        << "    <polygon points=\"" << points << R"(" fill="none" stroke=")" << colors.stroke << R"(" fill-opacity="0.45" stroke-width=")" << strokeStripe << "\" />\n"
        << "    <polygon points=\"" << points << R"(" fill="none" stroke=")" << SHEET_BACKGROUND << "\" stroke-width=\"" << strokeGap << "\" />\n"
        << "    <polygon points=\"" << points << R"(" fill="none" stroke=")" << colors.border << "\" stroke-width=\"" << strokeOuterBorder << "\" />\n"
        << "  </g>\n";
}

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

    constexpr double SCALE_TO_MM = 1000.0;
    constexpr double SHEET_BORDER = 3.0;
    const auto& bounds = fabric.getBoundingBox();
    const double WIDTH = static_cast<double>(bounds.Height()) / SCALE_TO_MM + 2.0 * SHEET_BORDER;
    const double HEIGHT = static_cast<double>(bounds.Width()) / SCALE_TO_MM + 2.0 * SHEET_BORDER;
    const double VIEWBOX_X = static_cast<double>(bounds.top) / SCALE_TO_MM - SHEET_BORDER;
    const double VIEWBOX_Y = static_cast<double>(bounds.left) / SCALE_TO_MM - SHEET_BORDER;

    out << std::fixed << std::setprecision(3);

    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
        << "width=\"" << WIDTH << "mm\" "
        << "height=\"" << HEIGHT << "mm\" "
        << "viewBox=\"" << VIEWBOX_X << " " << VIEWBOX_Y << " " << WIDTH << " " << HEIGHT << "\">\n\n";

    out << "  <!-- Sheet Frame -->\n";
    out << "  <g transform=\"rotate(90) scale(1, -1)\">\n";
    out << "  <polygon points=\"";
    for (size_t i = 0; i < fabric.getBoundary().size(); ++i) {
        out << fabric.getBoundary()[i].x / SCALE_TO_MM << "," << fabric.getBoundary()[i].y / SCALE_TO_MM;
        if (i + 1 < fabric.getBoundary().size()) {
            out << " ";
        }
    }
    out << "\" fill=\"" << SHEET_BACKGROUND << "\" stroke=\"#404040\" stroke-width=\""
        << 2.0 * SHEET_BORDER << "\" stroke-linejoin=\"round\" paint-order=\"stroke fill\" />\n\n";
    
    out << "  <!-- Placed Pieces -->\n";
    
    size_t idCounter = 0;
    for (const auto& item : items) {
        if (item.isLocked()) {
            const auto* variant = item.getVariant();
            if (!variant) continue;

            const PieceColors& itemColors = colors ? colors->at(variant->getPieceId()) : DEBUG_COLORS;
            const auto POS = item.getPosition();

            // Change the coordinates of points for display
            std::ostringstream pointsStream;
            for (const auto& pt : variant->getBoundaryForVariant(item.isFlipped())) {
                double worldX = static_cast<double>(POS.x + pt.x) / SCALE_TO_MM;
                double worldY = static_cast<double>(POS.y + pt.y) / SCALE_TO_MM;

                pointsStream << worldX << "," << worldY << " ";
            }
            const std::string POINTS = pointsStream.str();
            renderPiece(out, POINTS, idCounter++, itemColors,
                        colors ? variant->getSeamAllowance() : includedSeamAllowance,
                        colors ? variant->getCuttingAllowance() : includedCuttingAllowance);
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

    for (const auto& item : items) {
        if (!item.isLocked() || !item.getVariant()) {
            return false;
        }
    }
    const auto colors = makeColors(items);

    const std::span<const pattern::NestedItem> allItems(items);
    for (size_t count = 1; count <= items.size(); ++count) {
        const std::string filepath = std::format("{}_{}.svg", filepathPrefix, count);
        if (!renderLayout(filepath, fabric, allItems.first(count), 0, 0, &colors)) {
            return false;
        }
    }
    return true;
}

bool SvgExporter::exportQueue(const std::string& filepath,
                              const std::vector<pattern::NestedItem>& items)
{
    if (items.empty()) {
        return false;
    }

    constexpr double SCALE_TO_MM = 1000.0;
    double maxWidth = 0.0;
    double maxHeight = 0.0;
    for (const auto& item : items) {
        const auto* variant = item.getVariant();
        if (!variant) {
            return false;
        }
        const auto& bounds = variant->getBoundingBox();
        if (!bounds.IsValid() || bounds.left != 0 || bounds.top != 0 ||
            bounds.right <= bounds.left || bounds.bottom <= bounds.top ||
            variant->getBoundaryForVariant(item.isFlipped()).empty()) {
            return false;
        }
        maxWidth = std::max(maxWidth, static_cast<double>(bounds.Height()) / SCALE_TO_MM);
        maxHeight = std::max(maxHeight, static_cast<double>(bounds.Width()) / SCALE_TO_MM);
    }

    const auto colors = makeColors(items);
    const double gap = std::max(5.0, 0.05 * std::max(maxWidth, maxHeight));
    const double cellWidth = maxWidth + gap;
    const double cellHeight = maxHeight + gap;

    size_t columns = 1;
    double bestRatio = std::numeric_limits<double>::infinity();
    for (size_t candidate = 1; candidate <= items.size(); ++candidate) {
        const size_t rows = 1 + (items.size() - 1) / candidate;
        const double width = static_cast<double>(candidate) * cellWidth + gap;
        const double height = static_cast<double>(rows) * cellHeight + gap;
        const double ratio = std::abs(std::log(width / height));
        if (ratio < bestRatio) {
            bestRatio = ratio;
            columns = candidate;
        }
    }
    const size_t rows = 1 + (items.size() - 1) / columns;
    const double gridWidth = static_cast<double>(columns) * cellWidth + gap;
    const double gridHeight = static_cast<double>(rows) * cellHeight + gap;
    const double width = std::max(gridWidth, gridHeight / 2.0);
    const double height = std::max(gridHeight, gridWidth / 2.0);
    const double offsetX = (width - gridWidth) / 2.0 + gap / 2.0;
    const double offsetY = (height - gridHeight) / 2.0 + gap / 2.0;

    std::ofstream out(filepath);
    if (!out.is_open()) {
        return false;
    }
    out << std::fixed << std::setprecision(3);
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width
        << "mm\" height=\"" << height << "mm\" viewBox=\"0 0 "
        << width << " " << height << "\">\n"
        << "  <rect width=\"" << width << "\" height=\"" << height
        << "\" fill=\"" << SHEET_BACKGROUND << "\" />\n";

    for (size_t index = 0; index < items.size(); ++index) {
        const auto& item = items[index];
        const auto* variant = item.getVariant();
        const auto& boundary = variant->getBoundaryForVariant(item.isFlipped());
        const auto& bounds = variant->getBoundingBox();
        const double centerX = static_cast<double>(bounds.Height()) / (2.0 * SCALE_TO_MM);
        const double centerY = static_cast<double>(bounds.Width()) / (2.0 * SCALE_TO_MM);
        const double cellX = offsetX + static_cast<double>(index % columns) * cellWidth;
        const double cellY = offsetY + static_cast<double>(index / columns) * cellHeight;
        std::ostringstream points;
        points << std::fixed << std::setprecision(3);
        for (const auto& point : boundary) {
            points << cellX + cellWidth / 2.0 + static_cast<double>(point.y) / SCALE_TO_MM - centerX << ","
                   << cellY + gap / 2.0 + maxHeight / 2.0 + static_cast<double>(point.x) / SCALE_TO_MM - centerY << " ";
        }
        renderPiece(out, points.str(), index, colors.at(variant->getPieceId()),
                    variant->getSeamAllowance(), variant->getCuttingAllowance());
    }
    out << "</svg>\n";
    out.close();
    if (out.fail()) {
        return false;
    }
    return true;
}

} // namespace pmg::visualisation