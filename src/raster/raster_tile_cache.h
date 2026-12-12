#pragma once

#include "raster_grid.h"

#include <cstddef>
#include <cstdint>
#include <list>
#include <unordered_map>
#include <vector>

namespace world_architect::raster {

// One cache belongs to one source and display level. The byte limit covers
// the retained sample buffers; tile positions and the lookup index are
// metadata.
class RasterTileCache {
  public:
    explicit RasterTileCache(std::size_t capacityBytes);
    RasterTileCache(const RasterTileCache &) = delete;
    RasterTileCache &operator=(const RasterTileCache &) = delete;

    // The returned pointer stays valid while the tile is retained.
    [[nodiscard]] const std::vector<double> *find(GridCell index);
    [[nodiscard]] bool store(GridCell index, std::vector<double> samples);
    [[nodiscard]] std::size_t residentBytes() const noexcept;

  private:
    using Key = std::uint64_t;
    struct Entry {
        Key key;
        std::vector<double> samples;
    };
    using Entries = std::list<Entry>;

    void remove(Entries::iterator entry);
    [[nodiscard]] static Key keyFor(GridCell index);

    std::size_t capacityBytes_;
    std::size_t residentBytes_ = 0;
    Entries entries_;
    std::unordered_map<Key, Entries::iterator> index_;
};

} // namespace world_architect::raster
