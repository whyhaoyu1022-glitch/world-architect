#include "terrain_editor.h"
#include <array>
#include <bit>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace world_architect;
using namespace world_architect::application;

namespace {
struct Terrain {
    std::array<double, 4> pixels{10, 0, -2, 3};
    TerrainEditor editor{{4, 1}, [this](raster::GridCell cell) {
                             return pixels.at(cell.column);
                         }};
    std::uint64_t checksum() const {
        std::uint64_t hash = 14695981039346656037ULL;
        for (double value : pixels) {
            hash =
                (hash ^ std::bit_cast<std::uint64_t>(value)) * 1099511628211ULL;
        }
        return hash;
    }
};
TerrainDab raiseAt(int column) {
    return {{{column, 0}, 2}, BrushMode::Raise, 4};
}
} // namespace

TEST_CASE_METHOD(
    Terrain, "Moving and cancelling a terrain preview never edits the source",
    "[brush-preview]") {
    const auto original = checksum();
    editor.preview(raiseAt(0));
    REQUIRE(editor.previewEdits().size() == 2);
    CHECK(editor.previewEdits().front().after == 14);
    CHECK(editor.elevation({0, 0}) == 10);
    editor.preview(raiseAt(3));
    REQUIRE(editor.previewEdits().size() == 2);
    CHECK(editor.previewEdits().front().cell.column == 2);
    CHECK(checksum() == original);
    editor.cancelPreview();
    CHECK(editor.previewEdits().empty());
    CHECK(checksum() == original);
    CHECK(editor.elevation({3, 0}) == 3);
}
