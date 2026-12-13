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

TEST_CASE_METHOD(Terrain, "Overlapping dabs form one reversible stroke",
                 "[brush-stroke]") {
    CHECK_FALSE(editor.appendDab(raiseAt(1)));
    REQUIRE(editor.beginStroke());
    CHECK_FALSE(editor.beginStroke());
    REQUIRE(editor.appendDab(raiseAt(1)));
    REQUIRE(editor.appendDab(raiseAt(2)));
    CHECK_FALSE(editor.undo());
    REQUIRE(editor.endStroke());
    const std::array<double, 4> raised{12, 6, 4, 5};
    for (int x = 0; x < 4; ++x) {
        CHECK(editor.elevation({x, 0}) == raised[x]);
    }
    REQUIRE(editor.undo());
    for (int x = 0; x < 4; ++x) {
        CHECK(editor.elevation({x, 0}) == pixels[x]);
    }
    CHECK_FALSE(editor.undo());
    REQUIRE(editor.beginStroke());
    REQUIRE(editor.appendDab(raiseAt(0)));
    editor.cancelStroke();
    CHECK(editor.elevation({0, 0}) == 10);
    CHECK_FALSE(editor.undo());
}

TEST_CASE_METHOD(Terrain, "Redo restores the recorded samples in order",
                 "[brush-redo]") {
    REQUIRE(editor.beginStroke());
    REQUIRE(editor.appendDab(raiseAt(1)));
    REQUIRE(editor.endStroke());
    REQUIRE(editor.beginStroke());
    REQUIRE(editor.appendDab({{{2, 0}, 2}, BrushMode::Lower, 6}));
    REQUIRE(editor.endStroke());
    const std::array<double, 4> expected{12, 1, -6, 0};
    REQUIRE(editor.undo());
    REQUIRE(editor.undo());
    REQUIRE(editor.redo());
    CHECK(editor.elevation({1, 0}) == 4);
    REQUIRE(editor.redo());
    for (int x = 0; x < 4; ++x) {
        CHECK(editor.elevation({x, 0}) == expected[x]);
    }
    CHECK_FALSE(editor.redo());
    REQUIRE(editor.undo());
    CHECK(editor.elevation({2, 0}) == 0);
}

TEST_CASE_METHOD(Terrain, "Only a committed change forks terrain history",
                 "[brush-fork]") {
    REQUIRE(editor.beginStroke());
    REQUIRE(editor.appendDab(raiseAt(1)));
    REQUIRE(editor.endStroke());
    REQUIRE(editor.undo());
    REQUIRE(editor.beginStroke());
    REQUIRE(editor.appendDab(raiseAt(2)));
    CHECK_FALSE(editor.redo());
    editor.cancelStroke();
    REQUIRE(editor.beginStroke());
    REQUIRE(editor.appendDab(raiseAt(0)));
    REQUIRE(editor.appendDab({{{0, 0}, 2}, BrushMode::Lower, 4}));
    CHECK_FALSE(editor.endStroke());
    REQUIRE(editor.redo());
    REQUIRE(editor.undo());
    editor.preview(raiseAt(0));
    REQUIRE(editor.beginStroke());
    REQUIRE(editor.appendDab({{{3, 0}, 1}, BrushMode::Flatten, 42}));
    REQUIRE(editor.endStroke());
    CHECK_FALSE(editor.redo());
    CHECK(editor.elevation({1, 0}) == 0);
    CHECK(editor.elevation({3, 0}) == 42);
    REQUIRE(editor.undo());
    REQUIRE(editor.redo());
    CHECK_FALSE(editor.redo());
    CHECK(editor.elevation({3, 0}) == 42);
}
